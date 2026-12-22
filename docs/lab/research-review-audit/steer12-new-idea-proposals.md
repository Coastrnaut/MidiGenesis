# Steer 12.3: proposals for research's new ideas N1-N5

2026-12-09, research (doc-only). Source: `steer12-research-input.md` section 5. This is advice to the PM. It
authorizes nothing, allocates no IDs and spends nothing.

Code references were found by `git grep` at origin/main 74acb434b. Round 8 items are in
`docs/lab/engineering/rounds/round8/round8-plan.md` at round8/integ 463505914 (the MG-1000..MG-1110 list lives there,
not in round8-master-plan.md). Backlog: `docs/lab/engineering/backlog.md` at 2df1d91f6. Metric names refer to the
REV-12 register, `rev12-metric-validity.md` section 8.

Status: N1 and N2 are complete drafts. N3, N4 and N5 were **PARTIAL** (written under an owner deadline, some
inputs marked "not checked"); rev b (2026-12-10, end of file) checks those inputs against the frozen code and
folds in steer.md 12.4/12.6 and the T1/T2 protocol. Read each N3-N5 section together with rev b.

Common rules for all five: no holdout input (E43 and E63 stay sealed); metrics are guards, never quality judgements;
every song is kept as .mid with a sha256 index; each runs as a Spec Kit RP feature. The MIDI-lane songs are under
C:/GIT/MidiGenesis-out (named by path only; not opened for this note).

---

## N1. MIDI-lane defect loop

**Question.** Which defects do the RC1 MIDI-lane songs carry, and at which stage were they made: plan, compile,
arrange or export?

**Method.** Inputs: every .mid and plan .mgl in the lane's index.csv (`midi-for-ableton-plan.md`, "Command").
First check each sha256 against index.csv. Then, per song, offline, using copied binaries only:
- Plan stage: `studio plan lint` (`src/cli/studio_plan.cpp:462`) and `studio mgl validate` (`src/cli/studio_mgl.cpp:399`)
  on the .mgl.
- Compile stage: `studio mgl roundtrip` (P1..P5, `studio_mgl.cpp:389`). Then recompile the plan at the recorded seed
  and compare with the kept .mid: `studio smf diff --what notes` (`src/cli/studio_music_inputs.cpp:548`).
- Arrange stage: `studio analyze --all` (`src/cli/studio_album_export.cpp:894`) and `studio critique run`
  (`src/cli/studio_critique.cpp:285`), read as guards. MCP equivalents: `evaluate.metrics`
  (`src/mcp/evaluation_tools.cpp:661`) and `evaluate.diagnose` (`:707`).
- Export stage: the `export_report` lines (`midi_rewritten`, `midi_key_approximated`, `export_drop`) from
  `studio export --format mid` (`studio_album_export.cpp:892`). Parse with the independent reader `mg_oracle_smf`
  (`tests/oracles/CMakeLists.txt:22`) and compare with `studio smf dump` (`studio_music_inputs.cpp:535`).

Each defect gets one stage label, using a rule fixed before any song is read: the earliest stage whose output
already shows the defect.

**Unit of analysis.** One song. Defects are counted per song and per stage.

**Outcomes.** Primary: the share of songs with at least one defect at each stage (count/denominator). Secondary:
defects per class. Guard metrics used: M11 round-trip preserved fraction, `arrangement.register_collisions`,
`seam.cadence_at_boundary`, M3 realised key against the brief key, `song.melody_chord_tone_time`. Each is reported
with its REV-12 blind spot. For example, chord-map metrics are unknown after SMF re-import (export class `XC`).

**Denominators and failure classes.** N = songs in index.csv. Count, with every song in exactly one row:
hash mismatch (excluded, listed), unreadable .mid, no .mgl kept, analysed. Defect classes: plan-invalid,
compile-mismatch, arrange-guard, export-loss or rewrite, and unclassified. Failed or refused lane songs have no
.mid. They are counted from the lane's result note and go to N3.

