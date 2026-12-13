# Stored Round 5 critique subset (MG-672, R6-160)

What this is: the frozen subset of stored earlier critiques, the stored-critique arm of experiment E48.
How to run it: nothing to run here; the stored corpus test checks the manifest (run with `ctest --preset
windows-msvc-release`).

`manifest.json` freezes every stored Round 5 LLM critique that has the fact list it was given, selected through the
R6-220 recorded-plan corpus loader (`scripts/experiments/corpus.py`, MG-664), the single reader of recorded LLM data.
It is the stored-critique arm of experiment E48 (R6-164): descriptive only, never tested against a threshold.

- **Items (n = 6, from 2 critique texts, one MG-642 campaign):** the three findings of MG-642 stage S5a (first
  critique, `recorded qwen/qwen3.8-27b 2026-12-03`) and the three changes of stage S5b (final critique as an MGL diff,
  `recorded claude-opus-5-5 2026-12-03`). Both were given the eight S4 guard facts F1..F8 (S4 order). The small n is
  reported as is, never padded or synthesised.
- **Per item:** census row (loader record id and source id), source path and sha256, pointer into the source, item
  sha256 (canonical JSON of the pointed finding or change), the full fact list with its source path and sha256, the
  cited fact ids and any cited id missing from the fact list, the `recorded <model> <date>` label and a redaction note.
- **Not selected (listed with reasons):** the other 12 MG-642 stages (plans, offline stages, judge verdicts, refused
  and unusable stages) and the 13 other census sources (MG-286 cells and calls, MG-375 calls and result summaries,
  the MG-201 session, run metadata): none stores a critique text with its fact list.
- **Privacy:** no reply text, prompt text, request id, idempotency key or credential is copied, and no hand label is
  added. Only the offline guard facts are copied. 0 USD, no provider call.

## Reading an item (E48)

```python
import stored_subset as S, corpus as L      # tests/r6/corpus/critique_stored, scripts/experiments on sys.path
corpus = L.load()
for item in json.load(open("tests/r6/critique/stored/manifest.json"))["items"]:
    finding = S.item_object(item, corpus)    # read from the loader-given path, both hashes verified
```

## Regenerate and check

`python -I tests/r6/corpus/critique_stored/stored_subset.py check` (exit 0 equal; 1 differs or invalid; 2 refused);
`write` regenerates the manifest. CTest: `governance.r6_critique_stored_corpus`. The manifest is frozen for E48's
registration; a change of the selection is a new MG id, not an edit in place.
