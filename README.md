# EQTitan E3

A modified E3 v7.0 MacroQuest2 setup for the EQTitan RoF2 client. Based on the work originally written by Killians of PEQ and enhanced and maintained by Creamo of PEQ; additional contributions credited in the original source and changelog. This folder is a local, publication-review snapshot, not an official release.

## Installation

1. Extract or clone into a separate directory. Do not overwrite a working installation without backing it up.
2. Run `Initialize-E3.ps1` in PowerShell to copy the clean files from `Defaults/` into the runtime locations. Existing runtime files are not overwritten.
3. Configure your own EverQuest path in `MQ2AutoLogin.ini` if using AutoLogin. No accounts or passwords are provided.
4. Start EQBC, MacroQuest2 and the compatible EverQuest client; connect clients to EQBC as appropriate. EQBC defaults to localhost, port 2112, with automatic connection disabled.
5. Start `/mac e3`. E3 creates per-character bot INIs under `Macros/e3 Bot Inis/`; configure spells, roles, healing, buffs and raid groups there. Review general settings, loot and tribute before using automation. For a starting configuration, copy a class example from `Macros/e3 Bot Inis/Samples/` to your configured bot INI path (the default is `Macros/e3 Bot Inis/YourCharacter_PEQTGC.ini`).

The original E3 usage reference remains in `E3_README_V7.txt` and `Macros/e3 Changelog.txt`. Configuration examples are in `Macros/e3 Macro Inis/` as `.sample` files. The `Defaults/` files are clean runtime starting points; do not put accounts or private settings there. The 16 class samples contain example level-70 spells, gems, disciplines, AA abilities and settings from the current E3 setup. Named buff targets, cure targets, tanks and important bots are disabled as commented placeholders. Review and customize all examples before use. Never save live settings back into the tracked class samples.

## Notable updates in this snapshot

- Current E3 core, class includes, tanking/peel logic, assist and casting changes, and experience-group functionality.
- Wizard ferry integration (`e3_Ferry.inc`).
- Crazed Norrathians room-hold helper (`CrazedHold.mac`, with a generic example name).
- Additional standalone utility macros and EQBC/MQ2 binaries from the local compatible setup.
- Current general and advanced E3 defaults, spell aliases and door data; personal resurrection designation cleared.
- Clean AutoLogin profile, no saved raid roster, no live character settings or personal loot rules.

### CrazedHold

Stage tanks and healers in Halls of Honor A before starting. Example: `/mac CrazedHold MAIN SecondTank 80 3`. Optional paladin example: `/mac CrazedHold MAIN SecondTank 120 3 PaladinName 5`. Substitute actual character names and memorized hate spell gems. Stop with `/bc CNRHOLDSTOP`. `CrazedRoom` and `CrazedTrial` are deliberately withheld because the local versions have a hardcoded private roster and require further generalization.

## Publishing / privacy

This is a candidate for the `eqtitan-2026-update` branch. Runtime INIs are ignored by Git; `Defaults/` contains only reviewed initial templates. The existing public repository may already track runtime files, so `.gitignore` alone will not remove those files or any past commits from Git. When migrating, review tracked files and retire private configurations from the index; rotate any credentials discovered in history.

Do not publish login scripts, character INIs, backup archives, logs, current loot databases or local paths. Review the exact staged changes before pushing. The checked-in binary distribution is carried forward for compatibility; provenance, redistribution rights and binary contents have not been independently verified. The current build has not been tested in-game from this candidate folder. See `GPL.txt` and retained upstream credits.