# Quickstart: MG-5340

After a Release build, from the repository root:

```text
ctest --preset agent-ninja-release -R "narrative_energy|note_table|catalog"
```

Expected: all pass, after the generated `strategies.md` has been renewed. On the test commit `test_narrative_energy` is red at the text of
the description only. The rows of the note table and the kept value of the catalogue are unchanged.
