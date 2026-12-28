| Wizard ferry for E3 v7.0 on EQTitan.
| /ferry <destination> uses the wizard's connected NetBots roster.
| /ferry <destination> <Name,Name,...> starts from an unraided wizard.
| /ferry list, /ferry status, /ferry stop
| Missing Gate and portal spells are memorized in gems 7 and 8.

#bind Ferry /ferry
SUB Bind_Ferry(route, roster)
  /if (!${Defined[route]} || !${route.Length} || ${Select[${route},NULL,list,help]}) {
    /echo [Ferry] From another client use /bct <WizardName> //ferry <destination>.
    /echo [Ferry] With no names supplied, the wizard uses the connected NetBots roster.
    /echo [Ferry] On the wizard use /ferry <destination> [Name,Name,...], /ferry status or /ferry stop.
    /echo [Ferry] toxxulia (tox)  northkarana (nk, north)  gfaydark (gfay, fay)  nektulos (nek)  cazicthule (ct, cazic)  commonlands (cl, common)  northro (nro, ro)
    /echo [Ferry] qey2hh1 (wk, west)  north-evac  fay-evac  southro (sro)  nek-evac  west-evac  hateplaneb (hate, pohate)
    /echo [Ferry] airplane (sky, posky)  wakening (wl)  iceclad (ic)  greatdivide (gd)  cobaltscar (cs)  dreadlands (dl, combine)  skyfire (sf)
    /echo [Ferry] emeraldjungle (ej)  grimling  twilight (ts)  dawnshroud (dsp)  nexus  poknowledge (pok, knowledge)  stonebrunt (sb)
    /echo [Ferry] hate2  natimbi  barindu  wallofslaughter (wos, slaughter)  bloodfields (bf)
    /return
  }
  /if (!${Me.Class.ShortName.Equal[WIZ]}) {
    /echo [Ferry] Send this command to your wizard with /bct <WizardName> //ferry ${route}
    /return
  }
  /if (${route.Equal[status]}) {
    /if (${Defined[ferryPhase]}) {
      /bc [Ferry] ${ferryPhase} | Arrived ${ferryDelivered}/${ferryTotal} | Next: ${ferryNames[${ferryNext}]}.
    } else {
      /bc [Ferry] No active run.
    }
    /return
  }
  /if (${route.Equal[stop]}) {
    /if (${Defined[ferryPhase]}) /call Ferry_End "Stopped by command. Any cast already issued can still finish."
    /return
  }
  /if (${Defined[ferryPhase]}) {
    /bc [Ferry] Already running. Use /ferry status or /ferry stop.
    /return
  }
  /if (!${Bool[${Plugin[MQ2Cast]}]} || !${Bool[${Plugin[MQ2EQBC]}]} || !${Bool[${Plugin[MQ2NetBots]}]}) {
    /if (${Bool[${Plugin[MQ2EQBC]}]}) {
      /bc [Ferry] Load MQ2Cast, MQ2EQBC and MQ2NetBots first.
    } else {
      /echo [Ferry] Load MQ2EQBC to send ferry messages.
    }
    /return
  }
  /if (!${Defined[ferryNames]}) {
    /declare ferryNames[72] string outer
    /declare ferryTotal int outer 0
    /declare ferryDelivered int outer 0
    /declare ferryNext int outer 1
    /declare ferryLast int outer 0
    /declare ferrySpell string outer
    /declare ferryDestination string outer
    /declare ferryMana int outer 0
    /declare ferryReagent string outer
    /declare ferryPickup int outer 0
    /declare ferryDestinationID int outer 0
    /declare ferryEmptyTrips int outer 0
    /declare ferryDeadline timer outer 0
    /declare ferryPoll timer outer 0
    /declare ferryCastAnnounced bool outer FALSE
    /declare ferryWaiting string outer
  }
  /varset ferrySpell NONE
  /call Ferry_FindRoute ${route}
  /if (${ferrySpell.Equal[NONE]}) {
    /bc [Ferry] Unknown destination "${route}". Use /ferry list.
    /return
  }
  /varset ferryDestinationID ${Zone[${ferryDestination}].ID}
  /if (!${ferryDestinationID}) {
    /bc [Ferry] Could not resolve destination zone ${ferryDestination}.
    /return
  }
  /if (${Zone.ShortName.Equal[${ferryDestination}]}) {
    /bc [Ferry] Start in a different zone from ${ferryDestination}.
    /return
  }
  /if (${Me.ZoneBound.ID} != ${Zone.ID} || ${Math.Distance[${Me.Y},${Me.X},${Me.Z}:${Me.ZoneBoundY},${Me.ZoneBoundX},${Me.ZoneBoundZ}]} > 25) {
    /bc [Ferry] Start within 25 units of your bind point in the pickup zone.
    /return
  }
  /if (!${Me.Book[${ferrySpell}]} || !${Me.Book[Gate]}) {
    /bc [Ferry] The wizard must have ${ferrySpell} and Gate in the spellbook.
    /return
  }
  /if (${Following} || ${Assisting} || ${Me.CombatState.Equal[COMBAT]}) {
    /bc [Ferry] Stop wizard follow and assist and leave combat first.
    /return
  }

  /varset ferryTotal 0
  /varset ferryDelivered 0
  /varset ferryEmptyTrips 0
  /varset ferryNext 1
  /varset ferryPickup ${Zone.ID}
  /declare i int local
  /declare j int local
  /declare passenger string local
  /declare rosterSize int local
  /declare alreadyArrived int local 0
  | MQ2 can define an omitted bind argument as an empty string or NULL.
  /declare hasExplicitRoster bool local FALSE
  /if (${Defined[roster]}) {
    /if (${roster.Length} && !${roster.Equal[NULL]}) /varset hasExplicitRoster TRUE
  }
  /if (${hasExplicitRoster}) {
    /if (${Raid.Members}) {
      /bc [Ferry] With the wizard in a raid, omit the names to use NetBots.
      /return
    }
    /varcalc rosterSize ${roster.Count[,]} + 1
  } else {
    /varset rosterSize ${NetBots.Counts}
  }
  /if (${rosterSize} < 1 || ${rosterSize} > 72) {
    /bc [Ferry] Expected 1 to 72 NetBots entries or explicitly named passengers. Found ${rosterSize}.
    /return
  }

  /for i 1 to ${rosterSize}
    /if (${hasExplicitRoster}) {
      /varset passenger ${roster.Arg[${i},,]}
    } else {
      /varset passenger ${NetBots.Client[${i}]}
      /if (${NetBots[${passenger}].Zone} == ${ferryDestinationID}) {
        /varcalc alreadyArrived ${alreadyArrived} + 1
        /goto :ferryNextRosterEntry
      }
    }
    /if (!${passenger.Equal[${Me.CleanName}]}) {
      /if (!${Spawn[pc =${passenger}].ID} || !${NetBots[${passenger}].InZone} || ${Spawn[pc =${passenger}].Distance3D} > 75) {
        /bc [Ferry] ${passenger} must be online on NetBots and within 75 units at pickup.
        /return
      }
      /if (${ferryTotal} > 0) {
        /for j 1 to ${ferryTotal}
          /if (${ferryNames[${j}].Equal[${passenger}]}) {
            /bc [Ferry] Duplicate roster entry ${passenger}.
            /return
          }
        /next j
      }
      /varcalc ferryTotal ${ferryTotal} + 1
      /varset ferryNames[${ferryTotal}] ${passenger}
    }
  :ferryNextRosterEntry
  /next i
  /if (${alreadyArrived}) /bc [Ferry] Skipping ${alreadyArrived} bot(s) already in ${ferryDestination}.
  /if (!${ferryTotal}) {
    /bc [Ferry] No passengers in the roster.
    /return
  }
  /declare trips int local ${Math.Calc[(${ferryTotal}+4)/5].Int}
  /if (!${ferryReagent.Equal[none]} && ${FindItemCount[=${ferryReagent}]} < ${trips}) {
    /bc [Ferry] Bring ${trips} x ${ferryReagent} for the planned trips.
    /return
  }
  /if ((!${Me.Gem[Gate]} || !${Me.Gem[${ferrySpell}]}) && (${Me.Casting.ID} || ${Me.Moving})) {
    /bc [Ferry] Stop moving and finish casting before memorizing the ferry spells.
    /return
  }
  /if (!${Me.Gem[Gate]}) /call memorize_spell "Gate" 7
  /if (!${Me.Gem[${ferrySpell}]}) /call memorize_spell "${ferrySpell}" 8
  | Loading the portal into gem 8 may have displaced Gate.
  /if (!${Me.Gem[Gate]}) /call memorize_spell "Gate" 7
  /if (!${Me.Gem[Gate]} || !${Me.Gem[${ferrySpell}]}) {
    /bc [Ferry] Could not memorize Gate and ${ferrySpell}. Check the wizard's spell gems.
    /return
  }
  /if (!${Defined[ferrySpells]}) /declare ferrySpells[2] string outer
  /varset ferrySpells[1] ${ferrySpell}
  /varset ferrySpells[2] Gate
  /call BuildSpellArray "ferrySpells" "ferrySpells2D"
  /declare ferryPhase string outer LeaveRaid
  /call Ferry_SetPhase LeaveRaid 20s
  /bc [Ferry] Taking ${ferryTotal} passengers to ${ferryDestination} in ${trips} trip(s). Clearing the raid and groups.
  /for i 1 to ${ferryTotal}
    /bct ${ferryNames[${i}]} //raiddisband
  /next i
  /if (${Raid.Members}) /raiddisband
