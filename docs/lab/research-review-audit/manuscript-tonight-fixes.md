# Manuscript fixes from the review of 2026-12-09 tonight

Applies `manuscript-tonight-review.md` (review of b2b39e3dc..c11dd3f4f; its line numbers are at c11dd3f4f) to
`docs/lab/paper/manuscript.md`: major M1 and minors m1-m12. Each cited source was re-read before the change. The same
M1 overclaim was checked in `technical-report.md` and `experiments.md`; one clarifying sentence was added to each.
Edits were made with Python (`newline=''`, binary write), keeping each file's line endings.

## Hashes (sha256)

| File | Before | After | Line endings |
|---|---|---|---|
| manuscript.md | 80c679d1c6391cc8b75032cd8d2a1457f3b2ad1dac504a480bacc360577c545b | 72d20ad35615bbe689f24a2170b4de364d0de25438346c71a202b61b84a23613 | CRLF on all 1398 lines (was 1389) |
| technical-report.md | 71c2981750721e0fff8098fd46bb3fac042f946c302ea3e0ba184215c8f6445b | 7de74bc536d87b3c07ee74c758a783d55d963c4b5b65725f37ec7c7c58abc38b | LF, 0 CRLF |
| experiments.md | b131fc35a9639de6386402452a2751f491d852498a68c2270c636ae744e814dd | 1f416e5260e6bf51f0376c911e1fb013b4e0981f42fe0de1a455e15615555ad7 | LF, 0 CRLF |

## Manuscript constraint checks (after)

- CRLF on every line (1398 CRLF, 0 bare LF, 0 bare CR). Every new or rewrapped prose line is at most 120 columns;
  lines over 120 columns fell from 284 to 283 (all remaining ones pre-existing or table rows).
- Exactly one `## 5. Results`; 0 `r6:`, 0 HTML comments, 0 `[@`.
- 158 identifiers (73 DOI, 85 arXiv) by `scripts/experiments/citations.py` DOI_RE/ARXIV_RE and its normalisation;
  unchanged from before.
- No new sentence states or predicts an RC1 or reproduction outcome; planned steps use "would".

## Changes in manuscript.md (old -> new -> source)

### m12 (Status, 44-word sentence)

Old:

```text
**Status.** Internal report. It will not be submitted. It is not peer reviewed: every review of it was a simulated,
AI-assisted pass. One team, one Windows host, no human participants and no listening. Everything from runs is
exploratory and descriptive. The registered primary question is not answered here, and the later study planned under a
400 USD hard cap (the "400 USD study") does not take it up either: it asks narrower questions about scoped regeneration
under locks and about declared context (Section 10.3). That study is staged: a paid pilot of up to 28 USD, then
outcome-blind funding triggers decide whether its paid family runs. It cites this report only as design rationale, never
as evidence. Section 9 lists the claims this report does not make.
```

New:

```text
**Status.** Internal report. It will not be submitted. It is not peer reviewed: every review of it was a simulated,
AI-assisted pass. One team, one Windows host, no human participants and no listening. Everything from runs is
exploratory and descriptive. The registered primary question is not answered here. The later study planned under a 400
USD hard cap (the "400 USD study") does not take it up either. It asks narrower questions about scoped regeneration
under locks and about declared context (Section 10.3). That study is staged: a paid pilot of up to 28 USD, then
outcome-blind funding triggers decide whether its paid family runs. It cites this report only as design rationale, never
as evidence. Section 9 lists the claims this report does not make.
```

Source: review m12; no fact changed, sentence split only.

### m12 (Thesis, ~119-word sentence)

Old:

```text
**Thesis.** On one machine and the pinned build, MidiGenesis's deterministic substrate makes the realisation of
recorded LLM-written plans reproducible in the narrow sense of repeatable (same machine, same build, same inputs;
repeatability in ACM's terms, not reproduction by others; the planned Windows, Linux and macOS steps, none run, are
listed in the reproducibility statement): all 183 plans that an earlier build had accepted from Claude and Qwen (of 229
recorded cells, after up to two validator-guided repair turns) remained valid, realised byte-identically on rerun and
identically to the output recorded on the earlier build, and survived decompilation (serialisation of the notes into an engine-free plan, not recovery of the model's plan) and
recompilation except for 8 same-pitch overlapping notes. Separately,
```

New:

