# Manuscript and candidate register: exploratory 400 USD study wording

Date: 2026-12-09 (EST). Author: research lead. Source: [study400-exploratory-design.md](study400-exploratory-design.md)
rev b (6f54dedb2), section 12 (12.1 manuscript, 12.2 candidate register). Owner decision, relayed verbatim by the PM on
2026-12-09: "Exploratory, dev briefs". The owner's money and listening questions (design section 11) are still open, so
paid spending beyond the 28 USD pilot is written as "planned, subject to the owner's funding decision" and no figure is
stated as decided. No run output, RC1 figure or study outcome was read. Nothing under out/ was opened or searched.

Files edited: `docs/lab/paper/manuscript.md` and `docs/lab/paper/candidate-studies.md` (the register lives in
docs/lab/paper, as the design's "CAND" link says; there is no copy in this folder).

Old line numbers are those at 6f54dedb2. New line numbers are those after this change.

## 1. Manuscript (docs/lab/paper/manuscript.md)

### 1.1 Status paragraph (old 12-13; new 12-15)

Old: "That study is staged: a paid pilot of up to 28 USD, then outcome-blind funding triggers decide whether its paid
family runs."

New: "It is planned as a pre-specified exploratory study on test briefs written by the project's research session (an
AI agent), not on a withheld set, so it will make no confirmatory claim. A paid pilot of up to 28 USD comes first. Any
further paid spending is planned, subject to the owner's funding decision: a separate, dated owner decision on fixed
arithmetic."

Deviation from the design text: the design's semicolon sentence is split in two, and "planned, subject to the owner's
funding decision" is added (owner money question open).

### 1.2 Section 10.3 design paragraph (old 1166-1178; new 1168-1188)

Old (from "The owner approved a staged plan" to "every outcome."): "The owner approved a staged plan with two families on
one sealed set of fresh briefs. F1 (CS-11) compares engine-only (no model) basic regeneration (B) with the same
generator given declared context (C), at 0 USD; its primary endpoint is chosen after a free nine-brief engine-only pilot
(A5). F2 (CS-1 with CS-2) is the paid family: scoped regeneration under locks (S) against whole-song regeneration (W)
and against the same scoped request without locks (S-nolock). Its primary family is H2 (S vs W) and H3 (S vs S-nolock),
both on the note edits needed to reach an acceptable export (E), Holm m = 2. Locked-material preservation (H1, S vs W)
is a tested secondary. A paid planner arm D for F1 is held until A5 and never runs unless F2 is funded. The study's arms
B, C and D are not RC1's arms C and D. Funding is staged. A paid pilot runs on 10 development briefs. Six outcome-blind
triggers (T1-T6), sealed before A5, give one outcome by arithmetic before the withheld briefs are opened: full F2, H2
alone or no F2, with or without D. The owner may accept that outcome or release the money, never widen it. The triggers
read cost, technical failure, within-arm noise, the lock-refusal rate, brief and engineering readiness, and A5's
discordance share, never an arm contrast. T1 sets n, within the cap that T5 sets from the sealed brief count: 100-150
briefs when F2 is funded. F1 keeps its full brief count in every outcome."

New: the design's section 12.1 replacement text, verbatim, with three changes:
- kept from the old text (it is a naming fact, not a power or alpha sentence): "The study's arms B, C and D are not
  RC1's arms C and D.";
- design "The sealed funding rule then releases the paid family, because no withheld set exists; a paid block runs only
  if the owner chooses it in the one decision record, on arithmetic fixed before A5, at 60 to 150 briefs." became "The
  sealed funding rule then releases the paid family, because no withheld set exists. Any paid block is planned, subject
  to the owner's funding decision: it runs only if the owner chooses it in the one decision record, on arithmetic
  planned to be fixed before A5, at a planned 60 to 150 briefs." (owner question 1 is open: amendment 005, which fixes
  the arithmetic and the 60 floor, is not yet sealed);
