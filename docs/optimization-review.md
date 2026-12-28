# EQTitan E3 optimization laboratory — phase 1

Branch: `eqtitan-optimization-lab`. Baseline: published `eqtitan-2026-update` commit `998e7f8`. This is an experimental, local candidate; not a verified runtime release. Keep the stable branch and active installation unchanged.

## Architecture and E3X adoption

Current E3 identifies itself as 7.0, uses a single class-dispatched `e3.mac`, two-dimensional spell arrays, MQ2Cast, class-specific turbo and MQ2IniExt-based utility functions. E3X is Smaht's extended 5.1.33 (r7) implementation: per-class entrypoints with older setup, array, event and casting contracts. The shared filenames are not drop-in replacements. For example its `e3_Cast` callers often use target + spell, versus E3's target + array name + array index. Keep the new ferry, cure, heal, peel and XP controls.

| E3X component | Disposition | Reason / test needed |
|---|---|---|
| ExtraUtilities: missing buff / debuff reporting | Ported | Existing E3 checks only report remaining duration on present long buffs. Reuses validated E3 event and checks long buffs and songs; no additional per-loop event dispatch. |
| ExtraUtilities: attendance, deployment, engagement, typical buffs, group shrink | Candidate | Valuable raid QoL; inspect existing commands, make per-command portable and validate sender. Do not combine all old utility events. |
| ExtraUtilities: EQBC reconnect | Keep E3 | Existing E3 already has raid recovery with a connection check; E3X delayed wildcard reconnect can interrupt otherwise healthy clients. |
| Assists: Bash/Taunt/Backstab | Retain E3 with targeted improvements | E3 already checks shield/2H Bash and taunt aggro; E3X's mainhand piercing check and positioning logic deserve discrete tests rather than wholesale replacement. |
| Offtank / CrowdControl | Design source only | Priority lists and target selection useful; E3X scans NPCs and waits 0.5s for target-of-target. Rewrite into bounded, nonblocking existing E3 peel/mez systems; don't replace current paladin/SK handling. |
| CH, Heals, Cure | Keep E3 for now | E3 has tank/important/all/xtarget, HoT, cure options and Radiant Cure. Compare target policy, not function counts. Test with healer logs before changing. |
| Casting, BuffCheck, Basics, Utilities | Keep E3 core | Incompatible APIs and overlapping functions. E3X's event-based swap recovery idea informs the lab's first polling experiment. |
| VetAAs | Low priority | Verify server supports specific AAs; adapt sender validation and casting interface. |
| Sseru / Alerts | Review encounter by encounter | Keep general routines separate from specific event scripts. |
| Fixgroup | Do not import as written | Index 0..5 versus 1..6 array iteration and incomplete group-selection checks; compare existing E3 saved groups first. |
| Loot / Wait4Rez / Pets | Keep E3 | Compare concrete failures and ensure no loot/rez regressions before porting. |

## Findings in current E3

| Priority | Finding | Work |
|---|---|---|
| P0 | `event_toggleMez` defined identically twice across Bard and Enchanter includes | Consolidated into `e3_SharedMez.inc`, with E3X class setup retains include. |
| P0 | `check_SummonItems` defined twice, different pet-weapon action (cleric hammer vs magician weapons) | Class-specific implementations + shared wrapper keeps `check_SummonItems` INI scheduler contract. |
| P0 | `check_MedBreak` clears med break/stands in combat but falls through to possible `/sit` | Return after ending med break. Test caster with End MedBreak enabled. |
| P1 | `classTurbo` is declared only if per-class key is present | Default 100, then apply valid stored positive setting. Existing defaults unchanged. |
| P1 | `completePendingExchange` directly reads pending exchange from INI twice on every eligible out-of-combat main loop; even when nothing pending | LabOptimized polls at most 5/sec; LabBaseline uses original call cadence. Keep durable pending writes and existing recovery logic. Candidate follow-up: one read and dirty flag renewed on write with periodic recovery, if measurements support it. |
| P1 | `check_autoTribute` evaluated every main loop | LabOptimized caps checks at 1/sec. Test tribute transitions and manual overrides; do not change existing policy yet. |
| P1 | `tankKill` internal goto loop bypasses main background pump while engaged; forces Turbo 100 | Next experiment: bounded tank tick with explicit exit/cancel handling and restored turbo, no combat or heal priority regressions. |
| P1 | `peelTank` iterates injured priests then all nearby NPCs, performs target swaps and waits, even though inner scan matches any priest | Next: one bounded scan per tick, preserve original target and active peel, cache IDs, include retry cooldown. Test simultaneous adds and target-of-target timing. |
| P1 | Per-loop `Background_Events` dynamically calls each include, many event dispatches | Profile before changing. Do not throttle stop/assist/heal/cure/rez or global safety events indiscriminately. Check EQBC message bursts. |
| P2 | `check_Follow` resolves same named spawn repeatedly and queries distance/LoS in separate lookups | Candidate cached ID, validity checks and rate-limited diagnostics. Test zoning/leash/water. |
| P2 | `IniToVarV` and `IniToArrayV` use IniExt directly despite setup's advertised IniMode fallback | Audit first-run and plugin-missing behavior. Don't rewrite duplicate-key parsing without tests. |
| P2 | Summon-item loops query the same indexed spawn several times and return on an irrelevant pet rather than continuing; radius differs between count and nearest spawn search | Candidate target snapshot and skip noneligible pets. Verify real pet equipment. |
| P2 | `ExpGroup` disables ability arrays, then rebuilds via IniExt when turned on | Inspect enable/disable with repeat keys and cache behavior; verify frenzy, backstab, monk abilities with parser counts. |

