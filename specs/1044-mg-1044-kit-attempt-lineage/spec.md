# Feature Specification: Kit attempt lineage, artifact integrity, fidelity checker and replay (MG-1044)

**Feature Branch**: `round8/mg-1042-1110-expkit` (spec folder `specs/1044-mg-1044-kit-attempt-lineage`)

**Created**: 2026-12-09

**Status**: Draft (pipelined: specify..analyze; implement waits for MG-1043 implement)

**Input**: User description: "MG-1044 (F46 KIT-03, group G10): attempt lineage, artifact integrity, sanitized view,
atomicity, curated collection and replay with no model call, reusing manifest/journal/index.csv; plus the folded
scope: S-8 fidelity fields and a rules-file checker, S9 codes and M7/M8 rows, typed refusal_code with a closed status
set, first_request_sha256 and scope_stripped_request_sha256, FB-011 planted swap, FB-015 index re-check. Acceptance
R8F32-AC01..AC06."

Sources: round8-plan.md entry MG-1044; round8-master-plan.md section 6 (R8F32-AC01..AC06); fold register rows for
MG-1044: `rev10-round8-handoff.md` at 32c168faf section 9 (S-8 fields and the ten planted records);
`s9-s11-protocol-clauses.md` at 297361a3a (sha256 a65e156e...), clauses S9-2, S9-3, S9-5 (mechanisms M1-M8, added
fields, per-mechanism planted table), S9-6, S9-7 to S9-12b, S9-13, S9-14, S9-15; `t4-refusal-code-check.md` at
f7dbb4411 section 4 and `round8-amendments-study400.md` at f28633904 section 1 (typed `refusal_code`, closed status
set, nine tests); `design-gap-routes.md` at f7dbb4411 sections 2.1, 4 and 6 (`first_request_sha256`,
`paired_attempt_id`, `reply_kind`, `scope_stripped_request_sha256`); findings FB-006, FB-011, FB-015, FB-070.

## Clarifications

### Session 2026-12-09

- Q: Is MG-1044 one implementation unit or split under cycle-time rule 7 (estimate about 7 h)? → A: One feature id,
  two implementation slices on the same spec: slice a (US1-US6: lineage, integrity, sanitize, recover, curate,
  replay) and slice b (US7-US8: fidelity checker, refusal code, status set); the split is reported to the PM, no new
  id is allocated by this agent.
- Q: Which record fields does the sanitized view keep? → A: An allow-list: ids (`attempt_id`, `unit`, `retry_of`,
  `brief_id`, `arm`, `replicate`, `paired_attempt_id`), `status`, `refusal_code`, `route`, `reply_kind`, `effort`,
  seeds and order index, counts (`provider_calls`, `repairs`), model ids, every `*_sha256` field, `endpoint_host` only
  when loopback (else replaced by `remote`), and `reason` redacted; everything else is dropped and listed.
- Q: What wire log does the pre-dispatch timing rule and `provider_calls` read? → A: An optional `--wire-log` in
  `mg.kit.wire/1` JSON lines (`attempt_id`, `seq`, `host`, `model_served`, `key_label`, `logged_at`), written by the
  kit's transport seam; MG-1078 maps the live wire log to it. Without it, timing and per-call rules report
  `not_checked`, never pass.
- Q: What is the denominator of the per-arm failure rate and the 5% flag? → A: Scored cells = units of that arm (the
  first attempt of each unit, retries linked, not counted); rate = failing units / scored units; flagged when above
  5% (1/20 not flagged, 2/20 flagged).
- Q: What must a curated pick give for rights? → A: A required `rights` text of 1-300 characters and a `reason` of
  1-300 characters per pick, plus `chooser`; empty values are refused.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Attempts keep their lineage; a retry is not a new unit (Priority: P1)

Every attempt in a kit run folder is one line family in `attempts.jsonl` with a distinct id. A retry or repair of an
attempt records `retry_of` (the attempt it repeats) and shares that attempt's unit; a skipped attempt is recorded as
`not_run` with its reason. `kit lineage` lists units and their attempts, so an analysis counts units, never retries.

**Why this priority**: R8F32-AC01 (distinct ids and unit relationships; retry not a new independent N); T4 reads
only the first attempt of a unit.

