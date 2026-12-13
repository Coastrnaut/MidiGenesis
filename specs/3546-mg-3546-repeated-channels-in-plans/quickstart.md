# Quickstart

1. Write a plan with 20 tracks of the role `pad` and check it: `midigenesis mgl validate plan.mgl` refuses it and the hint names `CHANNELS REPEAT`.
2. Add the line after the title and compile it: the song has 20 tracks.
3. Automated: `ctest -R "core.mgl_repeat_channels|core.r6_mgl_version_corpus"` (run in the final test run).