## Static checks

Run `python tools/audit_macros.py --entry e3.mac --compare` from the repo root. It follows includes using Windows-style relative paths and checks missing includes, include cycles and duplicate subroutine names. It reports event-handler/dispatch naming warnings without assuming every warning is a bug. This is an inventory, not a MacroQuest interpreter.

Main E3: initially 41 reachable files, 568 unique subs, two duplicate names; now 43 reachable files, 570 unique subs, zero duplicates, zero missing includes/cycles. E3X entrypoint checks still show pre-existing duplicate event_yourkill and event_follow definitions; Bard also has pauseTwist/unpauseTwist duplicates. E3X is not the recommended runtime. Other main E3 event warnings are pre-existing and must be checked against the MQ event implementation (including campdesktop and undeclared dispatch names).

## First A/B test (no changes to healing, targeting, casting cadence, or turbo settings)

1. Use a separate test MQ install with the experimental files and privately copied personal bot INIs/settings as needed. Run `Initialize-E3.ps1` for fresh defaults if no runtime INIs exist. Never copy personal files into tracked Defaults or Samples. Do not run competing MQ installations against the same clients. Keep stable files available for rollback.
2. Start a few clients using `/mac e3 LabBaseline`. A local `[E3LAB]` line (also written with `/mqlog` into the ignored runtime logs) reports elapsed seconds, main-loop iterations, tribute calls and exchange calls roughly every 10 seconds. There is no added EQBC traffic. Logs contain character names, so never publish them. In a blocking cast/tank loop the report can be delayed; that is useful evidence, not proof of CPU time.
3. Collect five minutes idle, then five minutes following / light combat, same client FPS, turbo, class, zone, plugins, and buff load. Record eqgame/MQ CPU %, memory, EQBC response latency (same command/load), and last report's wall-clock sample duration; repeat `/mac e3 LabOptimized` with identical conditions. Repeat ABBA (baseline, optimized, optimized, baseline) to reduce drift.
4. Compare median and high-percentile CPU and EQBC latency, report loop counts per second, tribute and exchange calls/sec, and interruptions. The optimized trial targets <= roughly 1 tribute and 5 exchange calls/sec when eligible; timer granularity and report delay may affect short sample counts. These estimates are not measured results. More main-loop iterations alone are not better if CPU increases or responsiveness suffers.
5. Verify item swapback after a clicky/reagent item requiring equip, abort/interrupted casting, zone transition, manual tribute/restart, med break combat transition, cleric pet hammer versus magician pet weapons, bard and enchanter mez toggles. Use `/bc Check for buff: Dead Men Floating` (only missing bots report) and `/bc Check for debuff: <spell name>` (only affected bots report). Existing `/bc Check buff <spell>` remains unchanged.
6. Escalate from 1–3 representative clients to a 6-box group and then full raid. Equal gear, AA, pulls, mobs and time; capture DPS/ability usage, healer delays, assists/taunt response, deaths and EQBC backlog. Reject changes causing gameplay regressions even if CPU improves.
7. Normal `/mac e3` disables benchmark reporting and the experimental polling throttles; it still contains the shared bug fixes and reporting command. Use the published stable branch for true full rollback. `LabBaseline` vs `LabOptimized` compares only polling gates within this branch, with shared fixes on both.

No in-game tests have been run yet. No performance gain is claimed until measured.

After the two runs, summarize the private logs locally with `python tools/summarize_lab.py Logs` or give it explicit log paths. Use separate runs or log files for each workload; avoid mixing idle and combat unless you want combined rates.
