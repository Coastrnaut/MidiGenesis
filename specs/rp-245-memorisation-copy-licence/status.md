# Status: RP-245 (children RP-372..RP-375)

Date: 2026-12-12 (EST). Branch research/rp-245, local only (not pushed, coordinator rule). Doc-only: 0 builds,
0 product binary runs, 0 paid calls, 0 downloads, 0 ledger edits, holdout never touched. Two read-only counts with
`python -I` over recorded files (E04-r2 cases.json, sources.csv).

## Outcome counts (16 findings)

| Child | closed | proposed | reopened | owner |
|---|---|---|---|---|
| RP-372 | 0 | 1 | 2 | 2 |
| RP-373 | 0 | 0 | 4 | 0 |
| RP-374 | 3 | 0 | 0 | 2 |
| RP-375 | 1 | 0 | 0 | 1 |
| Total | 4 | 1 | 6 | 5 |

Outcomes: docs/lab/paper/findings/RP-245-outcomes.tsv (stays off main).
Rules: docs/lab/paper/rules/RP-245-memorisation-copy-licence.md, 17 rules, 5.9 KB (for main).

## Key finding (E04, recorded run)

E04-r2 (MidiGenesis-out/rc1/offline/E04-r2/E-04/cases.json): the screen flags 670/670 planted cases at score 1.0
in every transform and level, because scripts/experiments/e04/analysis.py:83 screens the planted song against the whole
source song. On unrelated negatives the screen flags 21/334 at threshold 0.35; the motif finder flags 248/334 and the
development detector 193/334. The screen's miss rate on altered copies is therefore still unmeasured. (The evidence is in
the private MidiGenesis-out repo; analyze finding A1.)

## Proposed asks (engineering)

1. RP-372:i41684: in the E04 entry (tools/evidence/entries/e04.cpp, scripts/experiments/e04/analysis.py:83), screen the
   planted song against the motif's source excerpt only; acceptance: a re_rhythm L4 case scores below a transpose L1
   case on dev fixtures, and a whole-song-reference control reproduces 1.0. New id, next cycle.
2. Conditional (only after the owner's yes on question 1): expand MGL THEME/MOTIF into MG-1110's mg.audit.briefs/1
   note lists (the MG-1110 successor named in its spec.md:281-297).

## Owner questions

1. RP-372 memorisation screen: may research screen the regenerated X8 plans' THEME/MOTIF sequences (a new sample; the
   137 originals are lost) against the approved OpenEWLD and Mutopia copies, privately, at 0 USD, as a lower bound?
2. RP-372:i31699: should research run a new 0 USD offline base-rate screen (studio screen, frozen copy) of recorded
   paid-run songs against the repo fixture corpus, under the 12-11 small-experiments amendment?
3. RP-374:i7604: will the owner record the Anthropic terms version per key (2-5) and obtain RP-001 and GM1?
4. RP-374:i40407: will the owner obtain GM1 so the percussion key table can be checked?
5. RP-375:i23704: keep the album palette check as a declared-constraint check (close), or obtain licensed human albums
   for a same-album baseline?

## Proposed status per child (coordinator records it)

| Child | Proposed status | Against the acceptance line |
|---|---|---|
| RP-372 | pending | Not met. The 137 sequences are lost (owner Q1); no screen of model motifs exists; the recorded E04 cannot give a miss rate (ask 1); no operating point. The C19 wording and the P1 wording are reopened. |
| RP-373 | pending | Not met. None of the four fixture kinds is in q9-cases-v3; the p = L-1 gap is confirmed by a worked case. The files are hash-locked by design v7.1, so a new Q9 version needs a research lead ruling. |
| RP-374 | pending | Not met. 355 of 715 licence cells are empty with no reason; the corpus fingerprints are deferred under the owner's timing rule; the GM1 check needs the document (owner Q3, Q4). |
| RP-375 | pending | Part met: no reference set is used for bands (0 bands), so no audit is due. Not met: the album palette check has no baseline (owner Q5). |

## Checks (quickstart)

1. 16 outcome lines. 2. Values only closed/proposed/reopened/owner. 3. 0 empty evidence cells. 4. 17 rules, 5,886
bytes. 5. E04 counts above re-counted under research.md D2. 6. All four children have a proposed status.

## Converge

Pass 1 appended T017-T018 (two partial record gaps), both done; pass 2 found no remaining gap.

## Last commit

The commit that adds this line is the last; its sha is given in the final report (the sha of a commit cannot be
written into that same commit). Previous commit: 80f185937.
