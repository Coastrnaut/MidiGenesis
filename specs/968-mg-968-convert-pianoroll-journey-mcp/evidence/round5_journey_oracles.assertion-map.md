old: tests/scripts/round5_journey_oracles.py assertions: 50 new: tests/scripts/round5_journey_oracles.cpp
guard: old=if(Python3_FOUND) new=none (both names stay in tests/round5_journeys.cmake outside any guard: mg_core_tests is in every preset and the core-only presets exclude docs.* by their filter; spec clarification 1)

Counting rule (research R6): one site per `d.append(` / `return d + [` defect, per FAIL print, per `raise
AssertionError`, per planted self-test list entry (18 lambdas plus the non_canonical layout check) and the
`missed.append` of the self-test loop. Subject: the committed oracles under tests/fixtures/round5_journeys/oracles
(pinned in fixture-pins.txt), read as files; no product code. Both CTests keep their pass lines:
`round5 journey oracles: OK journeys=6 stages=8` and `round5 journey oracles selftest: all 19 defects detected`.

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 53 | "<name>: not in canonical form" (text != json.dumps(indent=2, sort_keys, ensure_ascii=False) + LF) | canonical | RJO-001 | exact |
| 55 | "<name>: schema" | header | RJO-002 | exact |
| 57 | "<name>: journey id does not match the file name" | header | RJO-003 | exact |
| 59 | "<name>: evidence_class must be scripted-mock" | header | RJO-004 | exact |
| 61 | "<name>: mock must be true" (mock is not True) | header | RJO-005 | exact |
| 63 | "<name>: counts_as_real must be false" (counts_as_real is not False) | header | RJO-006 | exact |
| 65 | "<name>: regenerate command" (str containing --write-oracles) | header | RJO-007 | exact |
| 68 | "<name>: no steps" (not a non-empty list; returns early) | steps | RJO-008 | exact |
| 74 | "<where>: numbered <n>, expected <i>" | steps | RJO-009 | exact |
| 76 | "<where>: duplicate name" | steps | RJO-010 | exact |
| 79 | "<where>: unknown stage <stage>" | steps | RJO-011 | exact |
| 83 | "<where>: unknown surface <surface>" | steps | RJO-012 | exact |
| 85 | "<where>: unknown actor <actor>" | steps | RJO-013 | exact |
| 87 | "<where>: status" (non-empty str) | steps | RJO-014 | exact |
| 89 | "<where>: obs" (dict) | steps | RJO-015 | exact |
| 91 | "<where>: refused without a code" | steps | RJO-016 | exact |
| 93 | "<where>: provider not labelled mock" | steps | RJO-017 | exact |
| 95 | "<where>: mock-model step without its provider label" | steps | RJO-018 | exact |
| 97 | "<name>: stages <list> do not match the steps <list>" | steps | RJO-019 | exact |
| 101 | "<name>: private or path-like text <t[:60]!r>" (one per matching pattern of 6) | privacy | RJO-020 | equivalent |
| 117 | "missing oracle <j>.json" | set | RJO-021 | exact |
| 120 | "unexpected oracle <name>.json" | set | RJO-022 | exact |
| 128 | "album export files differ between the album service journey and the executable journey" | set | RJO-023 | exact |
| 131 | "stages not covered by any journey: <list>" | set | RJO-024 | exact |
| 143 | "FAIL <file>: not JSON (<error>)" (record becomes {}) | load | RJO-025 | equivalent |
| 151 | "FAIL self-test needs valid oracles first:" + defects | selftest | RJO-026 | exact |
| 166 | raise AssertionError("no provider step") | selftest | RJO-027 | equivalent |
| 173 | raise AssertionError("no refused step") | selftest | RJO-028 | equivalent |
| 176 | planted case counts_as_real | selftest | RJO-029 | exact |
| 177 | planted case mock_false | selftest | RJO-030 | exact |
| 178 | planted case evidence_class | selftest | RJO-031 | exact |
| 179 | planted case provider_not_mock | selftest | RJO-032 | exact |
| 180 | planted case provider_label_missing | selftest | RJO-033 | exact |
| 181 | planted case missing_journey | selftest | RJO-034 | exact |
| 182 | planted case extra_journey | selftest | RJO-035 | exact |
| 183 | planted case step_numbering | selftest | RJO-036 | exact |
| 184 | planted case duplicate_step | selftest | RJO-037 | exact |
| 185 | planted case unknown_stage | selftest | RJO-038 | exact |
| 186 | planted case unknown_surface | selftest | RJO-039 | exact |
| 187 | planted case refusal_without_code | selftest | RJO-040 | exact |
| 188 | planted case stage_list_mismatch | selftest | RJO-041 | exact |
| 189 | planted case stage_uncovered | selftest | RJO-042 | exact |
| 192 | planted case user_path | selftest | RJO-043 | exact |
| 193 | planted case key_text | selftest | RJO-044 | exact |
| 194 | planted case regenerate | selftest | RJO-045 | exact |
| 195 | planted case album_surfaces_differ | selftest | RJO-046 | exact |
| 200 | missed.append(name) when a planted case yields no defect | selftest | RJO-048 | exact |
| 203 | planted case non_canonical (same record, json.dumps one-line layout) | selftest | RJO-047 | equivalent |
| 207 | "FAIL self-test: undetected defects: <names>" | selftest | RJO-048 | exact |
| 223 | "FAIL <defect>" per defect, exit 1 (no OK line) | report | RJO-049 | equivalent |

