# Research: MG-914

## D1 Reuse the G1 helpers
- Decision: readTextLf, entryTexts, entryNumber and the Pretty writer (json.dumps(indent=2, sort_keys=True)) from G1.
- Rationale: identical semantics already proven by MG-908.

## D2 Regular expressions
- Decision: std::regex ECMAScript for INDEX_ROW (multiline emulated by per-line matching), FIELD, FAMILY_ID, P_WORD,
  ADJUSTED (icase), CATALOG_ARM, REGISTERED_P, MARGIN (icase, lazy {0,12}), NOT_APPLICABLE; the configuration word
  boundary `(?<![\w-])c(?![\w-])` (lookbehind unsupported) is a manual scan of neighbour characters.
- Rationale: ASCII texts; equal matches.

## D3 Python value semantics
- Decision: P_WORD fullmatch on keys; `isinstance(v, (int, float)) and not bool` maps to Json Int/Double; str(k) for
  keys; walk order is sorted (mg::Json objects) where Python walks insertion order.
- Consequence: problem lists from result_p_problems may come in a different order than Python when a result dict is
  not key-sorted; results written by the pipeline are dumped sort_keys, so read-back order equals. Recorded as a known
  difference for in-memory dicts only.

## D4 Power gate
- Decision: call MG-903's C++ size_entry(text, searches=false) and freeze_problem; messages verbatim.
- Entry point (G7b on main as 886720e35): mg::xstats::sizeEntry(units, kPowerReps, kPowerSeed, false) and
  mg::xstats::freezeProblem in include/midigenesis/analysis/experiment_stats.h.

## D5 Margin number
- Decision: parse the matched number with std::from_chars (Python float()); compare > 0.

## D6 Tests
- Decision: `evidence.r7_freeze` (no Python) builds planted roots from copies of the repository's experiments file,
  frozen.json, registry and rules (originals read-only): changed byte, removed entry, rules edit, registry edit,
  synthetic new entries (adequate, underpowered, bad family x4, two p-values, no margin), deviation entry; it compares
  exit code, stdout and file bytes with expectations pinned once from freeze.py (tests/evidence/freeze/expected/).
  `governance.r7_freeze_parity` (Python found) runs freeze.py live on the repository (check) and on a copy (write) and
  on the same planted roots, so a later freeze.py change cannot leave the pins stale unnoticed.
