# Feature Specification: FS-A fullsong safe spend path (MG-375 variants on the key ring)

**Feature Branch**: `feat/mg-1127-1133-gen` (spec folder `specs/1127-mg-1127-fullsong-safe-spend-path`)

**Created**: 2026-12-11

**Status**: Draft

**Input**: MG-1127 (allocated pending in cdfd64b74 / 506f14967, Round 8 wave 4, group G18; round8-plan.md "MG-1127 — FS-A
fullsong safe spend path"). Scope as allocated: "FS-A (research hand-off b9-fullsong-route-handoff.md on research/paper):
a real mock adapter for `real_validation fullsong --mock` (today it builds the real Claude adapter and sends); a no-send
dry run with W pricing; `--song-cap-usd`; the key ring, the shares, the cap reservation and the 800 credit gate; strict
options (unknown or conflicting options refused); `--variant plan_only|tool_use` (MG-375) on the same path; checkpoint
and no-resend semantics as in aisong; a defaults-identity proof; mock tests. No paid fullsong send happens before this
passes." Research hand-off b9 (research/paper `docs/lab/research-review-audit/agents-1210b/b9-fullsong-route-handoff.md`)
items C1 (W cells), C2, C3 and C9; its route facts R1-R16 are cited as b9 R<n>. Predecessors on the branch: MG-1101
(final turn without tools), MG-1078 (authorization record, no-send dry run, option table, transport spy, fullsong mock
adapters for `ok`/`local_fail`), MG-1079 slice A (share cap, durable reserve, run allowance, deadlines). Followed by
MG-1133 (FS-B study inputs: brief, form, tool-turn bound, matched prompts), MG-1134 (FS-C records and resume) and MG-1144.

## Clarifications

### Session 2026-12-11

Autonomous run (lead brief): each answer is a documented reversible default; no blocking questions.

- Q: Is the 800 USD credit gate a fixed value or an option? → A: A fixed constant (800.000000 USD of ring spent +
  reserved), with no option to raise it; a lane that needs a lower ceiling uses `--song-cap-usd`, the share cap or the
  run allowance. Raising it needs an owner amendment.
- Q: Is `--song-cap-usd` required on a mock key-ring run too? → A: Yes. It is required on every Claude key-ring run that
  is not a dry run, mock or real, so the mock tests prove the same refusal the paid route has; the legacy mock
  spend-file route (no ring) and dry runs take it optionally.
- Q: What counts against the song cap on a resumed run? → A: Only this process's charged amount plus in-flight worst
  cases; a replayed answer charges nothing, and spend of earlier processes of the same song is not re-counted (the share
  cap and the reservation still count it). MG-1134's settings line binds a resume to the same cap.
- Q: Which request does `window_uncertain` make uncertain? → A: The second request the scripted adapter receives in the
  run: it returns a timeout failure after the dispatch line (not a before-sending failure), so the wire guard halts and
  the checkpoint holds a dispatch without an answer.

## User Scenarios & Testing *(mandatory)*

The users are the research lead, who must run the 400 USD tools study's two fullsong arms (P = `plan_only`, T =
`tool_use`) on the paid key ring without losing money to an unsafe route, and the engineering lead, who must show before
any paid fullsong send that the route can only spend what the run, the song, the share and the ring allow. Today the
dry run is fixed (MG-1078) but still prices every window with a fixed 4000-token guess and the default tool loop; there is
no per-song cap (b9 R4); a mock run answers fullsong windows with an MGL plan or a commentary, so no window can ever be
accepted on the mock path (b9 R3); several options fall back silently to defaults on a bad value (b9 R15); and the
legacy `--key-file` route still exists for fullsong.

### User Story 1 - A mock fullsong run never reaches a provider and still exercises every window outcome (Priority: P1)

The engineering lead runs `real_validation fullsong --mock yes` for both variants with scripted window answers: a valid
answer, an invalid answer then a valid one (repair), tool calls then an answer (T), tool calls that never end (T, the
loop limit or the MG-1101 final turn), and a request that times out after dispatch (uncertain). No real adapter is built
and no transport is touched.

**Why this priority**: every other acceptance check of this feature and of MG-1133/1134/1144 runs on this mock path.

**Independent Test**: `fullsong.fsa_mock_route` (tests/qt/fs/fsa_mock_route.cpp): a 2-window mock run per variant and
script; the transport spy counts 0 transport attempts, 0 host lookups and 0 network objects; the scripted adapter's send
count equals the expected count.

**Acceptance Scenarios**:

1. **Given** `--mock yes --mock-script window_ok --windows keys:<2 keys>` and variant `plan_only`, **When** the run
   ends, **Then** both windows are accepted on the first attempt, the adapter got exactly 2 requests, and the spy counts
   0 transport attempts.