/return

SUB Ferry_Pulse
  /if (!${Defined[ferryPhase]}) /return
  /if (${ferryPoll}) /return
  /varset ferryPoll 5
  /if (!${ferryDeadline} && !${ferryPhase.Equal[Arriving]}) {
    /call Ferry_End "Timed out in ${ferryPhase}, waiting for ${ferryWaiting}. MQ2Cast: ${Cast.Result}."
    /return
  }
  /if (!${MacroQuest.GameState.Equal[INGAME]}) /return
  /declare i int local
  /declare passenger string local
  /varset ferryWaiting ${Me.CleanName}
  /if (${ferryPhase.Equal[LeaveRaid]} || ${ferryPhase.Equal[LeaveGroups]}) {
    /if (${Raid.Members}) /return
    /if (${ferryPhase.Equal[LeaveGroups]} && ${Bool[${Group}]}) /return
    /for i 1 to ${ferryTotal}
      /varset passenger ${ferryNames[${i}]}
      /varset ferryWaiting ${passenger}
      /if (!${NetBots[${passenger}].InZone} || ${NetBots[${passenger}].Raid}) /return
      /if (${ferryPhase.Equal[LeaveGroups]} && ${NetBots[${passenger}].Grouped}) /return
    /next i
    /if (${ferryPhase.Equal[LeaveRaid]}) {
      /call Ferry_SetPhase LeaveGroups 20s
      /for i 1 to ${ferryTotal}
        /bct ${ferryNames[${i}]} //disband
      /next i
      /if (${Bool[${Group}]}) /disband
    } else {
      /call Ferry_SetPhase Pickup 30s
    }
    /return
  }

  /if (${ferryPhase.Equal[Pickup]}) {
    /if (${Zone.ID} != ${ferryPickup} || ${Raid.Members} || ${Bool[${Group}]}) {
      /call Ferry_End "Wizard must be ungrouped and at pickup before inviting."
      /return
    }
    /varcalc ferryLast ${ferryNext} + 4
    /if (${ferryLast} > ${ferryTotal}) /varset ferryLast ${ferryTotal}
    /for i ${ferryNext} to ${ferryLast}
      /varset passenger ${ferryNames[${i}]}
      /varset ferryWaiting ${passenger}
      /if (!${Spawn[pc =${passenger}].ID} || ${Spawn[pc =${passenger}].Distance3D} > 75) /return
    /next i
    /call Ferry_SetPhase Boarding 35s
    /for i ${ferryNext} to ${ferryLast}
      /invite ${ferryNames[${i}]}
    /next i
    /return
  }

  /if (${ferryPhase.Equal[Boarding]}) {
    /if (${Zone.ID} != ${ferryPickup}) {
      /call Ferry_End "Wizard left the pickup zone before casting."
      /return
    }
    /if (!${Me.Gem[${ferrySpell}]} && !${Me.Casting.ID} && !${Me.Moving} && !${Me.CombatState.Equal[COMBAT]}) /call memorize_spell "${ferrySpell}" 8
    /if (!${Me.SpellReady[${ferrySpell}]} || ${Me.Casting.ID} || ${Cast.Status.Find[C]} || ${Cast.Status.Find[M]} || ${Me.Moving} || ${Me.CurrentMana} < ${ferryMana}) /return
    /for i ${ferryNext} to ${ferryLast}
      /varset passenger ${ferryNames[${i}]}
      /varset ferryWaiting ${passenger}
      /if (!${Group.Member[${passenger}].ID} || !${Spawn[pc =${passenger}].ID} || ${Spawn[pc =${passenger}].Distance3D} > 75) /return
    /next i
    /if (${Group.Members} != ${Math.Calc[${ferryLast}-${ferryNext}+1].Int}) {
      /call Ferry_End "Unexpected group membership at pickup."
      /return
    }
    /call Ferry_Cast 1 Arriving 75s
    /return
  }

  /if (${ferryPhase.Equal[Arriving]}) {
    | A relocation can port the passengers while the caster stays at pickup.
    /for i ${ferryNext} to ${ferryLast}
      /varset passenger ${ferryNames[${i}]}
      /varset ferryWaiting ${passenger}
      /if (${NetBots[${passenger}].Zone} != ${ferryDestinationID} && ${ferryDeadline}) /return
    /next i
    /call Ferry_SetPhase Unloading 20s
    /for i ${ferryNext} to ${ferryLast}
      /bct ${ferryNames[${i}]} //target clear
      /bct ${ferryNames[${i}]} //disband
    /next i
    /if (${Bool[${Group}]}) {
      /squelch /target clear
      /disband
    }
    /return
  }

  /if (${ferryPhase.Equal[Unloading]}) {
    /if (${Bool[${Group}]}) /return
    /for i ${ferryNext} to ${ferryLast}
      /varset passenger ${ferryNames[${i}]}
      /varset ferryWaiting ${passenger}
      /if (${NetBots[${passenger}].Grouped}) /return
      /if (${NetBots[${passenger}].Zone} != ${ferryDestinationID} && ${NetBots[${passenger}].Zone} != ${ferryPickup}) /return
    /next i
    | Move confirmed arrivals in front of the pending passengers.
    /declare arrivedBefore int local ${ferryDelivered}
    /for i ${ferryNext} to ${ferryLast}
      /varset passenger ${ferryNames[${i}]}
      /if (${NetBots[${passenger}].Zone} == ${ferryDestinationID}) {
        /varcalc ferryDelivered ${ferryDelivered} + 1
        /varset ferryNames[${i}] ${ferryNames[${ferryDelivered}]}
        /varset ferryNames[${ferryDelivered}] ${passenger}
      } else {
        /bc [Ferry] ${passenger} is still at pickup and will be invited again.
      }
    /next i
    /bc [Ferry] ${ferryDelivered}/${ferryTotal} passengers arrived in ${ferryDestination}.
    /if (${ferryDelivered} == ${arrivedBefore}) {
      /varcalc ferryEmptyTrips ${ferryEmptyTrips} + 1
    } else {
      /varset ferryEmptyTrips 0
    }
    /if (${ferryEmptyTrips} >= 3) {
      /call Ferry_End "Three consecutive trips moved no passengers."
      /return
    }
    /if (${ferryDelivered} == ${ferryTotal}) {
      /call Ferry_End "Complete. Wizard is in ${Zone.ShortName}."
    } else {
      /varcalc ferryNext ${ferryDelivered} + 1
      /if (${Zone.ID} == ${ferryPickup}) {
        /bc [Ferry] Wizard is already at pickup. Loading the next batch.
        /call Ferry_SetPhase Pickup 30s
      } else {
        /call Ferry_SetPhase ReadyToGate 35s
      }
    }
    /return
  }

  /if (${ferryPhase.Equal[ReadyToGate]}) {
    /if (!${Me.Gem[Gate]} && !${Me.Casting.ID} && !${Me.Moving} && !${Me.CombatState.Equal[COMBAT]}) /call memorize_spell "Gate" 7
    /if (!${Me.SpellReady[Gate]} || ${Me.Casting.ID} || ${Cast.Status.Find[C]} || ${Cast.Status.Find[M]} || ${Me.Moving}) /return
    /call Ferry_Cast 2 Returning 60s
    /return
  }

  /if (${ferryPhase.Equal[Returning]} && ${Zone.ID} == ${ferryPickup}) /call Ferry_SetPhase Pickup 30s
