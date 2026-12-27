# Money Checklist: MG-4538

**Purpose**: requirements quality for approval, cap, consent and sending
**Created**: 2026-12-25
**Note**: `[x]` means that the requirement text meets the item. Evaluated by the building agent before analyze (project rule).

## Completeness

- [x] CHK001 Is it stated which mode, provider, model, share and command a fitting record has? [Completeness, Spec FR-001]
- [x] CHK002 Is it stated what happens to every option that is accepted but not read? [Completeness, Spec FR-007]
- [x] CHK003 Are all commands that can contact Claude covered? [Coverage, Plan Design table]
- [x] CHK004 Is the second (local) model of the run covered by a rule? [Completeness, Spec FR-004]

## Clarity

- [x] CHK005 Is "before anything is touched" listed as share, key and campaign files? [Clarity, Spec FR-001]
- [x] CHK006 Is the meaning of "denied" given for both lanes and for the offline finish? [Clarity, Spec FR-003]
- [x] CHK007 Is the exit code stated for usage errors, consent and approval? [Clarity, Contract]

## Consistency

- [x] CHK008 Do consent, approval and giving up a held request not contradict each other? [Consistency, Spec FR-003, FR-006]
- [x] CHK009 Is the cap rule the same with and without `--cap`? [Consistency, Spec FR-002]

## Edge cases

- [x] CHK010 Are a missing campaign, a resumed campaign and a misspelled provider addressed? [Edge Case, Spec Edge Cases, FR-008]
- [x] CHK011 Is it stated that no real run and no real key is part of the check? [Assumption, Spec FR-009]
- [x] CHK012 Can each success criterion be counted? [Measurability, Spec SC-001..SC-004]
- [x] CHK013 Is it stated which program a practice run may start, and that a dry run starts none? [Completeness, Spec FR-013]
- [x] CHK014 Does the approval for `resolve` follow the option that acts, with its default named? [Consistency, Spec FR-011]
- [x] CHK015 Is the smoke tool's approval stated with command, model, share and least cap? [Clarity, Spec FR-014]
