# Quickstart: MG-4064

After a build of `midigenesis` (agent-ninja-release):

1. `midigenesis mgl import tenor.abc --out t.mgl` with `V:1 treble-8` on line 6: exit 4, "line 6" and "changes the octave";
   no t.mgl. The same with `clef=treble-8`.
2. The same tune with `V:1 treble`: exit 0, same plan as without the V: words.
3. `M:4/3` on line 3: exit 4, the message starts "line 3".
4. A note list with `"meter":[4,3]`: exit 4, the message starts "/meter".
5. A 2 MiB `.abc` file: exit 4, "the input is 2097152 bytes; limit is 1048576".

The script tests/cli/mgl_import_abc_clef.cmake runs these steps (`cli.mgl_import_abc_clef_octave`).
