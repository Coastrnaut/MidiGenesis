# B81: research acceptance requirements for MG-1141 and MG-1142

Research lane, engineering-requirements only (no product code). Code facts read at the frozen 3190b5597 with
`git show 3190b5597:<path>`. Source rulings: rulings-2026-12-10 §70 (silent fallback, T24) and §62 (RR resume,
appended wire log); b70 part 4 §5 (400 USD qualification endpoint); rp031-report ruling fcb838c67 (truncation column).
Process fields only. No result value was read for this note.

## 1. Code facts at 3190b5597

### 1.1 Three truncation paths, three different reason strings

| Path | Where | What the role sees | Wire log `result` event |
|---|---|---|---|
| A. Single request, empty answer at the limit | `src/ai/resilience.cpp:150-160` `normalizeResponse` turns `ok && MaxTokens && no text && no tool calls` into `ok=false`, `response.truncated`, `LimitExceeded` | `role.cpp:417` `providerFailureReason(...)` | `ok:false`, `stop_reason:"max_tokens"` (or `"length"`), `failure_code:"response.truncated"`, `failure_kind:"limit_exceeded"` |
| B. Single request, partial answer at the limit | `src/orchestration/role.cpp:422` | `"answer truncated at the token budget"` | `ok:true`, `stop_reason:"max_tokens"` (or `"length"`) |
| C. Tool loop, any turn at the limit | `src/ai/toolloop.cpp:125-127` returns `tool.truncated` (MaxTokens and ContextWindowExceeded share it); an empty answer arrives as `response.truncated` through `toolloop.cpp:96-98` | `role.cpp:388-390` `"tool loop failed: tool.truncated after N call(s)"` | `ok:true` + `stop_reason:"max_tokens"`, or the path-A shape |

Stop-reason mapping (`src/ai/provider.cpp:42-61`): Anthropic raw `max_tokens` and OpenAI-compatible (LM Studio)
`finish_reason` `length` both map to `StopReason::MaxTokens`. `model_context_window_exceeded` maps to
`ContextWindowExceeded` and becomes `context.exhausted` in `normalizeResponse`.

### 1.2 The silent fallback

- On any `askProvider` failure the role sets `prov.source = Offline` and `prov.fallbackReason = <reason>`
  (`specialist_util.cpp:160-164` for commentary; the same pattern in `melody_specialist.cpp:224-225`,
  `theorist.cpp:460-461`, `lead_composer.cpp:545-551`, `independent_critic.cpp:213-214`, `genre_specialist.cpp:418-419`).
- `Provenance::label()` (`role.cpp:265-276`) appends `"; fallback: <reason>"` and `provenanceToJson` (`role.cpp:279-298`)
  carries `source` and `fallback_reason`. The coordinator writes the label only into a `provider` log line, and only
  for the first provenance with `calls > 0` (`coordinator.cpp:518-535`).
- `ProposalAuthor::fromProvenance` (`coordinator.cpp:312-321`) makes the offline engine the author when there was a
  fallback. That is the only place where the fallback changes a durable record.
- `real_validation aisong` result.json (`tests/tools/real_validation.cpp:3104-3150`) keeps from the coordinator log only
  the call count per role (`generation.per_role_calls`, parsed from the `provider` message) and the tool decisions.
  It keeps no role provenance, no `source` and no `fallback_reason`. It does keep `generation.tool_loop_failures`
  (`"<role>: <failure code>"`, `:3066-3069`, `:3137-3139`). The run still ends rc 0 when the session status is not
  Failed and the wire is not halted (`:3208`).
- The wire wrapper treats `response.truncated` as a model outcome, not a halt (`real_validation.cpp:530-536`). Its
  `result` event (`:493-527`) has `stop_reason` (raw), `ok`, `failure_code`, `failure_kind` and `window` (the `task`
  of the first turn when it is a string). It has **no role field**. The request's `role` label (`role.cpp:336`) never
  reaches the wire log.
- The checkpoint wrapper saves a `response.truncated` answer as a normal `answer` (`real_validation.cpp:781-787`) and
  replays it on resume with no new wire `result` event (`:740-757`). The role therefore falls back again on resume
  and nothing is resent. That part is correct.
- `wireLogTotals` (`:565-622`) reads every line of the appended wire log (all processes of a resumed run). It counts
  `results` and `results_ok` but no truncations. `result.json` `wire.results[]` (`wireSummary`, `:545-563`) holds only
  the last process's results.

### 1.3 T24 (`governance.daw_reaper_reports`)

