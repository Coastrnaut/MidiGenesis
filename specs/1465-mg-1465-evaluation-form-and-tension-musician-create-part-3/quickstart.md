# Quickstart: MG-1465

1. Write `TRACK PAD { ENGINE pad_voice_led; ROLE PAD; IN BUILD { CC 74 = 20 TO 110 } }`, export the MIDI file and list the controller events of BUILD.
2. Test (written, not run in this step): `mgl.automation.cc_exported`.
