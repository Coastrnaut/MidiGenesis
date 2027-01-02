# Quickstart: MG-5009

Needs a Release build of `mg_core_tests`, `midigenesis`, `mg_evidence_e32_not_compared_tests` and the test of the page "Originality".

```text
ctest --preset agent-ninja-release -R "mg5009|r6_screen|screen_|r8_360|r8_361|originality|e32|album_dup|toolsafety|tools_catalog"
```

By hand, with two small songs of your own:

1. Export a song that has only a drum track, and one with a melody of 16 notes. List the melody in `refs.json`.
2. `midigenesis studio screen --score drums.mid --references refs.json --json` gives `not_compared` and names the reference.
3. Swap them: `not_compared`, and the reason names the reference as the side without pitched notes.
4. List both the melody of another song and the drums: `not_all_compared` with one entry.
5. Repeat step 2 with `--mode all_voice` and `--mode combined`: the same.
6. In the studio, open the page "Originality" with the drums song: the text says that nothing was compared, and why.