```text
**Thesis.** On one machine and the pinned build, MidiGenesis's deterministic substrate makes the realisation of recorded
LLM-written plans reproducible in the narrow sense of repeatable (same machine, same build, same inputs; repeatability
in ACM's terms, not reproduction by others). All 183 plans that an earlier build had accepted from Claude and Qwen (of
229 recorded cells, after up to two validator-guided repair turns) remained valid and realised byte-identically on rerun
and identically to the output recorded on the earlier build. They also survived decompilation (serialisation of the
notes into an engine-free plan, not recovery of the model's plan) and recompilation except for 8 same-pitch overlapping
notes. The planned Windows, Linux and macOS steps, none run, are listed in the reproducibility statement.
Separately,
```

Source: review m12; planned-steps clause moved to its own sentence; the long realisation sentence also split in two ("remained valid and realised ...". "They also survived ...") without changing meaning.

### m12 (Table 1 caption)

Old:

```text
with roles, tools, edit transactions, evaluation and local models: technical report Table T1). The edit-state and
evaluation cells were re-checked against the papers in REV-07 (except three counts and details: 15 professionals, 21
participants, checker validated); the code column and parts of the validation column come from the novelty matrix
(GitHub API and paper reads, 2026-12-03) and were not re-checked.
```

New:

```text
with roles, tools, edit transactions, evaluation and local models: technical report Table T1). The edit-state and
evaluation cells were re-checked against the papers in REV-07 (except three details: ByteComposer's 15 professionals,
DAWZY's 21 participants and StruSpec's "checker validated"). The code column and parts of the validation column come
from the novelty matrix (GitHub API and paper reads, 2026-12-03) and were not re-checked.
```

Source: rev16-factcheck-recheck.md:100 and rev16-placement-factcheck.md:64 (ByteComposer "15 professionals", DAWZY "21 participants", StruSpec "checker validated"); Table 1 rows (ms:178, 182, 185).

### m8 (Section 4.5 heading)

Old:

```text
**Summary of items 26-35.**
```

New:

```text
**Summary of items 26-40.**
```

Source: deviations.md items 36-40 on origin/main (eaaf3d76d).

### m8 (Section 4.5 summary, items 38-40)

Old:

```text
appended on main on 2026-12-09. None of these items reports an RC1 result.
```

New:

```text
appended on main on 2026-12-09. Items 38-40 fix the planned reproduction route and order: step W, a same-host
recomputation on Windows, then Linux Track A on the same host, then the macOS A-ind leg on a second host of the same
team (reproducibility statement). None has run, and none of these items reports an RC1 result.
```

Source: deviations.md items 38 (Track A, same host, WSL2), 39 (A-ind, separate physical computer, same team), 40 (order Windows, Linux, macOS; step W same-host recomputation); rev13-reproduction-plan.md:18-22.

### m9 (Table 7 source cell)

Old:

```text
| Failed, no plan (37 without diagnostics; 4 syntax, 3 names, 2 other) | 46 | committed results |
```

New:

```text
| Failed, no plan (37 without diagnostics; 4 syntax, 3 names, 2 other) | 46 | committed results (total); breakdown by error strings from the lost raw record |
```

Source: manuscript Section 5.8 text (ms:619-622 at c11dd3f4f): the 37/4/3/2 breakdown comes from error strings in the lost raw record.

### m10 (Section 5.8, step W)

Old:

```text
deviation item 40) is likewise a same-host repeatability check, not an independent reproduction.
```

New:

```text
deviation item 40) covers RC1, not X8, and is also a same-host repeatability check, not an independent reproduction.
```

Source: deviations.md item 40 and rev13-reproduction-plan.md:20: W recomputes every reported RC1 number from the stored outputs; no X8 input.

### M1 (Section 9 item 10)

Old:

```text
    reproducible: hosted API outputs often differ at temperature 0, and local Qwen repeatability is untested. The
    planned macOS A-ind leg (deviation item 39) would test the single-machine part only once run; it has not run.
```

New:

```text
    reproducible: hosted API outputs often differ at temperature 0, and local Qwen repeatability is untested. The
    planned macOS A-ind leg (deviation item 39) has not run. It would not test this limit directly: it reruns RC1
    offline entries, not X1 or X8, on another build and CPU architecture, under tolerances, not byte identity.
```

Source: deviations.md item 39 (OS, arm64, Apple clang, libc++, cross-architecture tolerances); rev13-reproduction-plan.md:22, 48-53 (M-L1..M-L3 inputs: dev fixtures, stored RC1 outputs, RC1 offline entries; no X1, X8 or census row); manuscript Section 7.3 C20 (ms:1006-1007).

