# Outside converge: MG-4156

- date 2026-12-24
- commit 8d6b3e0d23
- batch groups-1378-g7 (outside converge, decision 446 A3, 5b). Re-read on 8d6b3e0d23: chain re-checked (studio_proposals.cpp:150, :169, :204, :269; stale_edit.cpp:93, :131-155, :275, :291, :300-308); ws.mg4156_stale_tempo, backlog.cap_0534.ac02_stale_candidate_check and backlog.cap_0534.ac02_stale_proposal_merged_when_asked tier_gate, Passed in join-r1-product.log. T021 (Phase 9, unticked) is in the code: tempoText writes up to 8 later changes with place (:131-142), firstTempoDifference (:144-155), the two ways (:305-308), a proposal that only declares its tempo is no clash (:304), checked by mg4156_stale_tempo_check.cpp checkLaterTempos (:200, :241). No box ticked.
- outcome converged

Entry points. (A) `studio proposals accept <id> --base <rev> --merge-stale`: studio_proposals.cpp:150 `cmdProposalsAccept`
-> :198-209 (head moved) -> stale_edit.cpp:275 `checkStaleCandidate` -> :291 `contextFindings(base, withTempoOf(head, base))`
(tempo never counts, `withTempoOf` :93) -> :304-309 tempo clash `ws.merge.conflicts` with `tempoText` :131-142 and
`firstTempoDifference` :144-155 -> refusal recorded :206-207 (nothing stored). Without `--merge-stale`: :217
`runMergeAction` -> :259-270 `stale_check` "skipped" with note. (C) `studio proposals check`: studio_proposals.cpp:118-127
-> stale_parts.cpp:63 `checkProposal` -> :93-94 (state "conflict" for `ws.merge.conflicts`, else "stale").

| Item | (a) caller from entry point (file:line chain) | (b) gate test (name; labels; result) | (c) promise texts; checked? | Gap |
|---|---|---|---|---|
| FR-001 tempo change since base not counted; metre/key/chords/form/notes as before | (A) -> stale_edit.cpp:291 | ws.mg4156_stale_tempo (three positions, PF-1 :133); backlog.cap_0534.ac02_stale_proposal_merged_when_asked (roles_check.cpp:756-762); backlog.cap_0534.ac02_stale_candidate_check; all tier_gate; Passed | `stale_check.status` "passed"; checked | no |
| FR-002 merged song keeps current tempo / takes proposal's when only it changed | (A) -> merge (MG-3563 rule) via `m.proposed.score` | ws.mg4156_stale_tempo; backlog.cap_0534.ac02_stale_proposal_merged_when_asked (bpmAt(0) check); tier_gate; Passed | - | no |
| FR-003 both changed tempo -> `ws.merge.conflicts` exit 7, both tempos in fewest decimals, later changes with bar, >8 counted, first difference, two ways that work, nothing stored | (A) -> stale_edit.cpp:304-309, :121-155; studio_proposals.cpp:206-207 | ws.mg4156_stale_tempo (clash, 92.25/92.3, checkLaterTempos :200, no "choose in the studio" :159); backlog.cap_0534.ac02_stale_proposal_merged_when_asked (:772-787 both ways followed to the end); tier_gate; Passed | "the song and the proposal both changed the tempo (the song 110 bpm, the proposal 90 bpm with 80.5 bpm from bar 2); to keep the song's tempo, accept the proposal on the newest version ..."; checked (roles_check.cpp:772) | no |
| FR-004 metre change still `ws.proposal.context_stale`, tempo not named | (A) -> stale_edit.cpp:291 | ws.mg4156_stale_tempo (AC-3 :253-264); tier_gate; Passed | "meter" named, no "tempo"; checked | no |
| FR-005 `studio proposals check` same verdict; tempo clash = `conflict` | (C) studio_proposals.cpp:127 -> stale_parts.cpp:93-94 | ws.mg4156_stale_tempo (checkProposalsCheck :281-309, library through a service); tier_gate; Passed | state/code; checked at library level, not through the CLI command | no |
| FR-006 accept on moved head without `--merge-stale` -> `stale_check` skipped + note | (A) studio_proposals.cpp:259-270; schema enum :506 | backlog.cap_0534.ac02_stale_proposal_merged_when_asked (roles_check.cpp:728-736); tier_gate; Passed | note "... run it with --merge-stale --base <base> --dry-run"; checked (:735) | no |
| SC-001 3/3 positions merged, keep new tempo; planted rule caught | (A) | ws.mg4156_stale_tempo (PF-1); tier_gate; Passed | - | no |
| SC-002 clash refused 1/1, 0 versions stored, both ways to the end, later tempos, no 8 bpm pairs read alike | (A) | ws.mg4156_stale_tempo; backlog.cap_0534.ac02_stale_proposal_merged_when_asked; tier_gate; Passed | checked | no |
| SC-003 metre refused 1/1 with or without tempo | (A) | ws.mg4156_stale_tempo; tier_gate; Passed | checked | no |
| SC-004 check and accept same verdict for every planted case | (C)/(A) | ws.mg4156_stale_tempo (checkProposalsCheck); tier_gate; Passed | - | no |
| SC-005 moved head "skipped" 1/1; unmoved head no check | (A) | backlog.cap_0534.ac02_stale_proposal_merged_when_asked (:732, :788-791); tier_gate; Passed | checked | no |

## Gaps

None. Notes: tasks.md T016, T017, T021 and T022 are still unticked, but the code and docs they name are on disk
(T021: stale_edit.cpp:121-155, :304-309 and checkLaterTempos; T022: docs/cli/README.md:88-91; T017: command-catalog.md
:4550-4556 has "skipped"); T016 is a build/run step. Ticking is the author's job. FR-005's verdict is tested through
`checkProposal`, which the CLI command calls directly; no test runs `studio proposals check` on a tempo clash.
