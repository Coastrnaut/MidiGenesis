# RP-173 Round 5 requirement-to-test traceability

Research audit (RP-173). Doc-only: no product, test or build files were changed. Audited commit of origin/main:
**`44c59d65fb660ac8d2d37d7bda0f51af5d2a9193`** (after `git fetch`; every file read with `git cat-file` at that id).
Full per-requirement table: [rp173-data.json](rp173-data.json). Helper: [tools/rp173_trace.py](tools/rp173_trace.py).
Spec Kit record: `specs/rp-173-r5-traceability/`.

## Method (short)

- 32 Round 5 specs (MG-612..MG-643): every `- **FR-xxx**` / `- **SC-xxx**` definition, 579 rows (420 FR, 159 SC).
- Tests attributed to a feature: test code files citing its MG id, files named in its `tests/CMakeLists.txt` comment
  block (and the cmake files included there), and `tests/` paths named in its tasks.md or plan.md. Fixtures are not
  test code.
- **direct**: the id is cited (ranges expanded, owner MG id within 15 lines or the file's primary MG id) with an
  assertion within 40 lines or in a header coverage list of an asserting file (`id+assert`, `header-covers`), or a
  distinctive term of the requirement (backticked identifier, dotted rule or tool id, flag, snake_case id, multi-word
  MGL keyword) on a non-comment line within 3 lines of an assertion (`term+assert`).
- **indirect**: id cited without an assertion, an unasserted term, an asserted term in another feature's test, or 3 or
  more requirement keywords around an assertion line in an attributed test (`keywords`).
- **none**: no evidence found by the helper.
- 37 rows were read by hand and override the automatic class (`reason: hand`, automatic class kept in `auto_class`).

## Totals

| Class | FR | SC | All |
|---|---|---|---|
| direct | 163 | 33 | 196 (34%) |
| indirect | 188 | 73 | 261 (45%) |
| none | 69 | 53 | 122 (21%) |

By evidence kind: id+assert 54, header-covers 19, term+assert 106, hand-direct 17; keywords 204, id-no-assert 24,
term 14, other-test 3, hand-indirect 16; none 118 + hand-none 4.

**How to read these numbers.** Only 73 of 579 rows (13%) are traced by an explicit FR/SC citation next to an
assertion; most Round 5 tests cite the MG id in a header, not the requirement id. Hand checks show the automatic
classes are noisy in both directions:

- Sample of 12 automatic direct rows across 10 features (seed 1730): **7 confirmed** (all 4 `id+assert` rows; 3 of 8
  `term+assert` rows), 5 downgraded to indirect (MG-612 FR-013, MG-620 SC-002, MG-622 FR-002, MG-622 FR-007, MG-633
  FR-014: generic term, printf, or the term sits in arguments rather than the assertion). So `term+assert` direct is
  roughly 40% precise; treat 106 such rows as "probably checked".
- 26 automatic none rows were checked, chosen as likely paper-relevant: **24 had a test** (13 direct, 11 indirect),
  2 stayed none. So "none" is an upper bound. Most remaining none rows are process requirements met by evidence files,
  chapters or ledger records (hash changes recorded, timings logged, chapter wording), which no CTest can check.

## Per feature

| Feature | FR direct | FR indirect | FR none | SC direct | SC indirect | SC none |
|---|---|---|---|---|---|---|
| MG-612 | 12 | 5 | 0 | 0 | 3 | 2 |
| MG-613 | 1 | 6 | 5 | 0 | 2 | 2 |
| MG-614 | 1 | 11 | 2 | 1 | 2 | 4 |
| MG-615 | 0 | 2 | 7 | 0 | 2 | 2 |
| MG-616 | 2 | 2 | 8 | 2 | 0 | 3 |
| MG-617 | 3 | 6 | 2 | 0 | 3 | 2 |
| MG-618 | 8 | 2 | 0 | 2 | 3 | 0 |
| MG-619 | 9 | 5 | 3 | 1 | 2 | 3 |
| MG-620 | 8 | 0 | 0 | 0 | 2 | 2 |
| MG-621 | 17 | 5 | 2 | 4 | 2 | 1 |
| MG-622 | 6 | 4 | 0 | 1 | 3 | 1 |
| MG-623 | 11 | 3 | 0 | 1 | 3 | 1 |
| MG-624 | 1 | 8 | 1 | 0 | 4 | 0 |
| MG-625 | 3 | 7 | 5 | 0 | 3 | 2 |
| MG-626 | 5 | 5 | 2 | 0 | 2 | 3 |
| MG-627 | 10 | 2 | 0 | 0 | 1 | 3 |
| MG-628 | 0 | 8 | 3 | 0 | 1 | 4 |
| MG-629 | 3 | 10 | 0 | 3 | 2 | 0 |
| MG-630 | 1 | 9 | 3 | 0 | 3 | 2 |
| MG-631 | 2 | 12 | 1 | 0 | 5 | 0 |
| MG-632 | 3 | 9 | 0 | 0 | 4 | 1 |
| MG-633 | 13 | 4 | 1 | 5 | 0 | 0 |
| MG-634 | 6 | 4 | 0 | 3 | 2 | 0 |
| MG-635 | 3 | 7 | 2 | 0 | 2 | 4 |
| MG-636 | 10 | 3 | 0 | 2 | 1 | 1 |
| MG-637 | 10 | 2 | 0 | 2 | 2 | 0 |
| MG-638 | 3 | 8 | 2 | 1 | 3 | 1 |
| MG-639 | 4 | 9 | 3 | 1 | 1 | 3 |
| MG-640 | 2 | 8 | 6 | 0 | 4 | 1 |
| MG-641 | 1 | 9 | 4 | 0 | 4 | 1 |
| MG-642 | 3 | 6 | 6 | 4 | 1 | 0 |
| MG-643 | 2 | 7 | 1 | 0 | 1 | 4 |
| **Total** | 163 | 188 | 69 | 33 | 73 | 53 |

None rows per feature (`*` tier 1 paper claim, `+` tier 2 persistence or data integrity; texts in the JSON):

- MG-612: SC-004, SC-005+
- MG-613: FR-001, FR-003, FR-007, FR-010, FR-011*, SC-001, SC-004
- MG-614: FR-006, FR-011*, SC-001*, SC-002*, SC-004, SC-007*
- MG-615: FR-001, FR-002, FR-004, FR-005, FR-006, FR-007, FR-008*, SC-001, SC-003*
- MG-616: FR-002a, FR-003, FR-004, FR-005, FR-006, FR-008*, FR-009, FR-010, SC-003, SC-004*, SC-005
- MG-617: FR-003, FR-010*, SC-003, SC-005*
- MG-619: FR-001, FR-008, FR-017, SC-003, SC-004, SC-006
- MG-620: SC-003*, SC-004
- MG-621: FR-020*, FR-024, SC-002*
- MG-622: SC-003
- MG-623: SC-005*
- MG-624: FR-008*
- MG-625: FR-001, FR-004, FR-007*, FR-009, FR-015*, SC-001, SC-004
- MG-626: FR-010, FR-011, SC-001, SC-004, SC-005
- MG-627: SC-002, SC-003, SC-004
- MG-628: FR-003, FR-010, FR-011*, SC-001, SC-003, SC-004, SC-005
- MG-630: FR-003, FR-007a, FR-007b, SC-004, SC-005
- MG-631: FR-014
- MG-632: SC-005
- MG-633: FR-018
- MG-635: FR-009, FR-011, SC-002, SC-003, SC-004, SC-006
- MG-636: SC-003*
- MG-638: FR-007, FR-012, SC-003
- MG-639: FR-010+, FR-012*, FR-013+, SC-003+, SC-004, SC-005
- MG-640: FR-007*, FR-008, FR-009, FR-012*, FR-013*, FR-015*, SC-005
- MG-641: FR-003+, FR-007, FR-009, FR-011, SC-005*
- MG-642: FR-001, FR-009+, FR-011, FR-012*, FR-015+, FR-013*
- MG-643: FR-007, SC-001, SC-002+, SC-003, SC-005

## Hand-reviewed rows (evidence read at the audited commit)

| Row | Class | Evidence | Note |
|---|---|---|---|
| MG-624 FR-002 | direct | tests/core_standalone/refused_plan_check.cpp:114 | extracted MGL kept, raw reply never stored (:132), bound exercised (:160) |
| MG-642 FR-007 | direct | tests/qt/test_real_song_production.cpp:221 | resume sends nothing twice (mock adapters) |
| MG-642 SC-004 | direct | tests/qt/test_real_song_production.cpp:84 | dry run: no workspace, no provider; refusal near the cap |
| MG-638 FR-009 | direct | tests/unit/test_mcp_registry.cpp:342 | `mgl.registers` read-only, strict schemas, equals the core planner; input bound not asserted |
| MG-629 FR-012, SC-001/002/004 | direct | tests/scripts/album_cli_check.py:55; album_check.cpp:70, :257, :401 | album CLI, canonical round trip, 24 orders, stale refusal |
| MG-616 FR-001/002, SC-001/002 | direct | tests/unit/test_mgl_corpus.cpp:259, :269 | corpus gate pass and two-octave leads |
| MG-619 SC-005 | direct | tests/core_standalone/mgl_lint_check.cpp:109 | canonical dump equal before and after lint |
| MG-630 FR-009, MG-632 FR-010, MG-625 FR-008, MG-617 FR-008 | direct | album_metrics_check.cpp:368; round5_listening.cmake:14; prompt_kit_check.cpp:162; test_mgl_compiler.cpp:676 | |
| MG-641 FR-006 | indirect | tests/core_standalone/round5_journeys_check.cpp:312 | fixed ids and clock built in; no assertion that records lack time stamps or absolute paths |
| MG-631 FR-012 | indirect | tests/core_standalone/pairwise_judge_check.cpp:63 | mock judges used; mock label on every output not asserted |
| MG-643 FR-010 | indirect | tests/scripts/test_final_reconcile_round5.py:164 | ledger unchanged asserted; no tags and no network not asserted |
| MG-618 FR-010, MG-619 FR-016, MG-634 FR-010 | indirect | tests/CMakeLists.txt:100, :20, :166 | structural only: the check links mg_core and runs in the core-only preset |
| MG-625 SC-003, MG-628 SC-002, MG-629 SC-005, MG-631 SC-002, MG-640 FR-003 | indirect | see JSON | pins or coverage lists present, assertion line not read |
| MG-615 FR-005, FR-006 | none | (git grep `recurrence` in tests) | no test names `longform.theme_recurrence` |
| MG-621 FR-020 | none | | no "apply twice adds nothing" assertion |
| MG-642 FR-015 | none | | no assertion that resume commits the selected song once |

## Untested source modules and entry points

- Source files: 744 under src/. 681 are referenced directly (a test includes the header with the same component and
  stem), 12 through the include graph, 39 only by symbol (a public function or MCP tool they define is named in a
  test), 6 entry `main.cpp` files are driven by process tests, and **6 have no reference**:
  `src/cli/adherence_cli.cpp` and `src/cli/listen_cli.cpp` (driven by `tests/scripts/adherence_cli_check.py` and
  `tests/round5_listening.cmake` through the binary, so not a real gap), `src/mcp/music_context.h` (its .cpp is
  symbol-tested), `src/qt/version.cpp` (7 lines), and `src/analysis/metric_expressive.cpp` and
  `src/analysis/metric_groove.cpp` (tier 4: only regression fixture values such as `groove.timing_deviation` in
  `tests/fixtures/regression/library_v1.txt`, no known-answer test).
- Entry points: 58 CLI subcommands (midigenesis, `mgl`, `listen`, midigenesis_ws and its library/album verbs) and 70
  MCP tools. **All 128 are named in a test** (for example `midigenesis_ws library rebuild` at
  tests/workspace_qt/test_ws_cli.cpp:480, `mgl decompile` at tests/CMakeLists.txt:1756).
- Ranked by risk: tier 1 (paper claims): none unreferenced. Tier 2 (persistence): none. Tier 3: none. Tier 4:
  metric_expressive.cpp, metric_groove.cpp, version.cpp. The gaps are at the requirement level, not the module level.

## Top 10 untested items

1. MG-642 FR-015 (tier 2): selected song committed once, no duplicate on resume. No assertion.
2. MG-621 FR-020 (tier 1, determinism): the lead rule is idempotent and deterministic. No assertion.
3. MG-641 FR-006 (tier 1, determinism): journey records hold no time stamps, random ids or absolute paths. Built in, not asserted.
4. MG-641 SC-005 (tier 1): regenerating all oracles twice gives byte-identical files. None.
5. MG-631 FR-012 (tier 1, mocks never count as real): mock label on every judge output. Indirect only.
6. MG-643 FR-010 (tier 1, offline and no tags): reconcile and handoff tools create no tags and make no network calls. Partial.
7. MG-619 FR-016 (tier 1, offline): lint runs without network or file access. Structural only.
8. MG-615 FR-005/FR-006 (paper metric): `longform.theme_recurrence` value and unknown cases. No test names the metric.
9. MG-638 FR-009 (tier 1, bounded MCP input): the 1..262144 source bound of `mgl.registers` is not asserted.
10. `src/analysis/metric_expressive.cpp`, `metric_groove.cpp` (tier 4): no known-answer test.

## Proposed tests

| # | Name | Asserts | Fixture | Acceptance |
|---|---|---|---|---|
| T1 | `qt.real_song_resume_commits_once` (MG-642 FR-015) | a mock run interrupted after selection, before and after the workspace commit, then resumed, leaves exactly one revision of the selected song; the revision count equals the uninterrupted run | existing mock adapters and spend journal of test_real_song_production | fails if a duplicate revision is created; passes on both interruption points |
| T2 | `core.lead_rule_idempotent` (MG-621 FR-020) | applying the shared lead rule to a plan twice adds nothing the second time (empty report) and gives canonical-identical text; two runs with the same plan and seed give identical MIDI bytes | a lead plan without chord_snap from tests/fixtures/mgl | second report empty; SHA-256 of both outputs equal |
| T3 | `governance.round5_journey_record_hygiene` (MG-641 FR-006, SC-005) | every committed journey oracle has no ISO-8601 time stamp, no drive letter or `/home`/`Users` path, no UUID-shaped id; regenerating twice in temp dirs gives byte-identical files | tests/fixtures/round5_journeys/oracles | 0 matches of the three patterns; 2 regenerations byte-identical |
| T4 | `core.judge_mock_label_everywhere` (MG-631 FR-012) | with a mock judge, every output (flip report JSON, stored verdicts, CLI text) carries the mock label, and an aggregate never counts a mock verdict as real | tests/fixtures/judge/fixed-set.json | every output has the label; real count 0 |
| T5 | `core.theme_recurrence_known_answers` (MG-615 FR-005/006, SC-001/002) | unknown with the named reason for no motifs, no sections, no tagged notes; 0.3 on the corpus pop plan; unknown for imported MIDI | corpus pop plan, an imported .mid | exact values and reason strings |
| T6 | `governance.reconcile_no_side_effects` (MG-643 FR-010) | running the handoff and reconcile tools on a temp copy leaves ledger bytes and `git tag` output unchanged, with `socket.socket` patched to raise | temp copy of .autonomy/ledger.json | ledger hash equal; tag list equal; no socket error raised |
| T7 | `unit.mcp_mgl_registers_bounds` (MG-638 FR-009) | empty source and a 262145-byte source are refused with a stable code; 262144 bytes accepted | generated text | codes match the spec; nothing else changes |

T1, T2, T3 and T6 target tier 1 or 2 rows with no test; T5 targets a metric the paper may cite.

## Limitations

- The classification is heuristic over test text: an assertion near a term is not proof that the requirement is fully
  checked, and a keyword hit is weak evidence. The hand checks above bound this (direct `term+assert` about 40%
  precise; automatic none mostly false for behavioural rows).
- "Linked by a test target" is approximated by the include graph plus symbol names, because every core check links
  all of mg_core.
- Process requirements (evidence files, chapters, ledger records) are counted, not excluded; they inflate "none".

## Reproduction

```bash
git fetch origin
python -I docs/lab/eng-support/tools/rp173_trace.py --rev 44c59d65fb660ac8d2d37d7bda0f51af5d2a9193 \
    --json docs/lab/eng-support/rp173-data.json --md-out <scratch>/tables.md
```

Two runs gave byte-identical JSON (cmp), so SC-005 holds. Run time is about 50 s.