### m11 (Section 9 item 11)

Old:

```text
    exists: every planned step (W, Linux Track A, macOS A-ind) is run by the same team, and A-ind is an independent
    host, not an independent group.
```

New:

```text
    exists: every planned step (W, Linux Track A, macOS A-ind) would be run by the same team, and A-ind is an
    independent host, not an independent group.
```

Source: review m11; deviations.md items 38-40 (none run).

### m7 (Section 10 intro)

Old:

```text
Sections 10.1 and 10.2 list tests this report could not run. The planned 400 USD study does not include them (Section
10.3); they stay open for later work under a separate approval.
```

New:

```text
Sections 10.1 and 10.2 list tests this report could not run. The planned 400 USD study does not run these arms or reruns
(Section 10.3). It scores its own endpoints on realised notes, which touches Section 10.2, item 3 only for its own
briefs. The tests stay open for later work under a separate approval.
```

Source: rev14-new-study-protocol-draft.md:223-226 (scope checks on realised notes, incl. a named chord at a named bar); candidate-studies.md:299.

### m12 (Section 10.2 item 1, 43 words)

Old:

```text
1. Outside the 400 USD study, which does not include them: run the blocked provider arms (direct notes, roles,
   tool-grounded diagnosis, model comparison) under a separately approved cap, with matched budgets, several runs per
   cell, pinned model versions and the product's repair limit.
```

New:

```text
1. Run the blocked provider arms (direct notes, roles, tool-grounded diagnosis, model comparison) under a separately
   approved cap. Use matched budgets, several runs per cell, pinned model versions and the product's repair limit. The
   400 USD study does not include them.
```

Source: review m12; split only.

### m6, m1, m12 "native", m3 (prose), m2 (Section 10.3 opening paragraph)

Old:

```text
This subsection is untested hypothesis throughout. The design is chosen but not registered, and no money is committed
beyond a paid pilot of up to 28 USD. The owner approved a staged plan with two families on one sealed set of fresh
briefs. F1 (CS-11) compares native basic regeneration (B) with the same generator given declared context (C), at 0 USD;
its primary endpoint is chosen after a free nine-brief native pilot (A5). F2 (CS-1 with CS-2) is the paid family: scoped
regeneration under locks (S) against whole-song regeneration (W) and against the same scoped request without locks
(S-nolock). Its primary family is H2 (S vs W) and H3 (S vs S-nolock), both on the note edits needed to reach an
acceptable export (E), Holm m = 2. Locked-material preservation (H1, S vs W) is a tested secondary. A paid planner arm D
for F1 is held until A5. The study's arms B, C and D are not RC1's arms C and D. Funding is staged. A paid pilot runs on
10 development briefs. Six outcome-blind triggers (T1-T6), sealed before A5, then decide once, by arithmetic and before
the withheld briefs are opened, between full F2, H2 alone and no F2, and whether D is added. They read cost, technical
failure, within-arm noise, the lock-refusal rate, brief and engineering readiness, and A5's discordance share, never an
arm contrast. T1 sets n, within the cap that T5 sets from the sealed brief count: 100-150 briefs when F2 is funded. F1
keeps its full brief count in every outcome. The candidate register (`candidate-studies.md`) keeps the other questions
below. In every candidate the unit is one brief (or one album); seeds, repairs, tracks and files are nested in it, and
endpoints would be measured on realised notes by an independent checker, never on declared metadata.
```

New:

```text
The questions in this subsection are untested hypotheses. The design facts below describe a plan; no part of the study
has run. The design is chosen but not registered. No money is committed. The owner approved a cap of up to 28 USD for a
paid pilot, to be spent only after budget activation (O17). The owner approved a staged plan with two families on one
sealed set of fresh briefs. F1 (CS-11) compares engine-only (no model) basic regeneration (B) with the same generator
given declared context (C), at 0 USD; its primary endpoint is chosen after a free nine-brief engine-only pilot (A5). F2
(CS-1 with CS-2) is the paid family: scoped regeneration under locks (S) against whole-song regeneration (W) and against
the same scoped request without locks (S-nolock). Its primary family is H2 (S vs W) and H3 (S vs S-nolock), both on the
note edits needed to reach an acceptable export (E), Holm m = 2. Locked-material preservation (H1, S vs W) is a tested
secondary. A paid planner arm D for F1 is held until A5 and never runs unless F2 is funded. The study's arms B, C and D
are not RC1's arms C and D. Funding is staged. A paid pilot runs on 10 development briefs. Six outcome-blind triggers
(T1-T6), sealed before A5, give one outcome by arithmetic before the withheld briefs are opened: full F2, H2 alone or no
F2, with or without D. The owner may accept that outcome or release the money, never widen it. The triggers read cost,
technical failure, within-arm noise, the lock-refusal rate, brief and engineering readiness, and A5's discordance share,
never an arm contrast. T1 sets n, within the cap that T5 sets from the sealed brief count: 100-150 briefs when F2 is
funded. F1 keeps its full brief count in every outcome. The candidate register (`candidate-studies.md`) keeps the other
questions below. In every candidate the unit is one brief (or one album); seeds, repairs, tracks and files are nested in
it, and endpoints would be measured on realised notes by an independent checker, never on declared metadata.
```