**Cost.** $0.

**Compute and time.** All offline. Roughly 1-3 min per song (an estimate, not measured). A few hours for a few
hundred songs, plus about 1 day for the rule file and the write-up.

**Acceptance.** Every song is accounted for. The stage rule is committed before any song is read. Each defect
class with at least 1 member has a fixture (a minimal .mgl or .mid with its sha256) and an engineering ticket draft.
Classification is repeatable: a second run gives the same labels.

**Risks and what it cannot claim.** It is descriptive only: no quality claim and no rate for any other population.
Guard metrics have known blind spots (REV-12 8.2). The stage rule may mislabel defects that come from interactions
between stages. It is not a listening study.

**Placement.** Fixtures feed MG-1054/1055 (actual-event checks and inspector findings) and MG-1037/1038 (SMF
contract) on round8/integ. Defect classes that fall outside those go as FB items to the backlog. Run it as a new
research RP.

**Dependencies.** The MIDI lane has finished and its index has been pushed. A copied frozen-build binary (never the
gate worktree or a slot). The research verdict that the evidence lane has ended (no quiet-window conflict).

---

## N2. Scripted edit round trip (REAPER arm; no Ableton steps)

**Question.** When a fixed script of musician-like edits is applied to each MIDI-lane song, does anything change
outside the edited scope? Are locks kept? What is lost on the SMF path into a DAW?

**Method.** For each song, in a copy of the song workspace, apply four edits, each a single version:
1. Transpose one section: `studio edit apply` with op `transpose` (`src/cli/studio_edit.cpp:584`, op list `:150`),
   or MCP `edit.apply` (`src/mcp/edit_tools.cpp:240`).
2. Swap one chord: MCP `harmony.substitute` (`src/mcp/harmony_tools.cpp:405`), then `harmony.apply` on the proposed
   chord.
3. Regenerate one region that is locked: `studio lock add --kind region` (`studio_edit.cpp:617`), then MCP
   `generator.apply` on that region (`src/mcp/generator_tools.cpp:310`). The expected result is that the locked
   notes are kept.
4. Change the tempo: edit the TEMPO line of the .mgl, then `studio plan apply` (`studio_plan.cpp:486`). Fallback
   path: `smf dump` / `smf write --layout events` (`studio_music_inputs.cpp:564`).

Then re-export (`studio export --format mid`). Compare before and after with `studio branch diff`
(`src/cli/studio_branch.cpp:502`), MCP `edit.compare` (`edit_tools.cpp:270`) and `smf diff --what notes`. Parse with
`mg_oracle_smf`.
- REAPER arm: import the original and edited files with `cmake/owner/reaper_import.cmake` and
  `docs/lab/engineering/owner-tools/daw/reaper_import_check.lua` (now `tools/daw/reaper_import_check.lua`, RP-288). Check the reports with
  `mg_repo_check daw-reaper-reports` (`tools/repo_check/checks/daw_reports.cpp:1043`).
- Ableton arm: none. Instead, a static check against the documented import rules in
  `docs/lab/reference/guides/daw-compatibility.md`. No Live run, so no claim about Live.

**Unit of analysis.** One (song, edit) pair. There are 4 per song.

**Outcomes.** Primary: the share of pairs with zero unintended changes outside the scope, with the count of notes
changed outside the scope. This is the D_lock idea (REV-12 8.4 E2), counted with a plain note-tuple multiset
difference until MG-1102 exists. Secondary: lock integrity (locked notes kept, out of locked notes, as P = E1
fraction kept); SMF loss per pair (M11); REAPER note-count and range agreement per file.

**Denominators and failure classes.** N = 4 x analysed songs from N1. Each pair has one outcome: applied, refused
by lock (expected for edit 3 only if the refusal is the designed behaviour), refused for another reason, error,
export failed, or REAPER import failed or skipped. Every outcome is reported.