**Independent Test**: a planted run folder with one success, one failure, one retry of that failure and one skipped
attempt; query lineage; count units and attempts.

**Acceptance Scenarios**:

1. **Given** the planted run folder, **When** `kit lineage` runs, **Then** it reports 4 attempt ids (all distinct), 3
   units, the retry linked to its first attempt, and the skipped attempt `not_run` with its reason.
2. **Given** a retry line whose `retry_of` names an attempt in another unit, **When** `kit lineage` runs, **Then** it
   fails `evidence.kit.lineage` naming both ids.
3. **Given** a unit whose first attempt is `refused` and whose repair is `ok`, **When** lineage is queried, **Then**
   the unit's first-attempt status is `refused` and its code is the first attempt's `refusal_code`.

---

### User Story 2 - Artifact and index integrity (Priority: P1)

Every accepted artifact is listed in the run's `index.csv` with its sha256 and byte size. `kit verify` re-reads every
listed file, recomputes the sha256 and, for MIDI files, parses them canonically; a changed byte, a missing file or an
unlisted file in the artifacts folder is reported by path. The same command checks any `index.csv` given to it
(FB-015), so research no longer hashes files one by one.

**Why this priority**: R8F32-AC02 (tamper caught; missing file explicit); FB-015.

**Independent Test**: verify a clean planted run folder (pass); change one MIDI byte (sha256 mismatch and parse
result named), delete one listed file (missing), add one unlisted file (unlisted).

**Acceptance Scenarios**:

1. **Given** a clean run folder, **When** `kit verify --run-dir DIR` runs, **Then** it passes and reports the number
   of files checked.
2. **Given** one MIDI byte changed after the write, **When** `kit verify` runs, **Then** it fails naming the file with
   `sha256_mismatch` and the canonical parse outcome.
3. **Given** a listed file missing, **When** `kit verify` runs, **Then** it fails with `missing` and the path; it
   never reports the file as passing.
4. **Given** any `index.csv` and its root folder, **When** `kit verify --index FILE --root DIR` runs, **Then** every
   row is checked and each difference is named by path.

---

### User Story 3 - A sanitized view carries no secret (Priority: P1)

Raw attempt records may contain request text, local paths and error lines. `kit sanitize` writes a published view of a
run folder: the same structure with every field from an allow-list kept, every other field dropped, and redaction
applied to the free-text fields it keeps. The raw folder is never changed and the view names the raw folder's sha256
listing, not its path.

**Why this priority**: R8F32-AC03 (no sensitive value in the published view; raw access restricted).

**Independent Test**: plant a fake key (`sk-ant-api03-TESTONLY...`), a user home path and a host name in records and
error lines; sanitize; search the view for each planted value.

**Acceptance Scenarios**:

1. **Given** the planted secrets, **When** `kit sanitize --run-dir DIR --out VIEW` runs, **Then** none of the planted
   values occurs anywhere in VIEW and the hashes needed for checking (artifact, request and lock hashes) are kept.
2. **Given** VIEW is inside the raw run folder or equal to it, **When** sanitize runs, **Then** it refuses
   (`evidence.kit.view_inside_raw`).
3. **Given** a record field not on the allow-list, **When** sanitize runs, **Then** the field is dropped and the view
   lists the dropped field names.

---

### User Story 4 - No phantom success after a crash (Priority: P1)

A crash between writing an artifact and its index row, or between the index row and the attempt's terminal line, must
never leave an attempt that looks accepted. `kit recover` reads the journal and the folder, marks each incomplete
attempt `incomplete` with the step it stopped at, and never overwrites an existing accepted artifact.

**Why this priority**: R8F32-AC04 (incomplete status explicit, no phantom; no overwrite).

**Independent Test**: use journal pause hooks to kill the writer at each of the three write points; run `kit recover`;
check statuses and that no accepted artifact changed.

**Acceptance Scenarios**:

1. **Given** a kill after the artifact rename but before the index row, **When** `kit recover` runs, **Then** the
   attempt is `incomplete` (`stopped_at: index`) and the artifact is not in `index.csv`.
2. **Given** a kill after the index row but before the terminal line, **When** `kit recover` runs, **Then** the
   attempt is `incomplete` (`stopped_at: terminal`) and is not counted as `ok`.