- the paragraph rewrapped at 120 characters.

The sentences before ("The questions in this subsection ... (O17).") and after ("The candidate register ... declared
metadata.") are unchanged.

### 1.3 Section 10.3 table

CS-1 (old 1184; new 1194). Old status: "Family F2 (paid). Primary H2 on E; protocol drafted, not registered; runs only
if triggers T1, T2 and T5 hold after the paid pilot". New: "Family F2 (paid), exploratory. Paired differences with 95%
intervals, led by the acceptable-export share; planned, subject to the owner's funding decision: runs only if the owner
funds a block at the decision moment". ("planned, subject to the owner's funding decision" added to the design text.)

CS-2 (old 1185; new 1195). Old status: "Family F2, primary H3 (S vs S-nolock on E); runs only if triggers T3 and T4 also
hold, else "not run" and H2 is tested alone at two-sided α 0.025". New: "Family F2, exploratory (S vs S-nolock on E);
run only if pilot triggers T3 and T4 hold".

CS-11 (old 1194; new 1204). Old status: "Family F1 (0 USD primary, exact McNemar, endpoint chosen after A5); paid arm D
held until A5 and added only if F2 is funded and T6 and D's own pilot conditions hold". New: "Family F1 (0 USD),
exploratory, endpoint chosen after A5; paid arm D held until A5 and added last, by fixed rules".

The question columns are unchanged.

### 1.4 Rejected designs (old 1196-1202; new 1206-1213)

Old: "any confirmatory design under 60 briefs;" New: "any design under 60 briefs;".

Old: "and using any outcome of the study itself to decide whether to fund its paid family. The paid family is funded
only at n of at least 100." New: "and using any outcome of the study itself to decide whether to fund its paid family,
beyond the pilot's trigger values (cost, technical failure, the within-arm noise count T3 and the lock-refusal share T4;
none is a contrast between arms). The paid block, if funded, is planned at 60 to 150 briefs." (design "runs at" became
"is planned at", owner money question open.)

### 1.5 "What RC1 may inform" (old 1204-1214; new 1215-1225)

Old: "**What RC1 may inform.** RC1 may inform feasibility and mechanics, never which answer to expect. RC1 cost per
cell, the share of cells the request guard refused (a cost refusal, not a lock refusal) and within-arm test-retest may
appear only as labelled sensitivity rows beside the funding triggers and the power tables. They never change a trigger
verdict and never set n. No contrast between RC1 arms, effect size, p value or sign of an effect is read. RC1 had no
matched W or S-nolock arm. For planning, a paired two-sided test at α = 0.025 with power 0.80 needs about 40 briefs for
d_z 0.5 and about 111 for d_z 0.3. Under the protocol's central assumptions, with ties and no-output cells, both paid
primaries are underpowered at any n the cap allows: H2 about 0.26 at n = 100 and 0.38 at n = 150, H3 about 0.19 and
0.29 (each at two-sided α 0.025, the first Holm step). A modest share of refused scoped plans can cancel or reverse H2.
A null result will mean "not distinguishable at this n", never equivalence. The free F1 contrast is limited by how few
briefs differ between arms, not by money (central power 0.35 at n = 100, exact McNemar at α 0.05). RC1 data are never a
test set for the 400 USD study (Section 9, item 20)."

New: the design's section 12.1 replacement paragraph, verbatim ("... beside the funding triggers. They never change a
trigger value and never set n. ... The study reports intervals, not tests. Under the protocol's assumptions (not data;
the true values are unknown), at n = 100 the 95% interval for the difference in the share of acceptable exports would
be about 0.09 to 0.25 wide in all (about plus or minus 0.05 to 0.13), depending on how often the arms differ. A modest
share of refused scoped plans can move the H2 estimate to zero or past it. An interval that includes zero will be
reported as compatible with no difference and with differences up to its ends, never as equivalence. The free F1
contrast is limited by how few briefs differ between arms, not by money: at n = 100 its interval would be about 0.05 to
0.14 wide under the same assumptions. RC1 data are never a test set for the 400 USD study (Section 9, item 20).").