Defect messages keep the old text and gain a ` [<id>]` suffix. The self-test count stays 19 (18 planted cases + the
layout case); planted records are built at run time from the loaded oracles and never written.

Equivalent rows:
- RJO-020: the six patterns are matched without a regex engine: `[A-Za-z]:[\\/]`, `users[\\/]`, `/home/`, `sk-ant-`,
  `api[_-]?key`, `bearer ` (case-insensitive except sk-ant-, ASCII case folding; Python's Unicode folding of the
  long s and the Kelvin sign is not reproduced). Strings are visited keys and values alike; the order of the messages
  follows sorted keys instead of file order (the oracles are canonical, so file order is sorted order).
- RJO-025: a file that is not UTF-8 is reported as not JSON (the old checker raised UnicodeDecodeError, exit 1);
  the test-only parser refuses duplicate keys, NaN and Infinity, which Python's json.loads accepted (a committed
  oracle never contains them; such a file now fails instead of possibly passing).
- RJO-027, RJO-028: the self-test prints `FAIL self-test: no provider step` / `no refused step` instead of an
  AssertionError traceback (exit 1 both).
- RJO-047: the different layout is the record on one line with json.dumps's ", " / ": " separators (keys sorted; the
  old json.dumps kept file order, which for a canonical oracle is the same order).
- RJO-049: each defect is printed as `FAIL <defect>` as before, followed by one summary FAIL line.
Python value semantics kept: `is True` / `is False` need JSON booleans; `!=` on step numbers compares numerically
(1, 1.0 and true equal 1); names in the duplicate set use Python's equality; truthiness for the refusal code;
equality of the album export file maps ignores key order. Canonical text (FR-005): sorted keys, 2-space indent,
`", "`-free item lines, `": "` separators, ensure_ascii=False escapes (`\"`, `\\`, `\n`, `\r`, `\t`, `\b`, `\f`, other
controls as `\u00xx`), integers as written (`-0` as `0`), floats as Python's repr (shortest round trip; fixed notation
for exponents -4..15 with at least one decimal, otherwise `d.ddde+XX`), trailing LF; files read with universal
newlines like Path.read_text. Note: the old checker used ensure_ascii=False (spec edge case text said ensure_ascii;
the conversion follows the old code).
Command line: the fixture folder is the first argument (the old script found it from its own path); `--self-test`
unchanged.
