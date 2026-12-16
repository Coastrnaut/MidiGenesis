# Quickstart: MG-1518

1. Write a plan with `HARMONY { C | Am | F | G; VOICING DROP2 }` and a track `TRACK PAD { ENGINE pad_voice_led; ROLE PAD; REGISTER C3..C6 }`.
2. `midigenesis mgl compile` it, change DROP2 to CLOSE and compile again: the second voice from the top differs by an octave.
3. Test (written, not run in this step): `backlog.cap_0172.ac02_mgl_voicing_drop2_realised`.
