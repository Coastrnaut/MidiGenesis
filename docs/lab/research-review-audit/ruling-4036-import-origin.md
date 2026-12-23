# Ruling MG-4036: songs built from an imported song keep its origin (2026-12-23, 06:35 EST)

Research lead. Code read at main and at fix/mg-4036-import-rights a731cc98d0. No product program was run.

**No registered entry, frozen oracle or chart rule is touched. It may be built as written.**

| Asked | Answer | How |
|---|---|---|
| Registered entries | The runner brings songs into a project only with `--format mgl` (run_experiment.py:748), and an MGL plan carries no `source`. The merges of E08 therefore join two songs without one | read |
| Recorded answers | None of 292,132 JSON, project and MGL files in the offline runs names `smf-import`, `song-text-import`, `musicxml-import` or `source.rights`. Folders of the sealed set were left out. Many answers do not print this field, so this only supports the row above | run |
| Frozen oracles | They read notes and events, not the field `source` | read |
| CHART under lock r2 | It has its own frozen program. On main the chart terms do not ask for `source` either. The wider bass range does reach the ordinary metrics (analysis.cpp:33) and the playability profile | read |

**What changes for the wider bass range.** `readFromFile` lets a synth bass go down to B0 (23). A merged song then gets the same range as the imported song it came from. Before, the same notes were judged more strictly after a merge. That is better, but range figures of such songs from before and after the change must not be compared.

## Two gaps in the study rule (for later; nothing calls the rule today except tests)

1. **Mixed rights.** `keepImportOrigin` changes nothing when the receiving song has its own `source`. If song A is imported and marked `owned-shareable`, and notes of song B, imported without rights, come in by merge, crossover or paste, the result stays marked `owned-shareable`. It then counts as eligible although it holds B's notes. The mark must go when the added material does not have it. Test: A with the mark, B without, each of the three ways: not eligible. Plant: today's early return.
2. **MusicXML and unknown origin.** `studyEligibility` knows only `smf-import` and `song-text-import`. A song from MusicXML, or one with an empty `source`, is asked about before a send but counts as eligible for a study. It should use `importOrigin`. The bass range may keep its own list.