3. **Given** an accepted artifact with the same name as a recovered attempt's output, **When** recovery or a resumed
   run writes, **Then** the existing file is unchanged and the write is refused (`evidence.kit.no_overwrite`).

---

### User Story 5 - A curated sample is labelled, never evidence (Priority: P2)

An operator may pick useful outputs from a run into a separate curated collection. `kit curate` writes a collection
record that lists each chosen attempt with its source run, sha256, selection reason, the person or step that chose it
and the rights note; the record states `selection: curated` and `evidence_use: not_unbiased`. The all-attempt set is
unchanged.

**Why this priority**: R8F32-AC05.

**Independent Test**: curate two of six planted attempts; read the collection record; try to curate an attempt that
is not `ok`.

**Acceptance Scenarios**:

1. **Given** two chosen attempts with reasons, **When** `kit curate` runs, **Then** the record lists both with
   provenance and rights and carries `evidence_use: not_unbiased`; the run folder is byte-unchanged.
2. **Given** a chosen attempt that is not `ok` or whose sha256 does not verify, **When** `kit curate` runs, **Then** it
   refuses naming the attempt.

---

### User Story 6 - Replay reproduces offline or says why it cannot (Priority: P2)

`kit replay` re-runs a recorded plan offline: operations that need no provider rerun natively and compare output
hashes; provider-using attempts read their recorded response from the run folder and never call any model. If the
recorded build, tool version or an operation version is not available, replay reports `unavailable` naming the
version and runs nothing.

**Why this priority**: R8F32-AC06 (declared equality or clear unavailable; no automatic model call).

**Independent Test**: replay a planted mock run (all hashes equal, spy real sends 0); replay with a missing recorded
response (that attempt `unavailable`); replay with a recorded operation version the tool lacks (`unavailable`, nothing
run).

**Acceptance Scenarios**:

1. **Given** a planted run made by the current tool, **When** `kit replay` runs, **Then** every attempt reports
   `equal` or `differs` with both hashes, and the transport spy shows 0 real sends.
2. **Given** a recorded operation version the tool does not have, **When** `kit replay` runs, **Then** the result is
   `unavailable: operation <id>/<version>` and no attempt runs.

---

### User Story 7 - Fidelity checker on a rules file (Priority: P1)

Each attempt record carries the S-8 and S9 fidelity fields. `kit fidelity` checks every attempt of a block against a
rules file (data, not code) keyed by mechanism (M1-M8), the brief manifest, the plan's seed derivation and the
registration pins, and writes one verdict per attempt with every failure code. A failure never removes an attempt: the
output lists the same attempts with and without flags, a per-arm table, and the 5% flag.

**Why this priority**: FB-006 (blocks the 400 USD study), S9-13 (the checker must pass every planted row before the
paid pilot), FB-011 (planted swap), FB-070/T4 (refusal code).

**Independent Test**: the planted record families below, each with its expected verdict written by hand from the
research tables (never by running the checker).

**Acceptance Scenarios**:

1. **Given** the ten planted records of rev10 section 9, **When** `kit fidelity` runs, **Then** each verdict matches
   the table (pass; `lock_not_applied`; `request_differs`; `lock_applied`; `output_not_base`; `provider_called`;
   `non_loopback`; `model_mismatch`; 1 of 20 not flagged; 2 of 20 flagged).
2. **Given** the S9-5 per-mechanism table (one pass and one fail record for each of M1-M8) and the two extra rows
   (B with context K: `context_given`; C with route paid: `route_mismatch`), **When** the checker runs, **Then** every
   verdict matches.
3. **Given** one planted record for each S9-13 code (`field_missing`, `effort_mismatch`, `seed_mismatch`,
   `record_pin_mismatch`, `resend_uncertain`, `rollover_unannounced`, `repair_limit`, `refusal_code_missing`,
   `template_mismatch`, `route_mismatch`, `context_given`, `context_mismatch`, `context_empty`, `pair_differs`,
   `scope_not_whole`), **When** the checker runs, **Then** each fails with its code.
4. **Given** two attempts of one brief whose `arm_order_index` values are swapped against the plan's seed derivation
   (FB-011), **When** the checker runs, **Then** both fail `seed_mismatch`.
