# Missing and partly done ideas: part w3-s07

Pin: f91f77541. Source folder: docs/lab/research-review-audit/agents-1210b/ (b37 to b56, b4 and b5).

## Workflow: generate

- R-IDEA-10700 (partly done): the tools-off role option exists only on an unmerged reserve branch. It needs a ledger
  id, tests and a merge to main.
- R-IDEA-10706 (missing): E11 pools come from engine seeds of one plan. Any reuse needs pools from independent plans.
- R-IDEA-10729 (missing): no stated or tested route rule says that a window which fails all its repairs is skipped and
  the song goes on. Without that rule, one hard window can end the whole song.
- R-IDEA-10730 (missing): the tool route does not cap tool calls per turn. Nothing sets parallel tool use off.
- R-IDEA-10732 (partly done): brief and seed input is ledgered (MG-1133). Building every request phrase from brief
  values, with no fixed reference literals (FS-B+), has no id.

## Workflow: edit

- R-IDEA-10731 (missing): no record says whether the final answer equals the last checked draft. A musician cannot
  tell whether the kept song is the checked version.

## Workflow: recover

- R-IDEA-10701 (missing): aisong result.json has no exit code, validator verdict or lock-violation list. The rc has
  to be rebuilt from driver logs.
- R-IDEA-10704 (partly done): "one folder per attempt" is only a lane rule. Rank and other offline steps can still
  overwrite an earlier attempt.
- R-IDEA-10725 (missing): the bench writes no record for a refusal before send. It also keeps .mgl files from failed
  plans without a flag, so rank pools can take them in.
- R-IDEA-10734 (partly done): error classes are ledgered (MG-1149). The timeout bound that separates provider-side
  from model-side stops, the rerun-once rule and the per-arm report are not.
- R-IDEA-10738 (missing): only one cumulative song index exists. No per-block copy is kept at block end.
- R-IDEA-10742 (partly done): the analysis-only rerun of E44 on its recorded calls is approved but has not run.

## Workflow: hear

- R-IDEA-10718 (missing): the source register has no libebur128 entry, and BS.1770-5 is not upgraded to full text.

## Workflow: export

- R-IDEA-10720 (missing): CLAUDE.md has no words for a REAPER Lua scripting exception. DAW automation work cannot
  start under the C++-only tooling rule until it does.

## Workflow: other

- R-IDEA-10702 (missing): paid-lane drivers live outside git (MidiGenesis-tmp) with no pinned hash. A run cannot be
  repeated with a proven driver.
- R-IDEA-10703 (partly done): the method-minimum guard works only at analysis time. There is no pre-seal check that
  primary commands exist, that arms differ, or that known faults are listed.
- R-IDEA-10705 (missing): E04's corpus source is not named in the regen list, so its third source stays not
  estimable.
- R-IDEA-10707 (missing): reuse needs corpora and pairs that earlier analysis and product tests never saw.
- R-IDEA-10722 (partly done): the literature scope decision is open until X06.
- R-IDEA-10723 (partly done): the docs-merge decisions (named-commit rule for pinned protocols, the 167 hand-off
  files) are open.
- R-IDEA-10724 (partly done): the pre-result manuscript patches are applied. The CS-12 row and the post-result fills
  are not.
- R-IDEA-10733 (missing): there is no public timestamped posting of the protocol hash and no named independent
  reviewer. Both wait on owner decision 2.
- R-IDEA-10735 (missing): no check shows that each guard band can be reached on mock songs of the study form, and
  there is no blind fallback picker.
- R-IDEA-10736 (partly done): the follow-up study draft and its red team exist. The draft is not frozen: owner
  decisions and four engineering confirmations are open.