Source: m6: review m6. m1: rev14-new-study-protocol-draft.md:19, :496 ("No budget is committed"), study400-funding-triggers.md:217-220 (approved cap, "No paid call before O17"), amendment-001:7-9 (cap raised to 28 USD). "native": candidate-studies.md:183 ("native arms make no provider call"), rev14:612. m3: study400-funding-triggers.md:29 ("D never runs under outcome 3"), :178 ("never funds D without F2"). m2: study400-funding-triggers.md:207 ("either accepts the outcome the table gives or releases the money"); "They read" became "The triggers read" so the referent stays the triggers. The paragraph was rewrapped to 120 columns, which also fixed one pre-existing 129-column line.

### m3 (CS-11 row)

Old:

```text
paid arm D held until A5 and added only if T6 and D's own pilot conditions hold |
```

New:

```text
paid arm D held until A5 and added only if F2 is funded and T6 and D's own pilot conditions hold |
```

Source: study400-funding-triggers.md:29, :178.

### m5, m4 (What RC1 may inform)

Old:

```text
**What RC1 may inform.** RC1 may inform feasibility and mechanics, never which answer to expect. RC1 cost per cell,
refusal shares and within-arm test-retest may appear only as labelled sensitivity rows beside the funding triggers and
the power tables. They never change a trigger verdict and never set n. No contrast between RC1 arms, effect size, p
value or sign of an effect is read. RC1 had no matched W or S-nolock arm. For planning, a paired two-sided test at α =
0.025 with power 0.80 needs about 40 briefs for d_z 0.5 and about 111 for d_z 0.3. Under the protocol's central
assumptions, with ties and no-output cells, both paid primaries are underpowered at any n the cap allows: H2 about 0.26
at n = 100 and 0.38 at n = 150, H3 about 0.19 and 0.29. A modest share of refused scoped plans can cancel or reverse H2.
A null result will mean "not distinguishable at this n", never equivalence. The free F1 contrast is limited by how few
briefs differ between arms, not by money (central power 0.35 at n = 100). RC1 data are never a test set for the 400 USD
study (Section 9, item 20).
```

New:

```text
**What RC1 may inform.** RC1 may inform feasibility and mechanics, never which answer to expect. RC1 cost per cell, the
share of cells the request guard refused (a cost refusal, not a lock refusal) and within-arm test-retest may appear only
as labelled sensitivity rows beside the funding triggers and the power tables. They never change a trigger verdict and
never set n. No contrast between RC1 arms, effect size, p value or sign of an effect is read. RC1 had no matched W or
S-nolock arm. For planning, a paired two-sided test at α = 0.025 with power 0.80 needs about 40 briefs for d_z 0.5 and
about 111 for d_z 0.3. Under the protocol's central assumptions, with ties and no-output cells, both paid primaries are
underpowered at any n the cap allows: H2 about 0.26 at n = 100 and 0.38 at n = 150, H3 about 0.19 and 0.29 (each at
two-sided α 0.025, the first Holm step). A modest share of refused scoped plans can cancel or reverse H2. A null result
will mean "not distinguishable at this n", never equivalence. The free F1 contrast is limited by how few briefs differ
between arms, not by money (central power 0.35 at n = 100, exact McNemar at α 0.05). RC1 data are never a test set for
the 400 USD study (Section 9, item 20).
```

Source: m5: study400-funding-triggers.md:187 ("the share of cells refused by the request guard"); rev14:587 (the per-request guard refuses sends above the cost cap). m4: rev14:433, :451 and h2-h3-power-check.md:33, :49 (H2/H3 at two-sided alpha 0.025, Holm step 1); rev14:489 (F1 exact McNemar, alpha 0.05, 0.35 at n = 100).

