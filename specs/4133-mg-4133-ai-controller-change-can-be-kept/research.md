# Research: MG-4133

## R1. The unchanged rule

- **Decision**: `CandidateStore::store` refuses `candidate.unchanged` only when `songChanges(base, result)` is empty,
  with "this candidate changes nothing in the song"; otherwise it keeps the candidate, and sets `resultContent` when a
  kind other than notes differs (MG-4132 research R2).
- **Rationale**: the reply check already accepts controller and bend edits (src/ai/verbs.cpp chartEventsText includes
  controller lines); only the store refused them.
- **Alternatives**: comparing notes and controllers only (lead hint G2): narrower than the whole-song rule that
  MG-4132 needs anyway; one rule is simpler to read.

## R2. The panel on a store refusal (AC-3)

- **Decision**: the panel no longer clears the reply when keep fails: it shows the preview with "Not kept (<code>):
  <reason>", Apply off (AiVerbPreview::show gains `keptOk`), Cancel on; the status says nothing was written and nothing
  is resent. The call record and its outcome "refused" are written as today; no request is built or sent.
- **Rationale**: the paid answer stays readable; Apply cannot run without a kept candidate.
- **MG-3939 / MG-4048**: the paid reply is already recorded by the verb call record (callRecordId) on the transport; the
  panel keeps it on screen. Keeping replies that cannot be read at all stays with MG-3939.

## R3. The kept line

- **Decision**: "Kept as candidate <id12> (changes: <kinds>)" with `songChangeText(songChanges(base, result))`.

## R4. Planted faults (filled in at implement)

- P3: the store's unchanged rule compares note hashes only (today's) -> the controller-only and bend-only cases fail.
- P5: the panel clears the reply on a refusal (today's) -> the AC-3 case fails.
- Result P3 (log MidiGenesis-tmp/slot6-plantB.log): caught by core.candidate_flow:320 (controller keep refused
  candidate.unchanged), core.chart_patch:370 (controls-only patch refused), cli.studio.chart_patch:1015 (exit not 0),
  test_ai_verbs_gui controllerOnlyEditIsKept and notKeptReplyStaysReadable (first keep refused).
- Result P5 (log MidiGenesis-tmp/slot6-plantA.log): caught by test_ai_verbs_gui notKeptReplyStaysReadable (no "Not kept
  (candidate.duplicate)" in the preview). Both reverted; clean rebuild 20:24.

## R5. Results (implement, 2026-12-22)

- Final run `ctest -R "candidate|chart_patch|ai_verb|verbs"` on the clean build: 47 of 47 pass (log
  MidiGenesis-tmp/slot6-4132-4133-final.log).
- Found while testing: a controller or bend in a KIT pattern reaches every drum lane (chart_expand.cpp coverLanes), so
  the panel cases select all six drum lanes; the reply check allows controller changes only when the sentence names them.
  A chart edit also rewrites the chart's stored text and hashes; MG-4132's rule names those "other" only when nothing
  else differs, so the kept line reads "(changes: controllers)".
- In-process proposals: makeScopedProposal admits note changes only, so the core and flow cases build the proposal as the
  verb path does (VerbCheck::proposal).

## R6. Convergence (2026-12-22)

- T017 (FR-002): the whole-result hash is now decided apart from the kinds' wording. A result whose notes change and
  whose chart text (the "mgchart." keys) also changes carries it, so two chart edits with equal notes and different
  chart text are two candidates; the kept line still reads "notes". Notes-only results without chart text, and every
  record saved before, keep today's text and id (recordsKeptBefore).
- T018: the panel test checks that a kept note edit says "(changes: notes".
- T019: the "Changes: <kinds>" line in the Kept candidates Apply preview (candidate_flow_panel.cpp:154) stays. AC-1 asks
  that a controller-only candidate is "shown as such"; that preview lists added and removed notes per track and would
  otherwise show nothing for it. The words are MG-4132's fixed list; no new code or wording.