- `tools/repo_check/checks/daw_reports.cpp:529-535`: when the run root `.autonomy/evidence/MG-104` does not exist,
  the check prints `local evidence not available ...` and then `daw_reaper_reports: OK` and exits 0. Its registration
  (`tests/repo_check/batches/r6-280.cmake`, `mg_add_repo_check(NAME governance.daw_reaper_reports ...
  PASS_REGULAR_EXPRESSION "daw_reaper_reports: OK")`) therefore passes with no evidence.
- `governance.daw_ableton_reports` has the same shape (`daw_reports.cpp:772-777`), and a Live run with no reports
  also prints OK (`:690`, self-test `:990-994`). Section 3.6 covers it.
- `cmake/RepoCheckDriver.cmake` turns every non-zero exit into `message(FATAL_ERROR ...)` (exit 1). A skip return
  code cannot reach CTest through `mg_add_repo_check` as it stands. `mg_add_repo_check` has no `SKIP_RETURN_CODE`
  argument either. The working precedent is `export.musicxml_xsd` (`tests/cli/CMakeLists.txt:34`,
  `SKIP_RETURN_CODE 77`, guarded by `tests/cmake/musicxml_xsd_skip_reason_check.cmake`).

## 2. MG-1141: Truncated role answers, no silent offline fallback

### 2.1 Definitions (normative)

- **Truncated response:** a provider response whose normalized stop reason is `StopReason::MaxTokens`, that is raw
  `max_tokens` (Claude) or `length` (OpenAI-compatible/local). Paths A, B and C of 1.1 all count. An empty answer
  turned into `response.truncated` counts.
- **Not truncation, still a fallback reason:** `model_context_window_exceeded` / `context.exhausted` (code
  `context_exhausted`). `tool.truncated` caused by ContextWindowExceeded must be reported as `context_exhausted`, not
  `truncated`. The implementation keeps the raw stop reason to tell them apart.
- **Role outcome:** the final provenance of one role step in one session (one entry per role per stage that ran).
- **Fallback:** a role outcome whose contribution did not come from an accepted provider answer: `source` is
  `offline`, or a role due to call was skipped (budget, steps, cancel), or the answer was refused or invalid.
- **Model-written role:** `source == "model"` with an empty `fallback_reason`. Mock never counts (constitution: mocks
  are never real models).

### 2.2 Product behaviour

1. A truncated answer is never retried automatically, at a higher limit or otherwise (no automatic resend). The
   fallback stays allowed but is announced.