### M1 related, m11, m12 (reproducibility statement, planned reproduction order)

Old:

```text
**Planned reproduction order.** The owner fixed the order Windows, then Linux, then macOS. None of the three steps has
run, and this report states or predicts no outcome for any of them. Step W is a same-host recomputation (Windows,
same frozen binaries; deviation item 40): it recomputes every reported RC1 number from the stored outputs
with the frozen bin-root binaries, at zero paid cost, and requires exact equality; it is a repeatability check, not
an independent one. Linux Track A (deviation item 38) runs on the same host, same commit, alternate OS and toolchain
(Linux under WSL2), in three legs (dev fixtures, recomputation from the stored outputs, offline re-execution of the
RC1 offline entries) under frozen tolerances; it is not independent. macOS A-ind (deviation item 39) is an independent
host, cross-platform, same project team: the first independent-host leg, not an independent group. It uses an
unpatched build; a build that needs a platform patch is reported as "not reproduced (platform patch needed)", and its
cross-architecture tolerances are fixed before any output is produced. Only the macOS leg, once run, bears on the
single-machine limit (Section 9, item 10); none of the three is an independent-group reproduction (item 11).
```

New:

```text
**Planned reproduction order.** The owner fixed the order Windows, then Linux, then macOS. None of the three steps has
run, and this report states or predicts no outcome for any of them. Step W is a same-host recomputation (Windows, same
frozen binaries; deviation item 40). It would recompute every reported RC1 number from the stored outputs with the
frozen bin-root binaries, at zero paid cost, and would require exact equality; it is a repeatability check, not an
independent one. Linux Track A (deviation item 38) would run on the same host, same commit, alternate OS and toolchain
(Linux under WSL2), under frozen tolerances; it is not independent. It has three legs: dev fixtures, recomputation from
the stored outputs, and offline re-execution of the RC1 offline entries. macOS A-ind (deviation item 39) is an
independent host, cross-platform, same project team: the first independent-host leg, not an independent group. It would
use an unpatched build; a build that needs a platform patch would be reported as "not reproduced (platform patch
needed)", and its cross-architecture tolerances are fixed before any output is produced. Only the macOS leg would run on
a second machine. It changes the build and architecture too, and it does not rerun X1 or X8, so it would not settle the
single-machine limit of Section 9, item 10. None of the three is an independent-group reproduction (item 11).
```

Source: M1: as for item 10. m11: future/conditional tense for W, Track A and A-ind steps. m12: W sentence split after "deviation item 40)"; the three Linux legs given as their own sentence (rev13:48-53).

## Changes in technical-report.md and experiments.md (M1, matching wording)

Searched both files for macOS, A-ind, single-machine and one-machine wording. Neither says the macOS leg tests the
X1/X8 limit, but two passages place "only the macOS step uses an independent host" directly beside the same-machine
determinism scope, where it can be read as bearing on it. A clarifying sentence was added to each. The reproduction
paragraphs (technical-report.md Section 11, experiments.md 5.4) make no such link and were left unchanged.

### technical-report.md, Section 10 "Statistics" item (simulated review waves)

Old: `... and only the macOS step uses an independent host (Section 11).`

New: `... and only the macOS step uses an independent host (Section 11). That step reruns RC1 offline entries, not X1
or X8, on another build and CPU architecture, under tolerances, not byte identity, so it would not test the
single-machine determinism limit.`

Source: deviations.md item 39; rev13-reproduction-plan.md:22, 48-53.

### experiments.md, X1 "Planned RC1 reproduction" bullet

Old: `5.4. Only the macOS step uses an independent host. None has run.`

New: `5.4. Only the macOS step uses an independent host. None has run. The macOS step reruns RC1 offline entries, not X1
or X8, on another build and CPU architecture, under tolerances, not byte identity, so it would not test this
single-machine scope.`

Source: deviations.md item 39; rev13-reproduction-plan.md:22, 48-53.

## Skipped or adjusted

- m8: the review's heading proposal was "Summary of items 26-37"; the brief asked to introduce items 38-40 too, so
  the heading is "Summary of items 26-40". The "Later items" sentence (items 26-31 and 32-35 concern the RC1 runs;
  Section 6 names each one) was left unchanged, because Section 6 does not cite items 36-40.
- m3: besides the CS-11 row, the prose sentence on arm D now says D "never runs unless F2 is funded".
- m12 Table 1 caption: double quotes kept for "checker validated" (manuscript style) instead of the review's single
  quotes.
- No finding was skipped.
