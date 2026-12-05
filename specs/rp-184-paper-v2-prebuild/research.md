# Research: RP-184 decisions

## D1 Effect classes

- Decision: four effects on a reason: strengthens (a counted link is added), holds (nothing changes), weakens (the
  reason is flagged conceded and narrowed by frozen text), falls (the reason is graded C with a direct contrary link,
  D if the narrowing is not applied). "Unaffected" is "holds" for an entry that cannot move the reason.
- Rationale: the rubric (claim-strength.md) is defined on counted links, concessions, design status and unanswered
  objections, so every Round 6 outcome must be expressed as a change to one of these.
- Alternatives: a numeric score per reason (rejected: not the rubric the paper reports).

## D2 Reason grades and aggregation

- Decision: reason grade D (no counted link or unanswered major objection), C (design property, fallen, or no direct
  link in a claim resting on design: C07, C09, C10, C11, C18), B (conceded or fewer than 2 direct links), A otherwise.
  Claim grade = worst reason grade, capped at B for claim-level concession or self-declared few/preprint evidence
  (C01, C02, C03, C08, C12, C14, C15, C16, C19) and at C for a claim declared design rationale or proposal (C09, C10,
  C11, C18). Conceded reasons: C01-R3, C05-R1, C05-R4, C06-R2, C08-R4, C11-R2, C12-R1, C12-R3, C13-R1, C17-R2,
  C19-R3, C20-R1, C20-R3, C20-R4. Design property reason: C07-R2.
- Rationale: verified by the helper: reproduces 20 of 20 round 2 grades (A 0, B 15, C 5, D 0).
- Alternatives: claim-level grading only (rejected: the worksheet needs reason-level effects).

## D3 Strengthening path

- Decision: a support adds a link only when the claim-table status of the family reason is `newly backed` (R6-242),
  the method was not a fallback, E26 reproduced the entry, and E39 does not label it fragile; direct if E39 says
  `robust`, indirect if `mixed` or unlabelled.
- Rationale: conservative reading of fields the frozen entries leave open (fallback counting, E39 label use).
- Consequence (pre-computed): no reason's current concession is lifted, so under current flags only C04 can rise
  (B to A, via E47 on C04-R3 with a robust, reproduced support); C07-R3 and C09-R1 can rise from C to B as reasons
  but their claims stay C.

## D4 Non-family listings

- Decision: census, check, by_construction and reanalysis entries, and contrast entries on reasons outside their
  family, never strengthen; their frozen contrary narrowing flags the reason conceded.
- Rationale: experiments-r6.md Conventions say these weights never move a claim reason; flagging a concession cannot
  strengthen, so it is the conservative reading (README ruling R-3).

## D5 Missing outcomes

- Decision: not_run and not_estimable enter Holm with p = 1 (R6-242); grade holds; the paper states the test was not
  run or not estimable with its reason, never "null". An optional arm not run never affects a grade.

## D6 Placeholder schema

- Decision: placeholders use five roots: `{{Exx.result.*}}` (R6-002 result.md/manifest.json of docs/lab/engineering/
  rounds/round6/results/E-NN/), `{{family_table.<reason>.*}}` (R6-242 family-table.json), `{{claim_table.<reason>.*}}`
  (R6-242 claim-table.json), `{{release.*}}` (R6-090 release-manifest.json), `{{reproduce.*}}` (R6-243
  reproduce-report.json) plus `{{evidence_build.*}}` (R6-230 evidence-build.json) and `{{regrade.*}}` (this
  worksheet's own output). Field names follow the prompts' wording; those the prompts name only in prose are listed in
  the README for confirmation against the implemented JSON.

## D7 Freeze

- Decision: sha256 of the committed blob of decision-rules.md (`git show HEAD:<path>`, LF line endings as stored) and
  of the working copy are both recorded in status.md; the committed-blob hash is the binding one.
- Rationale: the worktree converts LF to CRLF on checkout, so a working-copy hash alone is not stable across machines.

## D8 Tail effort

- Decision: README states the expected tail: about 2 h substitution and branch selection with the worksheet, about
  1 h each for the red team and the fact check run by agents, about 1 h integration; under one working day.