2. **Given** `--mock-script window_repair`, **When** the run ends, **Then** each window is accepted after one repair
   (2 requests per window in P), and the repair turn carries the validator's issue codes.
3. **Given** variant `tool_use` and `--mock-script window_tools`, **When** the run ends, **Then** each window's first
   reply is one read-only tool call, the second is a valid answer, and the report counts 1 tool call per window.
4. **Given** variant `tool_use` and `--mock-script window_loop`, **When** the run ends, **Then** every attempt stops at
   the tool loop's iteration bound (with `tool.loop_limit` or the MG-1101 final turn when that option is on) and no
   attempt sends more requests than the bound.
5. **Given** `--provider claude --mock yes` and no `--key-ring-ledger`, **When** the run starts, **Then** it exits 2
   before any chain is built (a Claude mock fullsong run uses the mock key ring; it never reads a key file).

---

### User Story 2 - The dry run prices every provider window with its real worst case W (Priority: P1)

The research lead runs `fullsong --dry-run yes` for each variant to freeze a per-song cap. Each window cell is priced from
the request the run would really send for that window (system text, user turn and, in T, the offered tool definitions),
for (repairs + 1) attempts of 1 request (P) or of the tool loop's iteration bound (T), growing per later request as the
other dry runs do.

**Why this priority**: the per-song cap (US3) and the credit gate are set from W; a W built from a fixed guess can
understate.

**Independent Test**: `fullsong.fsa_dry_run_w`: a dry run of a 2-window selection per variant; W per cell equals hand
arithmetic from the recorded first-input tokens; 0 sends; share and ledger files byte-unchanged.

**Acceptance Scenarios**:

1. **Given** a 2-window selection, **When** the dry run ends, **Then** `dry-run.json` has 2 cells, each with
   `first_input_tokens` equal to the input upper estimate of that window's real first request plus the wire guard's
   400-token margin, `requests` = (repairs + 1) x (1 in P, the iteration bound in T) x (critique rounds + 1), and
   `worst_usd` equal to the dry-run growth rule over those values; the run total is their sum.
2. **Given** the same settings, **When** the T and P dry runs are compared, **Then** T's W is at least P's W for every
   cell, and W grows with repairs and with the iteration bound.
3. **Given** `--dry-run maybe`, **When** the run starts, **Then** it exits 2 and the spy counts 0.
4. **Given** a ring dry run whose W does not fit the credit gate or the share room, **When** it ends, **Then** the verdict
   is refused, exit 3, nothing sent.

---

### User Story 3 - A per-song cap and the 800 USD credit gate refuse before any send that could exceed them (Priority: P1)

A Claude fullsong run on the key ring takes `--song-cap-usd X`. Before every send the wire guard checks this run's
charged plus in-flight plus the request's worst case against X, beside the share cap, the profile cap, the ring's
combined cap and the run allowance that already exist. A ring run also checks the credit gate: the ring's spent plus
reserved amount plus this request's worst case stays within 800 USD.

**Why this priority**: without it one long T song can drain a share; the owner's ring rule caps the ring at 800 USD of
credit for these lanes.

**Independent Test**: `fullsong.fsa_song_cap` (mock key ring): a song cap below the second request's worst case gives
exactly 1 mock send, then `real.song_cap`; nothing more is sent; the ledger shows 1 charge and no open reservation.

**Acceptance Scenarios**:

1. **Given** a mock ring run with `--song-cap-usd` just above one request's worst case, **When** the second request is
   due, **Then** it is refused with `real.song_cap`, the run halts (later windows `real.halted`), exit 3, and
   `result.json` records `song_cap_usd`, `charged_usd` and `stop_reason` = `song_cap`.
2. **Given** a Claude ring run (mock or real) without `--song-cap-usd`, **When** it starts, **Then** it exits 2 before any
   chain is built.
3. **Given** `--song-cap-usd` above the share's room (cap minus committed), **When** the run starts, **Then** it exits 3
   with `budget.song_cap_over_room` before any chain is built.
4. **Given** a mock ring ledger whose spent plus reserved amount plus the first request's worst case exceeds 800 USD,
   **When** the first request is due, **Then** it is refused with `budget.credit_gate`, nothing is sent, exit 3.
5. **Given** `--song-cap-usd` with `--provider local` or `--variant offline`, **When** the run starts, **Then** it exits 2
   (a conflicting option).

---

### User Story 4 - Strict options: a bad, unknown or conflicting option never changes an arm silently (Priority: P2)

