# Feature Specification: Plain test names without round prefixes

**Feature Branch**: `round8/specs-s45` (spec folder `specs/1165-mg-1165-plain-test-names-without-round-prefixes`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: MG-1165 (engineering allocation draft alloc-eng.md; research B25 test names and round labels widened into
this row by the b148 cross-review; priority P2; batch S4). Scope as drafted: a rename map from `governance.r6_*`,
`research.r7_equiv_*`, `r8_*` and similar names to plain capability names, applied after the test moves; old names kept
resolvable for historical records. Acceptance as drafted: `governance.test_names_plain`: 0 registered names carry a
round prefix; the rename map covers every old name exactly once; historical gate manifests still resolve through the
map. Guard: 0 diffs in frozen or registered files and the paper pin (6e97dd06, Table A1); research docs are reworded
under RP-235. Also covers research B25 (about 210 `governance.r*_` names) and round labels (`r7_oracle_*` and similar).
Predecessors: MG-1033 (capability layout moves of tests, CTest names unchanged during the moves), MG-1087 (retire
obsolete checks and relabel, X06), MG-1163 (every-test audit record, X06); RP-233 (the shared round-wording allow-list,
research/paper `docs/lab/research-review-audit/rp-233/`). Owner basis (PM relay 2026-12-10 18:14 EST): "remove all
mentions of rounds and things from tests and source code and documentation"; 18:15 "All live files; frozen kept
(Rec.)". Today about 680 distinct registered test names contain a round token (r5..r8, roundN) across the governance,
research, cli, core, evidence and other prefixes (lead count on round8/specs-batch2; the exact baseline is taken by
this feature).

## Clarifications

### Session 2026-12-10

Autonomous run (lead brief): each answer is a documented reversible default; no blocking questions.

- Q: How is a new name formed from an old one? → A: Keep the area prefix (`governance.`, `research.`, `cli.`, `core.`,
  `evidence.` and so on) and replace the round segment with the capability from the MG-1163 audit record, for example
  `governance.r6_stats_parity` → `governance.stats_parity`; when two names would collide, the later one gets a plain
  qualifier word from its audit row (never a number or round).
- Q: Where does the rename map live and what does it hold? → A: One tab-separated file `tests/test-rename-map.tsv`
  with header `kind old new feature` (kind `test` or `label`; new is a name or `retired`; feature is the MG id that
  renamed or retired it), sorted by old name; the ledger tools read it, nothing else copies it.
- Q: Are ledger records and gate manifests rewritten to the new names? → A: No. Recorded ledger fields and manifests stay
  byte-identical; the ledger's record, premerge and evidence commands resolve old names through the map when they read
  them, and the evidence report shows the current name beside the recorded one.
- Q: Do labels follow the same rule as test names? → A: Yes. Labels with a round token (for example `r7_oracle_*`) are
  renamed in the same map with kind `label`; the MG-1164 group labels (`governance_docs`, `tier_*`) already have no
  round token and are not renamed.

## User Scenarios & Testing *(mandatory)*

The users are a contributor reading test output, who should see what a test checks rather than which round added it,
and the lead and research, who must still resolve every old name found in gate manifests, ledger records and the
paper.

### User Story 1 - Test names say what they check (Priority: P1)

After the change, every registered test and test label has a plain capability name with no round token, so
`ctest -N` reads as a list of capabilities.

**Why this priority**: the owner's "no rounds" rule; test names are the most-read round wording in the repository.

**Independent Test**: list the registered test names and labels; none contains a round token as a whole word or as a
name segment.

**Acceptance Scenarios**:

1. **Given** the configured Release build after the rename, **When** `governance.test_names_plain` runs, **Then** it
   reports 0 registered test names and 0 labels with a round token and passes.
2. **Given** a planted registration named `governance.r9_example`, **Then** the check fails and names it.
3. **Given** the test count before and after, **Then** they are equal (renames only, no test added or lost).

---

### User Story 2 - Old names still resolve (Priority: P1)

A rename map lists every old name once with its new name. The ledger and anyone reading a historical gate manifest,
ledger record or the paper can look up an old name and find the current test.

**Why this priority**: recorded features cite old test names in frozen manifests that cannot be edited.

**Independent Test**: resolve every test name found in the recorded gate manifests through the map; each resolves to a
registered test or to a recorded retirement.

**Acceptance Scenarios**:

1. **Given** the rename map, **Then** every old name appears exactly once and every new name is unique and registered.
2. **Given** every test name cited by recorded gate manifests, **When** resolved through the map, **Then** each
   resolves to one current test or to a retirement entry from MG-1087; unresolved = 0.
3. **Given** a planted map with an old name listed twice, or a new name not registered, **Then** the check fails.

---

### User Story 3 - Frozen and registered files are untouched (Priority: P1)

The rename changes no frozen record, no registered file (the 23 tools/ledger/repath.cpp registration paths), no gated
spec folder and nothing pinned by the paper (6e97dd06, Table A1).

**Why this priority**: those files are evidence; editing them breaks their hashes.

**Independent Test**: diff the protected file set before and after; 0 changed bytes.

**Acceptance Scenarios**:

1. **Given** the protected file set (frozen records, registration paths, gated specs, paper pin files), **Then** the
   diff is empty.
2. **Given** research docs under docs/lab that cite old names, **Then** this feature does not edit them; research
   rewords them under RP-235 using the map.

### Edge Cases

- A round token inside a capability word (for example "background", "around") is not a round token; matching uses the
  RP-233 whole-word rule and name-segment rule (segments split on `.` and `_`).
- Two old tests that would get the same plain name: the map gives distinct names; a collision fails the check.
- A test retired by MG-1087 before this feature: it appears in the map as retired, not renamed.
- A registration or reader that lives inside a protected file (FR-007): the file is not edited; implementation stops
  for that name and reports it to the lead, because FR-001 and FR-007 cannot both hold for it.
- Fixture paths or test data folders that contain round names: out of scope here (MG-1187, MG-1188); only test names
  and labels change.
- Test names that external tools or CI filter by: updated in the same change (MG-1164 named groups make this a label
  edit, not a pattern edit).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every registered CTest name and label MUST be free of round tokens. A name is split into segments at
  each `.` and `_`; a segment is a round token when it is `round`, `round` followed only by digits, or `r` followed
  only by digits (r5, r12). This is the RP-233 whole-word rule, whose term list is
  `docs/lab/history-words/research-terms.txt` (MG-1184); a segment such as `background` is never a token.
- **FR-002**: A rename map file MUST list each old name exactly once with either its new name or `retired`, and the
  feature id in its `feature` column (MG-1165 for a rename, the retiring id such as MG-1087 for a retirement).
- **FR-003**: Every new name MUST be unique, registered, and describe the checked capability in plain words.
- **FR-004**: The registered test count after the rename MUST equal the count before it (this feature retires
  nothing; MG-1087's retirements happen before the baseline). The before and after sorted name and label lists are kept
  in this feature's `evidence/` folder.
- **FR-005**: `governance.test_names_plain` (run as `mg_ledger test-names --build-dir <configured Release tree>`) MUST
  fail on any round-token name or label, any duplicate old name, any unregistered new name and any name collision,
  naming each item. It exits 0 with no findings, 1 with findings and 2 on a bad option or an unreadable map or tree,
  finishes in under 30 seconds, and uses plain string steps (no regular expressions).
- **FR-006**: Every test name cited by a recorded gate manifest (tracked manifests and those under
  `.autonomy/evidence`) or by a ledger record MUST resolve to a registered name directly or through the map; a name
  that does neither is listed as unresolved, and unresolved MUST be 0. The ledger's record and premerge checks MUST
  accept old names through the map. The result is written to `evidence/manifest-resolution.tsv`.
- **FR-007**: The rename MUST change 0 bytes in frozen records, the 23 registration paths, gated spec folders and the
  paper pin (6e97dd06, Table A1), shown by the sha256 of each file in that set before and after
  (`evidence/protected-set.tsv`).
- **FR-008**: Research docs under docs/lab MUST NOT be edited by this feature; the map is the input research uses for
  RP-235.
- **FR-009**: The rename MUST run after MG-1033's capability moves, so each test is renamed once.
- **FR-010**: The check MUST have planted fixtures: a round-token name, a round-token label, a duplicate map row, an
  unregistered new name, and a word that only contains "round" inside another word (passes).

- **FR-011**: A new name MUST keep the area prefix and replace the round segment with the capability word(s) from the
  MG-1163 audit row; a collision MUST be resolved with a plain qualifier word taken from that audit row, never a number
  or round token; an unresolved collision fails the check (FR-005).
- **FR-012**: The map MUST be the single file `tests/test-rename-map.tsv` with header `kind old new feature`, kind
  `test` or `label`, new a name or `retired`, sorted by old name.
- **FR-013**: Ledger records and gate manifests MUST NOT be rewritten; the ledger's record, premerge and evidence
  commands MUST resolve old names through the map and show the current name beside the recorded one.
- **FR-014**: Labels with a round token MUST be renamed in the same map (kind `label`).
- **FR-015**: Every live place that names a test or label MUST be updated in the same change: CI workflows and their
  known-failure lists (for example `.github/macos/known-test-failures-core.txt`), gate list and waiver files, preset
  filters and maintained docs. Records (ledger, manifests, past `known-flaky.txt`, specs/, research docs) are not
  updated; they resolve through the map.
- **FR-016**: CMake helper-function identifiers that hold a round token are not test names and are out of scope here;
  file and folder names belong to MG-1186 and MG-1188, and wording inside files to MG-1185.

### Key Entities

- **Rename map**: old name, new name or "retired", retiring feature id, owning area.
- **Protected file set**: frozen records, registration paths, gated specs, paper pin files, with their hashes.
- **Manifest resolution report**: every manifest-cited name with its resolved current name or retirement.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 registered test names and 0 labels carry a round token (check output).
- **SC-002**: The rename map covers 100% of the old names exactly once.
- **SC-003**: 0 unresolved names across all recorded gate manifests.
- **SC-004**: 0 changed bytes in the protected file set.
- **SC-005**: Test count before = after (FR-004).

## Assumptions

- MG-1033 has moved the tests to capability folders and MG-1087 has relabelled and retired obsolete checks before this
  feature implements (both X06); MG-1164's named groups exist, so presets select by label rather than by name.
- MG-1163's every-test audit record provides each test's capability, which seeds the new names.
- The RP-233 terms list and allow-list are the shared definition of a round token; MG-1185's
  `governance.no_round_wording` covers wording in files, this feature covers registered names and labels.
- No product behaviour changes; only test names, labels and the ledger's name lookup.
