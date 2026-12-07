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
- Waits for G7b on main.

## D5 Margin number
- Decision: parse the matched number with std::from_chars (Python float()); compare > 0.

## D6 Tests
- Decision: cmake -P script with planted roots built from copies of the repository's experiments file, frozen.json,
  registry and rules (read-only originals): changed byte, removed entry, rules edit, registry edit, synthetic new
  entries (adequate, underpowered, bad family x4, two p-values, no margin), deviation entry; compare exit code,
  stdout and file bytes with freeze.py live (Python found) — the G1 pattern.