**Cost.** $0 (the guide says the owner approved a REAPER evaluation licence on 2026-12-01; research has not seen those words, so the PM confirms them with the owner).

**Compute and time.** Edits and diffs take seconds per pair. REAPER runs one batch per 300 s cap, about 40 files per
batch (the guide observed 41). In total about 1 day of scripting and less than 1 day of running.

**Acceptance.** The edit script and the scope definitions are committed before the run. Every pair is accounted
for. Planted controls exist: one edit that is meant to leak outside its scope must be flagged, and one no-op edit
must show zero change. REAPER reports pass `daw-reaper-reports` on the unedited control files.

**Risks and what it cannot claim.** Nothing is claimed about Ableton Live or about how musicians edit. The edits are
scripted stand-ins. REAPER's one-time "MIDI File Import" dialog setting must already be set (guide step 1). It is a
REAPER setting, not an Ableton step, but the owner should confirm it is acceptable. At main, regeneration has a
hidden replacement at edit.cpp:144, which MG-1059 fixes, so main and Round 8 results will differ. Report which
build was used.

**Placement.** MG-1090 (F22-3 scripted DAW edit and reimport compare) and MG-1091 (qualification evidence) on
round8/integ. Lock checks use MG-1059/1060. The P and D_lock oracle is MG-1102. The research protocol is a new RP.

**Dependencies.** N1's analysed song list. REAPER 7.86 portable on the reference host. MG-1059 for a fair locked-region
arm (otherwise run on main and label it as such).

---

## N3. Failure replay corpus (PARTIAL)

**Question.** Of the cells that failed, were refused or were truncated in RC1 stage 2 and R-1..R-6, how many would
the Round 8 code turn into an accepted plan or a correctly classified failure, using only the recorded responses?

**Method.** Inputs: the recorded per-cell results of stage 2 and R-1..R-6 (real_validation stores `stop_reason` and
`stop_reason_raw`, `tests/tools/real_validation.cpp:639-640`, and `transcript_turns`, `:1532`). Not checked: whether
every cell keeps the full response text. That has to be confirmed before this proposal is final.

How recorded responses are replayed with no provider call:
- (a) Where a session audit with transcript exists, use `--provider replay:<audit>`
  (`src/cli/studio_provider.cpp:68`). It is labelled replay, is_mock true, 0 USD. A request that differs from the
  recorded one exits 10 (`studio.provider.replay_diverged`), so a Round 8 request change shows up as "diverged" and
  is never re-sent.
- (b) Otherwise, feed the recorded response text straight to the offline steps: parse, `mgl validate`, `plan lint`,
  and `mgl repair` through the mock provider only (`studio_mgl.cpp:409`).
- (c) Use MG-1044 replay ("replay with no model call") once it lands.

No path contacts a provider.

**Unit.** One recorded failed, refused or truncated cell.

