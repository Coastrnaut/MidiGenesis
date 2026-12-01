# MG-521 / MG-523 virtual MIDI round trip (loopMIDI): evidence notes

Written on 2026-12-01 by the owner-validation automation agent. Status: **owner step, not run.** No round trip
was performed and none is claimed.

## Owner approval (verbatim, given in chat on 2026-12-01)

- Downloads approved: "loopMIDI" (approved together with "MusicXML 4.0 XSDs" and "Axe.Windows CLI"; REAPER was declined).
- Helper prepared on request: "Physical MIDI device" (scripts/owner/midi-device-check.ps1).

## Download (official site https://www.tobias-erichsen.de/software/loopmidi.html)

| Item | Value |
|---|---|
| URL | https://www.tobias-erichsen.de/wp-content/uploads/2020/01/loopMIDISetup_1_0_16_27.zip |
| Version | 1.0.16.27 |
| ZIP size / SHA-256 | 7884702 bytes / 975399eb76e2c5a1d553ecd8975ab361261ccab8fd9412b8060b19877cb4e0d5 |
| loopMIDISetup.exe size / SHA-256 | 8139264 bytes / 86db060b586b57dbeeaab32412602a9dd7f9e4298ab7586e667b7e7dbcf60ed6 |
| Signature | Authenticode valid, signer Tobias Erichsen |

The files are stored in their own folder outside the repository and were not committed.

## Why the run was not done

loopMIDISetup.exe is a WiX Burn bootstrapper. It installs loopMIDI together with the teVirtualMIDI kernel-mode
driver, which needs a Windows elevation prompt and installer clicks. The agent does not approve elevation prompts
or click through installers, so it did not run the setup. No loopMIDI driver or service is present on this
host (the `Get-Service` check found nothing).

## What was run instead (API enumeration only; not device evidence)

- `midi_roundtrip_probe --list` (commit 74c4957c; it uses the studio's WinMM input/output services): 0 input
  devices, 1 output device ("Microsoft GS Wavetable Synth"). Nothing was opened. Windows MIDI Services (`midisrv`)
  is running, but no loopback endpoint exists.
- CTest `midi.roundtrip_probe_self_check` (MOCK loopback): 17/17 scheduled messages and 64/64 safe-reset
  controllers came back in order. `midi.roundtrip_probe_self_check_drop` (negative control, one note-on dropped)
  is reported as incomplete. These tests check the probe's comparison logic only.

## Owner step

1. Run `loopMIDISetup.exe` from the ZIP above and accept its elevation prompt.
2. Start loopMIDI and add a port named `MG Loop`.
3. In the repository, after a Release build:
   `powershell -ExecutionPolicy Bypass -File scripts\owner\midi-device-check.ps1 -Kind virtual -OutputPort "MG Loop" -InputPort "MG Loop" -RoundTrip -NoPrompt`
4. The run writes `.autonomy/evidence/MG-521/owner-<UTC>/` and `MG-523/owner-<UTC>/`, labelled as a virtual port.
   A virtual port is not a physical device: MG-521/523 "actual device" stays pending until
   `midi-device-check.ps1 -Kind physical` is run with a real USB or DIN MIDI device.