Every fullsong option value is checked: integers in a range, yes|no flags, known window selections and keys, known
variants and mock scripts. T-only options given with `plan_only` are refused. Every refusal comes before the workspace,
the checkpoint, the chain or any ledger is touched.

**Independent Test**: `fullsong.fsa_strict_options`: a table of bad values, each exits 2 with spy 0 and no file in
`--out` other than none or an error record; the ledger and spend files are unchanged.

**Acceptance Scenarios**:

1. **Given** `--repairs x`, `--repairs 9`, `--critique -1`, `--workers 0`, `--max-tokens 0`, `--timeout 0`,
   `--check-draft maybe`, `--rich-tools 1`, `--no-think on`, `--windows some`, `--windows keys:` (empty),
   `--windows keys:not-a-window`, `--variant both` or `--mock maybe`, **When** the run starts, **Then** it exits 2.
2. **Given** `--rich-tools yes --variant plan_only`, **When** the run starts, **Then** it exits 2 (T-only option in P).
3. **Given** `--key-file X` on fullsong, **When** the run starts, **Then** it exits 2 with `real.unknown_option` and the
   file is never opened.
4. **Given** every value used by the recorded MG-375 and X38 command lines (repairs 0-2, critique 0-1, workers 1-4,
   max tokens 3000 and 8192, timeout 300-900, windows all, first-window-per-track and keys:), **When** the run starts,
   **Then** the values are accepted.

---

### User Story 5 - Both variants checkpoint, never resend an uncertain request, and keep today's defaults (Priority: P2)

A fullsong run with `--checkpoint` saves each answer; a rerun replays them; a request dispatched without a saved answer
is never resent (`real.uncertain`). With no new option, requests and the song are byte-identical to the build before
this feature.

**Independent Test**: `fullsong.fsa_resume_identity`: (a) mock run with `window_uncertain` (request 2 times out after
dispatch), then a rerun with the same checkpoint: the first answer is replayed with no send, the second window records
`uncertain_not_resent`, and nothing is sent for it, in both variants; (b) defaults-identity: a mock run with the default
options produces request hashes and a final song hash equal to the golden values in `tests/fixtures/mg1127/` recorded
on the build before this feature.

**Acceptance Scenarios**:

1. **Given** a P or T mock run with `--checkpoint F` and `--mock-script window_uncertain`, **When** it is rerun with the
   same options, **Then** answered requests are replayed (adapter sends 0 for them), the uncertain request is not resent,
   and its window fails with `real.uncertain`.
2. **Given** no new option (`--mock yes`, script `ok`, local provider, `--windows first-window-per-track`, `--repairs 1`,
   `--critique 0`; variants `plan_only` and `tool_use`),
   **When** the run ends, **Then** the sha256 over the recorded requests and the final song hash equal the golden
   fixture.

### Edge Cases

- A window request whose real input estimate is larger than the fixed 4000-token guess: W uses the real estimate.
- `--windows keys:` naming a window of another form (not in the reference form): refused, exit 2.
- The song cap equal to the run's charged amount after a send: the next request is refused (strictly greater check on
  charged + in-flight + worst).
- A song-cap refusal is a cap stop, not a provider failure: `stop_reason` = `song_cap`, `failure_code` absent from the
  wire result, the window's error `real.song_cap`.
- Two concurrent mock runs on the same share: MG-1079's reservation still serializes them (unchanged; reuse its test).
- More than one limit would refuse the same request: the first in the FR-004 order names `stop_reason`; the run halts
  there, so no later limit is reached for it.