**Outcomes.** Primary: the share of cells that Round 8 converts (accepted or correctly classified), out of the
replayable cells. Secondary: cells per failure class; the share that cannot be measured offline because the fix
needs a new model turn (for example MG-1101's final turn). No REV-12 musical metric is used: these are process
counts (class P).

**Denominators.** All failed, refused and truncated cells, split into: replayable, diverged (request changed),
response not kept, and needs a new call. Every cell lands in exactly one row.

**Cost.** $0. **Time.** About 1 day once the records are on disk.

**Acceptance.** One fixture per failure class (sha256-indexed), registered as regression tests for MG-1078..1081 and
MG-1101. Zero provider calls, shown by the transport spy (MG-1078).

**Risks and what it cannot claim.** "Converts" here means offline handling of the old response only. It does not
mean a new call would succeed. It is not RC1 evidence.

**Placement.** MG-1078..1081 and MG-1101 fixtures, plus MG-1044 replay. Write it as a new RP.

**Dependencies.** Stage 2 and R-1..R-6 are recorded and closed. Response retention is confirmed (not checked).

---

## N4. Local Qwen arm on the same development briefs (PARTIAL)

**Question.** On the same development briefs, how do local Qwen's plan validity, repair and failure rates compare
with the Claude cells?

**Method.** Matching rules:
- The same development brief texts as the Claude cells being compared.
- **Not the 400 USD study's brief list.** Check overlap with MG-1110 (brief overlap-audit tool) and report counts only.
- The same seed schedule and engine seeds.
- The same settings: output limit, temperature (if the local route allows it), tool loop or plan-only, and the same
  one-repair limit.
- Record the exact model build: the LM Studio model id (owner's choice qwen/qwen3.8-27b), the quantisation, the file
  sha256 and the LM Studio version.

Runs go over loopback HTTP only (CLAUDE.md offline rule; not checked: which real_validation subcommand takes the
local provider).

**Unit.** One (brief, seed) cell per model.

**Outcomes.** Primary: the share of plans valid at first response (paired by cell). Secondary: accepted after at most
1 repair turn (see N5); failure, refusal and timeout shares; wall time per cell. Guards from REV-12: M4 adherence
fields and M3 realised key, reported as checks.

**Denominators.** All matched cells. Classes: valid, repaired, failed-validation, timeout, transport error, refused.

**Cost.** $0 in API spend. Local Qwen is outside the money cap (OD-R8-8), but compute and wall time are recorded.

**Time.** Not measured. It depends on the local model's speed. Estimate it from a 2-cell pilot.

**Acceptance.** Matching is verified cell by cell. The model build is recorded. The overlap audit shows zero overlap
with the 400 USD list.

**Risks.** One local build is not "Qwen" in general. Settings may not be matched exactly. It is exploratory and gives
no superiority claim.

**Placement.** The F46 kit (MG-1043 operation registry, MG-1044 lineage) and MG-1110. Write it as a new RP.

**Dependencies.** LM Studio running locally with the recorded model. The evidence lane has ended, because the run
uses the machine.

---

## N5. Acceptance under the product's one-repair limit (PARTIAL)

**Question.** In the RC1 bench records, what share of plans is accepted with at most one repair turn (the product's
limit), compared with the harness figure?

**Method.** Recount the recorded RC1 bench cells by repair turn (0, 1, 2 or more). Report "accepted with at most 1
repair turn" separately from the harness acceptance. Not checked: the field name for the repair-turn count in the
bench records. No new run.

**Unit.** One bench cell.

**Outcomes.** Primary: accepted with at most 1 repair turn / all cells. Secondary: the harness acceptance, and the
cells accepted only at 2 or more turns (the X8 caveat for the new data, `steer12-research-input.md` section 3 item 1).
Process count (class P; E50 one-turn repair success is the related RC1 primary).

**Denominators.** All cells, split into: accepted at 0, accepted at 1, accepted at 2 or more, not accepted, and
record missing.

**Cost.** $0. **Time.** Under half a day.

**Acceptance.** Every cell is counted. The script reads the committed records by sha256.

**Risks.** Descriptive only. It does not repair the lost X8 raw record.

**Placement.** It informs OPP-01 and the plan loop (MG-1101). Add it to the RC1 disclosure register (the proposed
RP-192) or a new RP.

**Dependencies.** The RC1 bench records exist and research's last-evidence verdict has been given.

---

## Rev b (2026-12-10, EST): N3-N5 inputs checked, and the 12.6 rulings

This revision checks the "not checked" inputs against the frozen code (3190b5597, read with `git show`; nothing run).
It also folds in:
- the owner's all-A answers (steer.md 12.4, round8/integ b5af6d19b);
- the PM's 12.6 (3294afcef);
- the frozen T1/T2 protocol (`midi-lane-studies-protocol.md`, 0568fe356).

All three stay RP drafts, to be written as Spec Kit RP features only after T6 and the evidence closeout (PM, 12.6).

### N3: response retention, now checked

- **Response text.** Every response a run receives is kept when the run uses `--checkpoint`.
  - The checkpoint's `responseToJson` stores `ok`, the full `text`, each tool call (`id`, `name`, `input`), `stop_reason`, `stop_reason_raw` and usage (tests/tools/real_validation.cpp:625-642).
  - `wire.jsonl` holds the per-request accounting only, not the text.
- **Accepted plans** are also written to `mgl/<arm>_<prompt>_<seed>.mgl` (:2390). A failed cell writes no .mgl file. Its responses survive only in the checkpoint.
- **What this means for the denominators:** a run line without `--checkpoint`, or a checkpoint not kept, puts its cells in "response not kept".
- **Before the RP is final, confirm per run line** that `--checkpoint` was given and the file is kept. Use the wrappers' argument logs, process fields only.
- **New sources since the draft:**
  - T1's loop_limit cells and T2's failed role loops (12.6 step 8);
  - aisong role loops: their tool-call inputs are in the same checkpoint records, so a role call cut at 400 tokens shows up as `stop_reason_raw` max_tokens with a partial `tool_calls[].input`.
- **Rule:** strata stay separate (RC1, MIDI frozen, MIDI optimised, T1, T2).

### N4: the local route, now checked

- **bench takes the local provider.**
  - `--provider local` sets a 900 s default timeout (real_validation.cpp:2319).
  - It prices as "local model, no price" in the dry run (:2308).
  - It uses the same `generateRealArm` code path as the Claude cells (src/evolution/comparative_benchmark.cpp:531-605).
- **So N4 can match T1 cell for cell:**
  - the same arms (`claude-direct-mgl,claude-tools` logic with the local model);
  - prompts P001-P030 (tuning set only), seeds 2 and 3;
  - `--repairs 1`, `--tool-iterations 6`, `--a4 no`.
  - Run that way, the comparison with T1 is paired by prompt × seed × arm.
- **Settings T1 has that a local route may not honour:** `--effort medium` and the model's own sampling defaults. They are recorded as declared, not assumed equal.
- **Still to record before the first local cell:**
  - the LM Studio model id (owner's choice qwen/qwen3.8-27b), quantisation, file sha256 and LM Studio version;
  - a 2-cell timing pilot.
- **Who runs it:** a later scoped brief, after T6. Research runs no binaries from the frozen bin-root and does not use the machine before closeout.
- **Briefs:** P001-P030 do not overlap the 400 USD study's development briefs, which are written separately. The MG-1110 overlap audit still reports counts.

### N5: field names, now checked, and the merge with T1

- **Bench cell fields** (comparative_benchmark.cpp:821-852): `status` ("ok" means a plan was accepted by the MGL compiler), `repairs`, `tool_calls`, `requests`, `error`, `stop_reasons`, `usd`, `mgl_sha256`.
- **`repairs` counts the extra attempts after the first** (comparative_benchmark.cpp:561-562). So:
  - "accepted with at most one repair turn" is `status == "ok" && repairs <= 1`;
  - "accepted at 2 or more" is `status == "ok" && repairs >= 2`.
- **Correction to the draft:** the cell's integer `accepted` field is the refinement stage's accepted-proposal count (comparative_benchmark.cpp:136), not plan acceptance. N5 must not read it as acceptance. The same rule applies to T1's analysis.
- **Tools-arm detail** (comparative_benchmark.cpp:576-583):
  - A loop that ends on its limit, a truncation or an unknown tool ends the cell with no repair turn. `error` holds the code, and `repairs` stays at what it was.
  - So in the tools arm, a loop_limit cell is "not accepted" with whatever repairs had been used.
  - Only a loop that returns text the compiler rejects gets a repair turn.
- **Merge with T1** (12.6 row 14):
  - T1 runs `--repairs 1`, so every T1 cell is already within the product limit. T1's own analysis reports acceptance at 0 and at 1 repair per arm.
  - N5 then needs only the RC1 bench records, kept separate. Those ran with their own registered repair settings, so "accepted at 2 or more" exists only there.