/return

SUB Ferry_Cast(int spellIndex, successPhase, zoneWait)
  /declare spellName string local ${ferrySpells[${spellIndex}]}
  /declare startZone int local ${Zone.ID}
  /if (!${ferryCastAnnounced}) {
    /if (${spellIndex} == 1) {
      /declare passengerList string local ${ferryNames[${ferryNext}]}
      /declare passengerIndex int local ${ferryNext}
      /while (${passengerIndex} < ${ferryLast}) {
        /varcalc passengerIndex ${passengerIndex} + 1
        /varset passengerList ${passengerList}, ${ferryNames[${passengerIndex}]}
      }
      /bc [Ferry] Casting ${spellName} to ${ferryDestination} for ${passengerList}.
    } else {
      /bc [Ferry] ${Me.CleanName} is casting Gate back to pickup.
    }
    /varset ferryCastAnnounced TRUE
  }
  /varset ferrySpells2D[${spellIndex},${iSpellGem}] ${Me.Gem[${spellName}]}
  /call e3_Cast ${Me.ID} "ferrySpells2D" ${spellIndex}
  /if (!${Defined[ferryPhase]}) /return
  /if (${castReturn.Equal[CAST_SUCCESS]} || ${Zone.ID} != ${startZone} || (${spellIndex} == 1 && ${castReturn.Equal[CAST_COLLAPSE]})) {
    /call Ferry_SetPhase ${successPhase} ${zoneWait}
    /return
  }
  /if (${Select[${castReturn},CAST_FIZZLE,CAST_COLLAPSE,CAST_INTERRUPTED,CAST_RECOVER,CAST_NOTREADY]}) {
    /varset ferryDeadline 35s
    /varset ferryPoll 10
    /bc [Ferry] ${spellName} returned ${castReturn}. Retrying when ready.
    /return
  }
  /call Ferry_End "Could not cast ${spellName}. E3 returned ${castReturn}."