### 1.6 Power and alpha sentences removed (design 12.1 list; all inside the replaced text)

Old 1171-1172 (H2/H3 primary family, Holm m = 2; H1 tested secondary); old 1184 (CS-1 "Primary H2 on E", "runs only if
triggers T1, T2 and T5 hold"); old 1185 (CS-2 "H2 is tested alone at two-sided α 0.025"); old 1194 (CS-11 "0 USD
primary, exact McNemar"); old 1200 ("any confirmatory design under 60 briefs"); old 1201-1202 ("funded only at n of at
least 100"); old 1207-1209 (alpha 0.025, power 0.80, 40 and 111 briefs); old 1209-1211 (H2 0.26/0.38, H3 0.19/0.29, first
Holm step); old 1212-1213 (central power 0.35, exact McNemar at α 0.05). None remains in the file.

### 1.7 Checks after editing

- CRLF kept: 1409 LF, 1409 CRLF.
- "## 5. Results": 1.
- `r6:`: 0. HTML comments (`<!--`): 0. `[@`: 0.
- Identifiers unchanged: 73 `doi:`, 85 `arXiv:` (as before).
- No new claim beyond design section 12.1; no dollar figure beyond the owner-approved 28 USD pilot cap.

## 2. Candidate register (docs/lab/paper/candidate-studies.md)

All changes are dated notes beside the old text; no old text was deleted. The edited paragraphs were rewrapped at 120
characters. The file stays CRLF.

### 2.1 Section 1, Data rule (old 53-54; new 53-57)

Old (kept): "Fresh briefs, written and sealed outside engineering and research. RC1 tuning or holdout prompts are never
evaluation data."

Added: "(superseded 2026-12-09, owner decision "Exploratory, dev briefs": fresh briefs, written by the project's research
session (an AI agent of the same model family as the model tested) and frozen by hash before A5 if ready, and in any
case before any A5 output is read and before the paid pilot; no withheld set. RC1 tuning or holdout prompts are never
evaluation data. See study400-exploratory-design.md rev b (6f54dedb2) section 12.2.)"

### 2.2 CS-1 status (old 250-254; new 253-263)

Added after the earlier "finding 9)" note: "(superseded again 2026-12-09, owner decision "Exploratory, dev briefs":
Family F2 (paid), exploratory. Paired differences with 95% intervals, led by the acceptable-export share; no Holm family
and no alpha; planned, subject to the owner's funding decision: runs only if the owner funds a block at the decision
moment; see study400-exploratory-design.md rev b (6f54dedb2) section 12.1)".

Added after "Under the staged plan (section 10) CS-1 is the paid family F2, added only if the outcome-blind trigger is
met.": "(superseded 2026-12-09, exploratory design: the sealed rule gives Release, since no withheld set exists; a paid
block runs only if the owner chooses it at the decision moment; no figure is decided.)"

### 2.3 CS-2 status (old 302-307; new 311-318)

Added after "finding 10 and study400-funding-triggers.md)": "(superseded again 2026-12-09, owner decision "Exploratory,
dev briefs": Family F2, exploratory (S vs S-nolock on E); run only if pilot triggers T3 and T4 hold; a paired difference
with a 95% interval, no alpha; see study400-exploratory-design.md rev b (6f54dedb2) section 12.1)".

### 2.4 CS-11 status (old 492-496; new 503-508)

Added after "finding 11)": "(superseded again 2026-12-09, owner decision "Exploratory, dev briefs": Family F1 (0 USD),
exploratory, endpoint chosen after A5; paid arm D held until A5 and added last, by fixed rules; see
study400-exploratory-design.md rev b (6f54dedb2) section 12.1)".

