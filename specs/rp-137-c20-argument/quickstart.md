# Quickstart: validate RP-137 (C20 node)

From `C:/GIT/MidiGenesis/docs/lab/paper`:

1. `test -f argument-nodes/C20.md` and the file has the heading, six bold-labelled fields and a Check line.
2. Count the words of the six fields (scratch counter, heading and Check excluded): at most 275.
3. `git diff --stat -- argument-map.md` is empty.
4. Every sentence of the node has a row in `../../specs/rp-137-c20-argument/trace.md`; rows marked provisional are
   never the only support of a sentence.
5. The Experiments field contains X1's 72/72 and 60/60 and the phrase for its one-machine scope.
6. If `lit/redteam-C20.json` exists, every finding id appears in the trace's answer table; otherwise the Check line
   contains "awaiting RP-157".
7. Each edge names relation, justification and "confirmed" or "flagged for the lead".

## Results (2026-12-03, RP-137 implement)

1. docs/lab/paper/argument-nodes/C20.md exists. It has the heading, six non-empty fields and a Check line.
2. The six fields total 271 words (at most 275).
3. trace.md lists 24 statements, each traced to the matrix, counterarguments.md, experiments.md, deviations.md,
   lit/C20.json or an existing node. There are 0 untraced statements.
4. Merged links appear only marked provisional, and never as the sole support: the warrant cites counted links only.
5. The Experiments field gives X1's 72/72 and 60/60 with its scope: fixed build, input and seed, one machine, no
   perturbation.
6. lit/redteam-C20.json is absent. The Check line reads "awaiting RP-157" and the answer table is pending.
7. There are 7 edge statements. Each names its relation and is marked "confirmed" or "flagged for the lead" (C14).
   Because of the word limit, the one-line justifications are in trace.md rows 18-24.

argument-map.md, the ledger and git were not touched.

Status: implemented, blocked on RP-157. T013 (answering the red-team findings) stays open until
lit/redteam-C20.json exists.

### Results - red team RP-157 (T013, T019, T020, T022, T023; 2026-12-03)

- lit/C20.json claim level: revised_claim from the RP-157 wording with cross-run measured (X1, one machine, one build)
  and cross-machine/cross-compiler hashes proposed; counterargument rewritten around the red team's strongest
  counterargument, conceded in scope; claim-level redteam_response CL-01..CL-07; wording_log entry.
- Node rewritten: 275 words (limit 275); counterargument field states the red-team counterargument and the response;
  RP-157 merges marked pending re-review; Check line updated.
- trace.md: 24-row statement trace (0 untraced); 63 RP-157 findings answered (56 reason-level, 7 claim-level).
- T020: edge justifications kept in trace.md rows 18-24 (word limit); needs the lead's acceptance.
- T021 open: blocked on the lead's re-review of the RP-114..RP-117 and RP-157 merges.
- Status: implemented, awaiting re-review.

### Results - round-3 re-review fixes (Phase 9, 2026-12-03)

- Node: warrant, qualifiers, response and edges replaced with the review-round3-C20 word-neutral text; Check line
  updated; 267 words by trace.md's count (limit 275). T021 done (stale pending marker removed).
- lit/C20.json: counterargument scoped to one machine and one build (X1; fixtures, not recorded LLM plans); gaps
  rewritten (round-3 counts R1 4/3, R2 4/4, R3 4/4, R4 6/2; MARBLE partial, indirect); claim-level
  round3_review_response (5 items); reasons and revised_claim unchanged by this feature.
- Flagged for the lead: argument-map.md lines 32-33 (not edited).
- Phase 10 (T031-T033, review-round4-C20): counterargument tightened; node Check line and 'Chen et al. 2022'; trace flag lines 27, 32-33, 69.

## Results (2026-12-03, RP-137 round 5, review-round5-C20)

- gaps: W4 (counts after review-round5-C20), W5 (store.h:265-289; transcripts.h:40; transcripts.cpp:63-64, verified at
  origin/main a3408665), W6 (deviations.md item 18); wording_log entry with previous text. Node Check line updated (W7).
- Claim-level round5_review_response (5 items, answer_type c). Node 269 words (trace.md rule). quality_gate scan: 0
  wording hits. argument-map.md flag carried to the lead.
