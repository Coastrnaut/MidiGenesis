# Status: RP-241 (children RP-336..339)

Outcomes: `docs/lab/paper/findings/RP-241-outcomes.tsv` (43 rows; stays off main).
Rules: `docs/lab/paper/rules/RP-241-constrained-decoding-repair.md` (18 rules, 14 checklist items, 3 prompt lines).

## Outcome counts

| closed | proposed | reopened | owner | total |
|---|---|---|---|---|
| 34 | 6 | 0 | 3 | 43 |

By child: RP-336 7 rows (4 proposed, 3 closed); RP-337 15 rows (3 owner, 12 closed); RP-338 13 rows (2 proposed,
11 closed); RP-339 3 rows (3 closed); dropped by the split 5 rows (5 closed).

## Proposed asks (to engineering)

- A1 (RP-336; rows 3, 4, 9, 17): a core test runs `ai::checkProviderSchema` (src/ai/structured.cpp:300) on
  docs/mgl/mgl-1.schema.json and commits its problem list; it fails if the schema changes without the list.
- A2 (RP-338; rows 5, 6): an offline registered entry runs the critic ablation on the frozen song set with a paired
  exact test of guided minus random improvement at equal proposals (null allowed; no provider).

## Owner questions

- Q1 (RP-337; rows 2, 13, 14; rows 10, 11, 16, 18, 34 point to it): may the approved A1 experiment (one repair turn vs
  validator tool loop, 25 USD cap from the Jan 1 funding) add an equal-budget fresh-resample arm and a verdict-only arm,
  inside its 25 USD cap or with a separate cap you name?

## Per-child verdict and proposed status (for the research lead to record)

| Child | Verdict | Why | Proposed status |
|---|---|---|---|
| RP-336 | partly met | Schema-subset fit checked by static read (MGL schema would be refused); preventable failures counted from records (at most 4, or 7, of 46). No constrained arm was run; low value given that bound. Cost per accepted plan known for X8 only. | pending, waiting on ask A1 |
| RP-337 | open | Offline repair vs resample recorded (E29: 48 by-construction cases, 0 vs 0); mechanical feedback levels recorded (E50). Real-model arms need paid calls. | blocked on owner Q1 |
| RP-338 | partly met | E11 (MG-782) reported: census estimate 0. X7 redesign not done (rule 15). Guided vs random with significance not run. | pending, waiting on ask A2 |
| RP-339 | partly met | 126 constructs and the 46 failed cells are cited with denominator and locator; the diagnostic census (3575 seeded variants, no unregistered codes) is not cited yet. | pending, one paper citation for research (wording in row 38) |

## Answer to the research question

- Constrained decoding: not run. Recorded failures show it could have prevented at most 4 (7) of 46 failed cells
  (manuscript.md:735-745). MGL's schema fails the product's provider-subset rules on a static read.
- Validator-guided repair vs resampling: offline E29 could not separate them (0 of 48 restored by either, all by
  construction; primary not estimable). No real-model comparison exists.
- Feedback content: for a mechanical repairer, hints beat locators by 0.036 [0, 0.107] (E50); fixes added no clear gain.
- Self-critique and LLM critic text: no recorded result. Deterministic critic and checker are validated (E47, E48).
- Random search: a guided campaign did not beat random search on exploit share (E10, null); critic-guided vs random has
  only the synthetic 3-of-8 result, untested.

So no recorded result shows constrained decoding, located repair or self-critique beating post-hoc validation,
resampling or random search at equal cost. None shows the opposite either.

## Analyze findings (read-only step)

0 critical, 3 low: hard rules held as constraints, the push note in T009, the converge step writes FR-013's report.

## Converge report (per child, against its acceptance line)

- RP-336, "provider schema-subset fit checked; a constrained arm on the local model reports prevented failures and cost
  per accepted plan": fit checked by a static read, not by the product check (ask A1 pins it). Prevented failures are
  bounded from records, not from a run. The arm was not run. Cost per accepted plan is known for X8 only. **Partly met.**
- RP-337, "matched-budget arms report regressions per cycle and accepted outcomes for six feedback arms": only offline
  arms exist (E29 repair vs resample, uninformative; E50 information levels). **Open**, waiting on owner Q1.
- RP-338, "X7 redesigned; E11 reported; guided vs random tested with significance": E11 reported (census 0). The
  redesign is written as rule 15 but no study uses it yet. The significance test waits on ask A2. **Partly met.**
- RP-339, "each result cited with its denominator and locator in the paper's MGL section": 2 of 3 cited; the
  diagnostic census needs one sentence (row 38). **Partly met.**

## Last commit

Outcomes and rules last changed in e2168039f (status) and 9dbc069c4 (rules) on research/rp-241, local only (not
pushed, coordinator rule 12-12). This status edit is the commit after ebf4b8ba3.