- The credit gate is checked only on the key-ring route (the legacy mock spend-file route has no ring).
- `--mock-script window_*` without `--mock yes`: exit 2 (test seams exist only in mock mode, as today).
- The GEN route (MG-1145..1147, `--tool-subset gen-t`) keeps its own checks; the song cap and credit gate also apply.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `fullsong --mock yes` MUST build its provider chains only over the scripted adapters; the scripts
  `window_ok`, `window_repair`, `window_tools`, `window_loop` and `window_uncertain` MUST answer each window request
  from the window named in its request (track and tick range), as listed in US1 (`window_uncertain`: valid answers,
  except that the run's second adapter request returns a timeout failure after its dispatch line); `ok` and `local_fail` keep their
  current behaviour; any other script name exits 2.
- **FR-002**: A Claude `fullsong` run MUST use the key ring or the legacy mock spend file only; `--key-file` is not a
  fullsong option (exit 2, `real.unknown_option`); a Claude mock run that is not a dry run MUST give
  `--key-ring-ledger` (exit 2 otherwise); a real Claude run without `--share` stays refused (exit 3).
- **FR-003**: The fullsong dry run MUST price each provider window from the input upper estimate of that window's real
  first request (system text, user turn, tool definitions offered in T) plus the 400-token margin, with
  (repairs + 1) x (critique + 1) x (1 in P, the tool loop's iteration bound in T) requests and the existing growth rule;
  cells for windows not sent to a provider are not listed; the record names variant, repairs, critique, max tokens,
  iteration bound, song cap and credit gate.
- **FR-004**: `--song-cap-usd X` (a USD decimal > 0 with at most 6 fraction digits) MUST be required on a Claude
  key-ring run that is not a dry run, MUST NOT exceed the share's room at start (`budget.song_cap_over_room`, exit 3),
  and MUST be checked before every send: charged + in-flight + worst case of this run > X refuses with
  `real.song_cap` and halts the run ("charged" is this process's charged amount; replayed answers charge nothing); with a
  local provider or the offline variant it exits 2; on the legacy mock spend-file route and on dry runs it is optional.
  The wire checks run in this fixed order, and the first that refuses names the stop: halted, provider pin, price,
  deadline, share cap, **song cap**, profile cap, ring combined cap, **credit gate**, run allowance; a refusal before the
  allowance step reserves nothing for the run. A song-cap or credit-gate refusal appends one `refused` line to the wire
  log (target, worst, committed, in-flight, cap or gate, the code, UTC), as the share-cap refusal does.
- **FR-005**: On the key-ring route a fullsong run MUST refuse a send whose worst case would bring the ring's spent plus
  reserved amount above the credit gate (a fixed 800.000000 USD, no option, `budget.credit_gate`), and its dry run MUST report the gate as a cap
  row with a refused verdict when the run's W does not fit.
- **FR-006**: Every fullsong option value MUST be strict: repairs 0..4, critique 0..3, workers 1..16, max tokens
  1..128000, timeout 1..3600 s; `--check-draft`, `--rich-tools`, `--no-think`, `--mock`, `--dry-run` yes|no;
  `--windows` one of `all`, `first-window-per-track`, `keys:` with one or more keys of the reference form; `--variant`
  one of `plan_only`, `tool_use`, `offline` with a message; `--rich-tools yes` with `plan_only` refused; every refusal
  exits 2 before the workspace, the checkpoint, the chain or any ledger is touched.
- **FR-007**: Both variants MUST use the same send path, checkpoint and replay: a saved answer is served only to a
  request with the same request hash; a request dispatched without a saved answer is never resent (`real.uncertain`).
- **FR-008**: With none of the new options and none of the new mock scripts, the requests sent and the final song MUST
  be byte-identical to the build before this feature (defaults-identity proof, golden fixture).
- **FR-009**: `result.json` of a fullsong run MUST add `mock` (bool), `song_cap_usd` (or null), `charged_usd`,
  `credit_gate_usd` (ring runs) and `stop_reason` (`none`, `song_cap`, `credit_gate`, or the wire guard's halt reason);
  every existing field keeps its name and meaning.
- **FR-010**: Tests MUST use mock adapters, planted ledgers and temporary folders only; no test reads a key file, sends a
  paid request or touches the frozen bin-root, the freeze worktree, the reserve build or the MidiGenesis-out folders.

### Key Entities

- **Window cell (dry run)**: window key, first input tokens, requests, worst USD.
- **Song cap**: a per-run USD limit on charged + in-flight + worst case.
- **Credit gate**: the 800 USD ceiling on the ring's spent + reserved amount for fullsong lanes.
- **Mock window script**: a named scripted adapter behaviour per window request.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Every mock fullsong test counts 0 transport attempts, 0 host lookups and 0 network objects (US1, US3-US5).
- **SC-002**: Dry-run W per cell equals hand arithmetic to the micro-USD on the 2-window golden (US2).
- **SC-003**: A song cap below the second request's worst case yields exactly 1 send; an over-gate ring yields 0 sends (US3).
- **SC-004**: 100% of the bad-value table rows exit 2 with nothing written to ledgers (US4); 100% of the recorded
  command-line values are accepted.
- **SC-005**: The uncertain request is resent 0 times on rerun in both variants; the defaults-identity hashes match the
  golden fixture exactly (US5).

## Assumptions

- The credit gate is 800 USD of ring spent + reserved (owner's lane rule; deviations item 43/48 "the 800 USD on keys 2-5
  under the credit gate"); it is a fullsong-route check, so bench, aisong and production keep their current behaviour.
- The tool-turn bound option and the brief input are MG-1133's; this feature prices T with the tool loop's current bound
  (8, or the GEN route's `--tool-turns`).
- Per-window outcome records, kept `.mid` files and the checkpoint settings line are MG-1134's (FS-C).
- `real_validation` stays a test tool in `tests/tools/` (MG-1081's move is not on this branch).