### 2.5 Section 9, D1 lead sentence (old 753-756; new 766-770)

Old (kept): "Among the works examined, none compares, on fresh withheld briefs and at a matched provider budget, a
scoped LLM edit route ... by an oracle written separately from the product."

Added after it: "(superseded 2026-12-09, owner decision "Exploratory, dev briefs": read "none compares, at a matched
provider budget," for "none compares, on fresh withheld briefs and at a matched provider budget,". The planned study
does not close the withheld-brief gap either: its briefs are written by the project's own research session; see
study400-exploratory-design.md rev b (6f54dedb2) section 12.2.)"

### 2.6 Section 9, D1 (c) (old 761; new 777-780)

Old (kept): "(c) fresh briefs sealed outside engineering, under a registered protocol".

Added: "(withdrawn 2026-12-09: under the exploratory design (owner decision "Exploratory, dev briefs", 2026-12-09), D1
(a) and (b) remain as exploratory evidence only. Like SeraEdit's, this study's tasks are author-written development
tasks, so the fresh-brief gap stays open)".

### 2.7 Section 10 entry (new 833-837)

Added a bullet after "Still open": "**Owner decision on the brief source (2026-12-09, owner via the PM session,
verbatim).** "Exploratory, dev briefs". The 400 USD study is planned as a pre-specified exploratory study on development
briefs written by the project's research session. There is no withheld set and no confirmatory claim. The withheld-brief
design is dropped. The paid pilot (cap 28 USD) stays. Any paid block beyond it is planned, subject to the owner's
funding decision; no figure is decided. The owner's money and listening questions are still open. See
study400-exploratory-design.md rev b (6f54dedb2)."

## 3. Left as is (outside the listed scope)

- candidate-studies.md section 1, Power bullet: still names Holm, alpha 0.025 and "No confirmatory design runs below 60
  briefs", with its earlier T1 note.
- candidate-studies.md section 10, trigger paragraph: "recorded with its inputs before the withheld brief set is
  opened".
These read as history under the new section 10 entry; a later pass may add dated notes there.

## 4. Follow-up: the two leftover register passages (2026-12-09)

Both passages in section 3 now carry dated notes; no old text was deleted. The file stays CRLF. Line numbers are those
after the section 2 edits (old) and after this follow-up (new).

### 4.1 Section 1, Power bullet (old 62-65; new 62-70)

Old (kept, with its earlier T1 note): "Paired, two-sided alpha 0.025 (Holm first step of 2), power 0.80, Wilcoxon
efficiency 0.955. d_z 0.5 needs about 40 briefs, d_z 0.4 about 63, d_z 0.3 about 111, d_z 0.2 about 249. No
confirmatory design runs below 60 briefs. (superseded 2026-12-09 for the paid family F2: ...)"

Added: "(superseded again 2026-12-09, owner decision "Exploratory, dev briefs": nothing is confirmatory and no power
target applies. Each contrast is reported as a paired difference with a 95% interval, led by the difference in the share
of acceptable exports; p values are descriptive, with no Holm family and no alpha. A paid block, if the owner funds one,
is planned at 60 to 150 briefs; the 60 floor depends on amendment 005, which is not yet sealed. No figure is decided. See
study400-exploratory-design.md rev b (6f54dedb2) sections 1.2, 1.3 and 12.)"

### 4.2 Section 10, trigger paragraph (old 845; new 850-854)

Old (kept): "The decision to add F2 is recorded with its inputs before the withheld brief set is opened."

Added: "(superseded 2026-12-09, owner decision "Exploratory, dev briefs": there is no withheld brief set. The
research-written brief list is frozen by sha256 before A5 if ready, and in any case before any A5 output is read and
before the paid pilot's first send. The sealed rule gives Release; a paid block runs only if the owner chooses it in the
one decision record, planned, subject to the owner's funding decision. See study400-exploratory-design.md rev b
(6f54dedb2) sections 0 and 7.)"