5. **Given** a W attempt whose `first_request_sha256` differs by one byte from the paired S attempt's
   `scope_stripped_request_sha256`, or an S-nolock attempt whose `first_request_sha256` differs from its paired S,
   **When** the checker runs, **Then** it fails `request_differs`.

---

### User Story 8 - Typed refusal code and a closed status set (Priority: P1)

Every attempt record has a terminal `status` from a closed set and a typed `refusal_code` beside the free `reason`.
The code is the workspace code verbatim (`ws.service.locked` for a lock refusal), never the MCP rename. It is empty
unless the status is `refused`.

**Why this priority**: FB-070 / funding trigger T4 (without it T4 is unknown and H3 is not funded); study400 section 1
nine tests.

**Independent Test**: the nine planted mock-only records of study400 section 1.3.

**Acceptance Scenarios**:

1. S record `refused` with `refusal_code` `ws.service.locked` passes.
2. The same record without the `refusal_code` field fails `field_missing`.
3. `refused` with an empty code fails `refusal_code_missing`.
4. `ok` with a non-empty code fails `refusal_code_unexpected`.
5. A compile failure is recorded `invalid_export` (or the MGL error code), never `refused`, and never carries
   `ws.service.locked`; a record that does is `refusal_code_unexpected`.
6. A code `mcp.compile.locked` fails `refusal_code_missing` (the literal workspace code is required).
7. First attempt `refused`, repair `ok`: the checker reports the first attempt's code and the repair is linked, not a
   new unit.
8. A status outside the closed set fails record validation (`evidence.kit.status_unknown`).
9. The bench route is untouched: the existing comparative-benchmark tests and goldens pass unchanged.

### Edge Cases

- An `attempts.jsonl` line that is not valid JSON or is truncated (crash mid-line) is reported by line number and
  treated as `incomplete` for its attempt; the file is never rewritten.
- Two lines claim the same attempt id with different units: `evidence.kit.lineage`.
- An `index.csv` row with a path that escapes the root (`..`, absolute, drive letter) is refused before any file is
  opened.
- A rules file whose sha256 differs from the value given on the command line (`--rules-sha256`) is refused; the
  checker output always names the rules-file sha256 and checker version (S9-13).
- A rules file naming a mechanism outside M1-M8 or an unknown failure code is refused.
- A block with zero attempts produces an empty verdict list and no 5% flag, not an error.
- Pre-dispatch fields must be written before the first wire-log line of an attempt: a record whose pre-dispatch line is
  later than its first wire-log line fails `field_missing` for the late fields (S9-2 record rule) when a wire log is
  given.
- `kit sanitize` on a run folder with no records writes an empty view with its listing.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each attempt record MUST carry `attempt_id`, `unit`, `retry_of` (empty for a first attempt),
  `replicate`, `status`, `refusal_code`, `reason`; `kit lineage --run-dir DIR` MUST report attempts, units, first
  attempts and retry links, and fail `evidence.kit.lineage` on a retry across units or a duplicate id.
- **FR-002**: `status` MUST be one of the closed set `ok`, `refused`, `provider_error`, `uncertain`,
  `invalid_export`, `not_sent`, `not_run`, `failed`, `timeout`, `child_failed`, `cancelled`, `incomplete`; any other
  value fails `evidence.kit.status_unknown`. The first seven are the funding-note values (T2, T4); the rest are the
  kit-run values of MG-1043 plus `incomplete`.
- **FR-003**: `refusal_code` MUST be present on every record, hold the workspace code verbatim, be empty unless
  `status` is `refused`, and never be the MCP rename; the checker codes are `field_missing` (absent),
  `refusal_code_missing` (refused S, S-nolock or D with an empty or non-workspace code) and
  `refusal_code_unexpected` (non-empty code with another status).
- **FR-004**: Every accepted artifact MUST have an `index.csv` row (path relative to the run folder, bytes, sha256);
  `kit verify --run-dir DIR` and `kit verify --index FILE --root DIR` MUST recompute every listed sha256, parse
  listed MIDI files canonically, and report `sha256_mismatch`, `size_mismatch`, `parse_failed`, `missing` and
  `unlisted` by path; exit 5 on any finding.