/return

SUB Ferry_SetPhase(nextPhase, waitTime)
  /varset ferryPhase ${nextPhase}
  /varset ferryCastAnnounced FALSE
  /varset ferryWaiting ${Me.CleanName}
  /varset ferryDeadline ${waitTime}
  /varset ferryPoll 5
/return

SUB Ferry_End(message)
  /bc [Ferry] ${message} Confirmed arrivals: ${ferryDelivered}/${ferryTotal}.
  /deletevar ferryPhase
/return

SUB Ferry_SetRoute(spellName, zoneName, manaCost, reagentName)
  /varset ferrySpell ${spellName}
  /varset ferryDestination ${zoneName}
  /varset ferryMana ${manaCost}
  /varset ferryReagent ${reagentName}
/return

SUB Ferry_FindRoute(route)
  | Named cross-zone Wizard group teleports through Omens of War from RoF2 spells_us.txt.
  | Same-zone evacs, self gates and translocates have different travel mechanics.
  /if (${Select[${route},toxxulia,tox]}) /call Ferry_SetRoute "Tox Portal" toxxulia 300 "none"
  /if (${Select[${route},northkarana,nk,north]}) /call Ferry_SetRoute "North Portal" northkarana 300 "none"
  /if (${Select[${route},gfaydark,gfay,fay]}) /call Ferry_SetRoute "Fay Portal" gfaydark 300 "none"
  /if (${Select[${route},nektulos,nek]}) /call Ferry_SetRoute "Nek Portal" nektulos 300 "none"
  /if (${Select[${route},cazicthule,ct,cazic]}) /call Ferry_SetRoute "Cazic Portal" cazicthule 300 "none"
  /if (${Select[${route},commonlands,cl,common]}) /call Ferry_SetRoute "Common Portal" commonlands 300 "none"
  /if (${Select[${route},northro,nro,ro]}) /call Ferry_SetRoute "Ro Portal" northro 300 "none"
  /if (${Select[${route},qey2hh1,wk,west]}) /call Ferry_SetRoute "West Portal" qey2hh1 300 "none"
  /if (${Select[${route},north-evac]}) /call Ferry_SetRoute "Evacuate: North" northkarana 300 "none"
  /if (${Select[${route},fay-evac]}) /call Ferry_SetRoute "Evacuate: Fay" gfaydark 300 "none"
  /if (${Select[${route},southro,sro]}) /call Ferry_SetRoute "Evacuate: Ro" southro 300 "none"
  /if (${Select[${route},nek-evac]}) /call Ferry_SetRoute "Evacuate: Nek" nektulos 300 "none"
  /if (${Select[${route},west-evac]}) /call Ferry_SetRoute "Evacuate: West" qey2hh1 300 "none"
  /if (${Select[${route},hateplaneb,hate,pohate]}) /call Ferry_SetRoute "Alter Plane: Hate" hateplaneb 300 "Fuligan Soulstone of Innoruuk"
  /if (${Select[${route},airplane,sky,posky]}) /call Ferry_SetRoute "Alter Plane: Sky" airplane 300 "Cloudy Stone of Veeshan"
  /if (${Select[${route},wakening,wl]}) /call Ferry_SetRoute "Wakening Lands Portal" wakening 300 "none"
  /if (${Select[${route},iceclad,ic]}) /call Ferry_SetRoute "Iceclad Portal" iceclad 300 "none"
  /if (${Select[${route},greatdivide,gd]}) /call Ferry_SetRoute "Great Divide Portal" greatdivide 300 "none"
  /if (${Select[${route},cobaltscar,cs]}) /call Ferry_SetRoute "Cobalt Scar Portal" cobaltscar 300 "none"
  /if (${Select[${route},dreadlands,dl,combine]}) /call Ferry_SetRoute "Combine Portal" dreadlands 300 "none"
  /if (${Select[${route},skyfire,sf]}) /call Ferry_SetRoute "Tishan's Relocation" skyfire 300 "none"
  /if (${Select[${route},emeraldjungle,ej]}) /call Ferry_SetRoute "Markar's Relocation" emeraldjungle 300 "none"
  /if (${Select[${route},grimling]}) /call Ferry_SetRoute "Grimling Portal" grimling 600 "none"
  /if (${Select[${route},twilight,ts]}) /call Ferry_SetRoute "Twilight Portal" twilight 600 "none"
  /if (${Select[${route},dawnshroud,dsp]}) /call Ferry_SetRoute "Dawnshroud Portal" dawnshroud 600 "none"
  /if (${Select[${route},nexus]}) /call Ferry_SetRoute "Nexus Portal" nexus 300 "none"
  /if (${Select[${route},poknowledge,pok,knowledge]}) /call Ferry_SetRoute "Knowledge Portal" poknowledge 600 "none"
  /if (${Select[${route},stonebrunt,sb]}) /call Ferry_SetRoute "Stonebrunt Portal" stonebrunt 300 "none"
  /if (${Select[${route},hate2]}) /call Ferry_SetRoute "Alter Plane: Hate II" hateplaneb 300 "Fuligan Soulstone of Innoruuk"
  /if (${Select[${route},natimbi]}) /call Ferry_SetRoute "Natimbi Portal" natimbi 300 "none"
  /if (${Select[${route},barindu]}) /call Ferry_SetRoute "Barindu Portal" barindu 600 "none"
  /if (${Select[${route},wallofslaughter,wos,slaughter]}) /call Ferry_SetRoute "Slaughter Portal" wallofslaughter 400 "none"
  /if (${Select[${route},bloodfields,bf]}) /call Ferry_SetRoute "Bloodfields Portal" bloodfields 300 "none"
/return