2. Each fallback raises one announcement in all three places:
   - (a) a coordinator log event of a new kind `fallback` (role, stage, `reason_code`, reason text, raw stop reason),
     separate from the `provider` line;
   - (b) a warning in the command's JSON output, worded like the planner's existing pattern (`studio_song.cpp:505`):
     `offline fallback (announced): role <role>: <reason>`;
   - (c) in the GUI AI song flow and the session panel, a visible per-role notice ("<role>: offline part, the model's
     answer was cut off at the output limit"), with a non-colour cue and a keyboard-reachable text equivalent.
3. `coordinator.cpp:528-535` must stop hiding the second and later provenance of a step. Every provenance of a step
   with a fallback produces its own `fallback` event.
4. `fallback_effect` names what the fallback did to the song:
   - `offline_material`: offline notes or plan entered the score;
   - `commentary_omitted`: `specialist_util.cpp` commentary was dropped and no notes changed;
   - `suggestion_ignored`: the lead composer kept its offline plan;
   - `none`.
   Research needs this because a dropped commentary does not make a part offline, and the qualification (2.5) treats
   the two differently.
5. Exit codes are unchanged (rc 0 stays rc 0). The qualification reads the fields; it does not use the exit code.

### 2.3 Proposed result.json fields (`real_validation aisong`, and every subcommand that runs a Coordinator)

All fields are additive. No existing field changes name, type or meaning, so earlier records stay valid.

Under `generation`:

| Field | Type | Meaning |
|---|---|---|
| `role_outcomes` | array of object | one per role outcome (2.1), in run order |
| `role_outcomes[].role` | string | role id |
| `role_outcomes[].stage` | string | `sessionStageName` |
| `role_outcomes[].source` | string enum `model` \| `mock` \| `offline` | `provenanceSourceName` |
| `role_outcomes[].calls` | integer >= 0 | provider calls of this outcome (sent plus replayed) |
| `role_outcomes[].tool_loop` | boolean | |
| `role_outcomes[].truncated` | boolean | true if any response of this outcome was truncated (2.1) |
| `role_outcomes[].truncated_responses` | integer >= 0 | number of truncated responses in this outcome |
| `role_outcomes[].stop_reason_raw` | string | raw stop reason of the last response (`""` if none) |
| `role_outcomes[].fallback` | boolean | 2.1 |
| `role_outcomes[].fallback_reason_code` | string enum | `""`, `truncated`, `context_exhausted`, `refusal`, `invalid_answer`, `provider_failure`, `budget`, `cancelled`, `policy` |
| `role_outcomes[].fallback_reason` | string | the existing `fallback_reason` text, redacted |
| `role_outcomes[].fallback_effect` | string enum | 2.2 item 4 |
| `role_outcomes[].replayed` | boolean | the deciding response was served from the checkpoint or the durable loop |
| `truncated_by_role` | object role -> integer | sum of `truncated_responses` per role |
| `fallback_by_role` | object role -> integer | count of outcomes with `fallback` true per role |
| `roles_truncated` | integer | outcomes with `truncated` true |
| `roles_fallback` | integer | outcomes with `fallback` true |
| `roles_fallback_material` | integer | outcomes with `fallback_effect == "offline_material"` |
| `all_roles_answered` | boolean | `roles_fallback == 0` (mock allowed; used by tests) |
| `all_roles_model_written` | boolean | `all_roles_answered` and every outcome `source == "model"` |
| `fallback_announced` | boolean | true iff `roles_fallback > 0` and every fallback has its warning (2.2 item 2b) |

Top level: `warnings` (array of string) holds the announcements of 2.2 item 2b.

Under `wire_log_totals` (computed over the whole appended wire log, like the existing totals):

| Field | Type | Meaning |
|---|---|---|
| `results_truncated` | integer | distinct `id` of `result` events with `stop_reason` in {`max_tokens`, `length`} or `failure_code == "response.truncated"` |
| `results_context_exhausted` | integer | `stop_reason == "model_context_window_exceeded"` or `failure_code == "context.exhausted"` |
| `results_truncated_by_role` | object role -> integer | needs the wire `role` field below |

Wire log: `dispatch` and `result` events gain `"role": <req.role>`. This is a local label. It is never sent and never
hashed, so request hashes and replay are unchanged (`role.cpp:334-336`). The checkpoint `answer` event gains the
same `role`.

The `studio song` / `studio session` CLI JSON and the MCP session view expose the same `role_outcomes` and
`all_roles_model_written` names, so the product and the harness use one vocabulary.

### 2.4 Checkpoint replay and resume (§62)

1. Role-outcome fields describe the final process's session. They are recomputed on resume from the replayed answers
   and are never summed across processes. A truncated answer replayed from the checkpoint gives the same outcome,
   with `truncated` true and `replayed` true.
2. Wire-log counts (`wire_log_totals.results_truncated*`) cover every process because the wire log is appended. They
   are deduplicated by `id`. A replayed answer has no new `result` event, so one truncated send is counted once.
3. Durable tool-loop replay (`replayedTurns`, `role.cpp:371-382`; `durable_tool_loop.cpp:62` keeps MaxTokens) follows
   the same rule: the replayed truncated turn makes the outcome truncated again and does not add to the wire count.
4. An `uncertain_not_resent` request on a role is a fallback with code `provider_failure`, not a truncation.
5. Reader rule for RR-style resumes (§62): read only the final `<folder>`. `-segN-copy` folders hold copies of
   earlier wire-log lines and must never be added, or the truncations are counted twice.
6. Invariant, checked by a test: `sum(truncated_by_role)` over the final process is at least
   `wire_log_totals.results_truncated` minus the truncated results that belong to non-role requests (plan and repair),
   which are counted separately as `plan_truncated` under `plan`.

### 2.5 400 USD study: qualification component

Add **Q11 "All parts model-written"** to b70 part 4 §5. It is computed by the study oracle, not by the product.

- Inputs: the cell's final result.json and its final wire log (2.4 item 5).
- Q11 holds only if all of the following are true:
  1. `generation.all_roles_model_written == true`;
  2. `generation.roles_fallback == 0`;
  3. for every role in the wire log, the role's last `result` event is `ok:true` with `stop_reason` not in
     {`max_tokens`, `length`, `model_context_window_exceeded`, `refusal`};
  4. the product flag (1-2) and the wire check (3) agree.
- Any disagreement is Q11 = 0, listed in a disagreement table and never resolved by the product.
- Fail-closed: a missing field, unreadable wire log or missing `role` field is Q11 = 0, not missing data. The study
  binary is pinned after MG-1141, so a missing field means a defect.
- A role with `fallback_effect == "commentary_omitted"` still fails Q11 (the role's model answer was not accepted).
  The descriptive table reports it apart from `offline_material`.
- Q11 is computed after Q10 and does not replace it. Q10 traces notes; Q11 traces roles.
- Truncated responses that a later accepted answer of the same role recovered (`truncated_responses > 0`,
  `fallback == false`) do not fail Q11. They are reported as a descriptive process field per arm.

### 2.6 Tests on planted fixtures (dev fixtures and mocks only; no paid calls)

Use the fault-injection provider (`src/ai/fault_injection_provider.cpp`, raw `stop_reason` at `:169`) or a mock adapter
scripted per role.

| Id | Plant | Expect |
|---|---|---|
| T1 | path B: melody role gets `stop_reason:"max_tokens"` with partial JSON text; others `end_turn` | melody outcome `truncated` true, `fallback` true, code `truncated`, `stop_reason_raw` `max_tokens`; `roles_truncated == 1`; `all_roles_answered` false; one `fallback` log event; one warning `offline fallback (announced): role melody: ...`; rc 0 |
| T2 | path A: empty text + `max_tokens` | as T1; wire `failure_code` `response.truncated`; `wire_log_totals.results_truncated == 1` |
| T3 | path C: tool-loop role, second turn `max_tokens` | `tool_loop` true, code `truncated`; `tool_loop_failures` still lists `<role>: tool.truncated` |
| T4 | local adapter `finish_reason:"length"` | `truncated` true, `stop_reason_raw` `length` |
| T5 | ContextWindowExceeded (single request and tool loop) | `truncated` false, code `context_exhausted`, `results_truncated == 0`, `results_context_exhausted == 1` |
| T6 | commentary role (`specialist_util`) truncated | `fallback_effect` `commentary_omitted`; score hash equal to the control |
| T7 | control: every role `end_turn` | counts 0, `all_roles_answered` true; under the mock `all_roles_model_written` false (planted negative: mock never counts) |
| T8 | resume: kill after the truncated melody answer is checkpointed, resume | outcome `replayed` true; role fields equal to T1; `results_truncated == 1` (not 2); no new dispatch for that key |
| T9 | durable tool-loop replay of a truncated turn | as T8 for path C |
| T10 | role skipped by the call budget | code `budget`, `all_roles_answered` false |
| T11 | two provenances in one step, second one falls back | two outcomes, one `fallback` event (fixes the hidden second provenance) |
| T12 | no automatic resend | the provider receives exactly one request for the truncated role (request count asserted) |
| T13 | history | an earlier result.json golden still parses; every old field is byte-identical on the control run |
| T14 | wire `role` label | present on dispatch and result; `requestHash` unchanged from a run without it |
| T15 | GUI (offscreen, with a timeout) | the AI song flow shows the per-role notice for T1, and its accessible text names the role |
| T16 | Q11 oracle on planted cells | pass on T7 (real-model-labelled fixture); fail on T1, T2, T6, T10; fail on a planted flag/wire disagreement; fail when the `role` field is missing |

Feature test names should start `core.role_fallback_*`, `cli.real_validation_role_outcomes_*` and
`gui.ai_song_fallback_notice`.

### 2.7 Lines already run: what can be counted after the fact (process fields only)

The 3190b5597 records have no role provenance. Two process sources remain:

1. **Truncated sends per cell (all lines with a wire log):** read the final folder's `wire.jsonl` (`wire-claude.jsonl`
   / `wire-qwen.jsonl` for `production`). Count distinct `id` of `event == "result"` lines where
   `stop_reason in {"max_tokens","length"}` or `failure_code == "response.truncated"`. Do not use `result.json`
   `wire.results[]` for a resumed run: it holds the last process only (`wireSummary`). The RP-031 column (ruling
   fcb838c67) read result.json. That is exact for single-process cells only, so RR and any other resumed cell must be
   re-read from `wire.jsonl` (2.4 item 5).
2. **Role attribution, tool-loop roles only (`aisong` lines):** `result.json` `generation.tool_loop_failures` entries
   ending in `: response.truncated` or `: tool.truncated` name the role. `tool.truncated` here includes
   context-window cases and cannot be split after the fact.

What cannot be recovered: the role of a single-request truncation (no `role` in the wire log); whether a truncation
was followed by a recovered answer or a fallback, for single-request roles; and `fallback_effect` (offline material
versus omitted commentary). The after-the-fact figure is therefore "truncated sends per cell", an upper bound on roles
that fell back, plus a lower bound on roles affected from item 2. §70.3 should say "includes offline fallback parts
where roles were truncated" with that wording, not as an exact count of offline parts.

Per line (subcommands as documented in research notes; the lead confirms each before T6):

| Line | Writer | Field to read |
|---|---|---|
| RP-031 stage 2 (arms C, C2) | `aisong` | `wire.jsonl` item 1; `generation.tool_loop_failures` item 2 |
| R-1..R-6 | `aisong` where they run aisong cells (R-3, R-4, R-6 listed with truncations in b37 item 10) | as above |
| RR-3, RR-5 | `aisong`, resumed in the same folder (§62) | final folder `wire.jsonl` only; never `-segN-copy` |
| RR-1, RR-2, RR-4 | `fullsong` / `bench` | `wire.jsonl` item 1 only (no role provenance path; whether a fallback exists there is a lead fact to confirm) |
| O | `aisong` (b4 O-b) | as RP-031 |
| MIDI lane, T1/T1b/T2 | per row's subcommand | item 1; item 2 if `aisong` |
| MG-642 `production` | `production` | `wire-claude.jsonl`, `wire-qwen.jsonl` item 1 |

A second possible source, not verified here: proposals authored by the offline engine in the work folder's
workspace store (`ProposalAuthor::fromProvenance`). The lead can confirm whether those records survive in the work
folders. They would give per-role fallback for proposing roles only.

## 3. MG-1142: `governance.daw_reaper_reports` reports not_run when evidence is missing

### 3.1 Required behaviour

1. If the run root does not exist, `daw-reaper-reports` prints
   `daw_reaper_reports: NOT RUN (local evidence not available: <arg>; not in git)` and exits **77**. It never prints
   `daw_reaper_reports: OK` in that case.
2. An existing root with no `reaper-*` run directories still fails (exit 1, unchanged, self-test `no-runs`).
3. A run present with disagreements, a missing report or a newest run below SMF export version 2 still fails
   (unchanged).
4. OK (exit 0) is printed only after at least one run was compared and found free of unexplained disagreements.
5. `cmake/RepoCheckDriver.cmake` passes exit 77 through (`cmake_language(EXIT 77)`) instead of `FATAL_ERROR`.
   `mg_add_repo_check` gains a `SKIP_RETURN_CODE <n>` argument that sets the CTest property. The registration in
   `r6-280.cmake` adds `SKIP_RETURN_CODE 77` and keeps the pass expression.
6. CTest shows the test as **Not Run** (skipped), never Passed. The gate summary and `mg_ledger` evidence lists count
   it as not_run with the skip reason, so it cannot be cited as evidence.
7. The `MG_REPO_CHECK_REGISTRATIONS` line and `governance.r6_repo_check_batch_parity` stay consistent (the registration
   name and subcommand do not change).

### 3.2 Tests

| Id | Plant | Expect |
|---|---|---|
| D1 | self-test: missing root | exit 77, `NOT RUN` line, no `OK` line |
| D2 | registration check (like `musicxml_xsd_skip_reason_check.cmake`) | `governance.daw_reaper_reports` has `SKIP_RETURN_CODE 77` and a pass expression; a planted registration without it is rejected |
| D3 | driver passthrough | a planted check exiting 77 makes the CTest result Not Run; exit 1 still fails; exit 0 passes |
| D4 | the existing self-tests (`daw_reaper_ok`, `_bad`, `_sha`, `_v1`, `_none`, usage) | unchanged results |
| D5 | on a checkout without `.autonomy/evidence/MG-104` | `ctest -R governance.daw_reaper_reports` reports Not Run, not Passed |

### 3.3 Related finding (for the lead to place; not part of MG-1142 unless engineering widens it)

`governance.daw_ableton_reports` has the same missing-root OK (`daw_reports.cpp:772-777`). It also prints OK when every
Live run is "pending" with no reports (`:690`; self-test `pending` expects exit 0 + OK). By the same rule it should
report Not Run (77) when no Live run has reports. Suggested: fold it into MG-1142 (same file, same driver change) or
give it a new id.

## 4. Placement notes

- MG-1141 must land and be gated before the 400 USD study binary is pinned (§70.4). Q11 and its oracle tests (T16) go
  into the study amendment (b70 part 4 §10) as a new qualification item.
- Neither id changes any frozen RC1 record. The after-the-fact counts of 2.7 are process fields beside each line's
  result (§70.3). No result is reclassified.