- **FR-005**: `kit sanitize --run-dir DIR --out VIEW` MUST copy only allow-listed fields, apply the evidence redaction
  to kept free-text fields, keep only the allow-list of the Clarifications (non-loopback `endpoint_host` becomes
  `remote`), list dropped field names, record the raw folder's sha256 listing instead of its path,
  refuse a VIEW inside or equal to DIR, and leave DIR byte-unchanged.
- **FR-006**: Writes MUST follow artifact (temporary name, rename) → index row → terminal attempt line; `kit recover
  --run-dir DIR` MUST mark every attempt without a terminal line `incomplete` with `stopped_at` (`artifact`, `index`
  or `terminal`), append (never rewrite) its result, and refuse any write onto an existing accepted artifact
  (`evidence.kit.no_overwrite`).
- **FR-007**: `kit curate --run-dir DIR --pick FILE --out FILE` MUST write `mg.kit.curated/1` with, per chosen
  attempt, source run, attempt id, artifact sha256, selection reason (1-300 characters), chooser, rights note (1-300 characters, required), and the record fields
  `selection: curated` and `evidence_use: not_unbiased`; it refuses an attempt that is not `ok` or does not verify.
- **FR-008**: `kit replay --run-dir DIR --out DIR2` MUST rerun no-provider operations natively and compare output
  hashes (`equal`/`differs`), read recorded responses for provider-using attempts through the transport spy (real
  sends 0); this feature makes the transport seam record each response as `responses/<attempt_id>-<seq>.json` (with
  its sha256 in the attempt's terminal line) so a replay has something to read; and report `unavailable` with the missing version or response and run nothing for that scope.
- **FR-009**: Each attempt record MUST carry the fidelity fields of S9-2 (`lock_table_sha256`,
  `request_template_sha256`, `brief_id`, `arm`, `replicate`, `endpoint_host` per call, `provider_calls`,
  `base_sha256`, `output_sha256`, `model_requested`, `model_pinned`, `model_served` per call, `effort`, `brief_seed`,
  `arm_order_index`, `repairs`, `protocol_sha256`, `release_sha`), the S9-5 added fields (`route`, `context_sha256`,
  `regen_scope_sha256`) and the route fields of design-gap-routes (`first_request_sha256`, `paired_attempt_id`,
  `reply_kind`, and on S attempts `scope_stripped_request_sha256`). Pre-dispatch fields are written in the attempt's
  `started` line.
- **FR-010**: `kit fidelity --records DIR --rules FILE --rules-sha256 HEX --manifest FILE --plan FILE --pins FILE
  [--wire-log FILE] --out FILE` MUST apply the rules file (`mg.kit.fidelity_rules/1`: per mechanism, required fields
  and the rule clauses S9-6 to S9-12b) and write `mg.kit.fidelity/1`: one verdict per attempt with every failure code
  and field, the per-arm table (cells, failing cells, counts per code), the per-arm failure rate over scored units (first
  attempts; retries linked, not counted) and the 5% flag (flag when the rate is above 5%); rules that need the wire log
  report `not_checked` without `--wire-log` (`mg.kit.wire/1`), never pass; the rules-file sha256 and checker version.
- **FR-011**: The checker MUST implement the codes `field_missing`, `effort_mismatch`, `seed_mismatch`,
  `record_pin_mismatch`, `resend_uncertain`, `rollover_unannounced`, `repair_limit`, `refusal_code_missing`,
  `refusal_code_unexpected`, `template_mismatch`, `route_mismatch`, `provider_called`, `context_given`,
  `context_mismatch`, `context_empty`, `pair_differs`, `scope_not_whole`, `lock_not_applied`, `lock_applied`,
  `request_differs`, `output_not_base`, `non_loopback`, `model_mismatch`.
- **FR-011a**: The S9-6 codes (`model_mismatch`, `effort_mismatch`, `seed_mismatch`, `record_pin_mismatch`,
  `resend_uncertain`, `rollover_unannounced`, `repair_limit`) MUST apply to attempts whose route is `paid`, and to
  `loopback` attempts as S9-12 states; `seed_mismatch` and `record_pin_mismatch` also apply to every arm (S9-6 c, d are
  read on every attempt of the ledger). Route `none` attempts are checked by their mechanism rules only.
- **FR-012**: `seed_mismatch` MUST compare `brief_seed` and `arm_order_index` with the values recomputed by
  `mg.kit.order/1` (MG-1043) from the plan's master seed.
- **FR-013**: `request_differs` MUST compare an S-nolock attempt's `first_request_sha256` with its paired S attempt's
  and a W attempt's `first_request_sha256` with its paired S attempt's `scope_stripped_request_sha256`; the pair is
  `paired_attempt_id`.
- **FR-014**: A fidelity failure MUST never remove an attempt: the output lists every attempt id of the block and its
  count equals the ledger's attempt count (S9-1, S9-14).
- **FR-015**: The checker MUST read records, manifests and rules only and link no generator code other than the
  order generator; expected verdicts in tests come from hand-written tables, never from checker output.
- **FR-016**: All commands MUST be Qt-free, network-free and read-only on their inputs except their named outputs;
  they reuse the existing durable writer, journal append and redaction.
- **FR-017**: Tests MUST use planted records and dev fixtures only; zero provider calls; the bench route and its
  records are unchanged.

### Key Entities

- **Attempt record**: lineage fields, closed status, typed refusal code, reason, fidelity fields (FR-009).
- **Index row**: path, bytes, sha256.
- **Sanitized view**: allow-listed records, dropped-field list, raw listing sha256.
- **Curated collection (`mg.kit.curated/1`)**: chosen attempts with provenance, reason, rights; labels.
- **Fidelity rules file (`mg.kit.fidelity_rules/1`)**: per mechanism required fields and clauses; arm map.
- **Brief manifest**: `lock_set_sha256`, `declared_context_sha256`, `scope_sha256`, `whole_song_scope_sha256` per
  brief.
- **Fidelity result (`mg.kit.fidelity/1`)**: verdicts, per-arm table, rates, flags, rules sha256, checker version.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001** (R8F32-AC01): the planted lineage folder gives 4 distinct ids and 3 units; the cross-unit retry fails.
- **SC-002** (R8F32-AC02, FB-015): 1 changed byte, 1 missing file and 1 unlisted file are each reported by path (3 of
  3); the clean folder passes.
- **SC-003** (R8F32-AC03): 0 of the planted secret values occur in the view; the 3 kinds of check hashes are kept.
- **SC-004** (R8F32-AC04): at each of the 3 kill points the attempt is `incomplete` and 0 accepted artifacts change.
- **SC-005** (R8F32-AC05): the curated record lists 2 of 2 picks with all provenance fields and the two labels; the
  not-ok pick is refused.
- **SC-006** (R8F32-AC06): replay of the planted mock run gives `equal` for every attempt with 0 real sends; both
  unavailable cases name the missing item and run nothing.
- **SC-007** (FB-006, S9-13): 10 of 10 rev10 rows, 18 of 18 S9-5 rows (8 pass, 8 fail, 2 extra) and 1 record per
  S9-13 code give the hand-written verdicts.
- **SC-008** (FB-011, request hashes): the planted swap fails `seed_mismatch` (2 of 2 attempts); both one-byte request
  cases fail `request_differs`.
- **SC-009** (FB-070, study400 1.3): 9 of 9 refusal-code and status tests give the expected result with 0 provider
  calls.

## Assumptions

- MG-1043 supplies the run folder, plan, `attempts.jsonl`, order generator and transport spy; MG-1025 supplies the
  durable writer helpers; MG-1109 writes `refusal_code`, `first_request_sha256` and `scope_stripped_request_sha256`
  for S, W and S-nolock; MG-1078 adds the served-model and authorization checks on live routes.
- The `<P06>` values of S9 (empty-table hash, empty-context hash, template hashes, rules-file sha256) are inputs to the
  checker, not constants in code; tests use planted values.
- Arm D stays held: its rows are in the rules file and planted tests, and no D operation exists.
- The canonical lock-table JSON form follows S9-4 (sorted keys); the P06 form replaces it by rules-file value only.

## Out of Scope

- Writing the S, W and S-nolock records from real requests (MG-1109); live authorization and budget (MG-1078,
  MG-1079); paired statistics and the listening packet (MG-1045).
- Any change to runner_checks.cpp, freeze.cpp, build_record.cpp, run.cpp or runall.cpp before X06.
- Choosing between the REV-14 and master 7.3 designs (the rules file carries the chosen rows at P06).
