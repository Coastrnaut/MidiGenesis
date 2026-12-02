# Ableton Live 12 import check, 2026-12-02: attempted, NOT completed (MG-295, MG-104, MG-526)

**Status: pending.** No MIDI file was imported into Live in this run, so there are no reports and no comparison. No
Ableton result is claimed.

## Approval
The owner approved the run in chat on 2026-12-02: "Run it now". The approved scope:
- a temporary MidiGenesis control-surface script placed in the owner's Ableton User Library;
- one Live control-surface setting switched for the run, then restored;
- Live's window on the owner's screen for roughly 10 to 20 minutes;
- nothing saved into the owner's projects or library, and nothing uploaded.

## Installation
Ableton Live 12 Standard 12.4.16 (build 2026-10-30_e33287a1c7), licensed by the owner, under
`C:\ProgramData\Ableton\Live 12 Standard`. Live's log lists the Python standard library (`json`) and `_Framework`
as available to scripts.

## Method (as built)
- **Readback script**: `scripts/daw/ableton/MidiGenesisCheck/__init__.py`, a Live MIDI Remote Script in Python using
  the control-surface API. Ableton documents this API and the Live Object Model only informally: there is the LOM
  reference for Max for Live and Live's own bundled scripts, but no supported Python SDK. For each file and each mode
  (Session clip slot, Arrangement), the script:
  - creates a MIDI track and loads the `.mid` with `Application.browser.load_item`, which is what double-clicking
    the file in Live's browser does;
  - reads back the tracks, clips (position, markers, loop) and every note (pitch, start, duration, velocity, mute),
    plus the song tempo and signature;
  - deletes its tracks and restores tempo and signature;
  - writes `reports/<name>.json` and a done marker.

  It never saves the Set.
- **Runner**: `scripts/daw/run_ableton_import.ps1` has three actions, Stage, Wait and Cleanup, with a 30-minute cap.
- **Comparer**: `scripts/daw/ableton_report_compare.py` compares the reports with
  `tests/oracles/smf_reader_independent.py`. It checks track count, names, note counts, every note (pitch, start and
  duration in quarter notes, velocity), muted notes, and the first tempo and meter. Program changes, CC, bend and
  pressure envelopes, and the tempo map are listed as unreadable through the LOM, never as agreement. It was
  self-tested on a synthetic report: an exact copy agrees, and one note moved by 0.5 QN is reported as DIFFER.
- **Inputs**: the same 41 SMF export version 2 files as the REAPER run, referenced through `inputs.json`
  (`../../MG-104/reaper-20261201T2140Z/inputs`). Stage re-verified their sha256.

## Deviation from the approved location, and why
The User Library in Live's `Library.cfg` sits inside the owner's Documents folder, which is redirected to OneDrive.
OneDrive was running and the folder is OneDrive-managed. Staging the script and the MIDI files there would have
uploaded them, which breaks "nothing uploaded". So the run used two local, unsynced places instead:
- the script went into Live's own local user-script folder,
  `%APPDATA%\Ableton\Live 12.4.16\Preferences\User Remote Scripts\MidiGenesisCheck`;
- the MIDI files went into a scratch folder in the agent's temp area, next to a copy of Live's built-in
  `DefaultLiveSet.als`. Live opened that copy, so the files would appear under the Browser's Current Project.

Nothing was placed in the User Library. It is still unverified whether Live 12 lists a Python script from the
Preferences folder as a Control Surface. Live's binary has `UserScripts` and `OldUserScripts` code paths, which
suggests it does, but the run never got far enough to see.

## What happened (`ableton-run.log`, `live-log-excerpt.log`)
1. 20:13 local (01:13Z): staged. Live started at 20:13:53 with the scratch Set and loaded it at 20:14:05.
   Control-surface slot 1 was `None` before the run (Live's log); all seven slots were `None`.
2. Computer use was granted for Ableton Live 12 Standard (tier full). Every screenshot of the owner's display came
   back as one uniform dark surface, with no Live UI, no taskbar and no dialogs. Live was running and its Settings
   window had opened (window list: "Settings", foreground), but it was invisible to the capture.
3. From about 20:17 the owner's remote-desktop session was disconnected (`qwinsta`: Disc), and screen capture
   failed outright ("no screen sources"). The session came back at 20:24:45. Capture was still blank, and the next
   computer-use actions were aborted by a user interrupt.
4. Selecting the Control Surface blind, without seeing the Settings window, could have changed other owner settings
   (audio device, MIDI ports). It was not attempted. The control-surface setting was **never changed**.
5. Live exited normally at 20:25:15: `GlobalExit(): End (0)`, with slot 1 still `None` in the exit dump. The close
   came either from the owner or from a WM_CLOSE sent to Live's main window right afterwards; the log cannot tell
   which. Live saved only its own preferences on exit, as it always does. The scratch Set was not saved: its hash
   still equals Live's `DefaultLiveSet.als`.
6. Cleanup at 20:25:50: both staged folders were removed, `User Remote Scripts` holds only Live's own two files
   again, and no Ableton Live process is running.

The window was on the owner's screen for about 11 minutes. No provider was called and nothing was uploaded by this
run. Live itself made its usual startup requests (promotions, Web Connector); those are Live's own behaviour.

## Limits and what is needed to finish
- The run needs a captured, attended desktop session so the Control Surface can be selected (and restored) with
  verification. An owner can also do the two clicks by hand. Re-run with
  `run_ableton_import.ps1 -Action Stage`, select "MidiGenesisCheck" in Settings > Link, Tempo & MIDI, wait for
  `ableton-done.txt`, set the slot back to None, quit with "Don't Save", then `-Action Cleanup`.
- Possible observations are not recorded here as results: multi-track expansion through the browser, tempo or meter
  import, and track naming.
- CTest `governance.daw_ableton_reports` reports this run as pending and checks any future `ableton-*` run that has
  reports.
