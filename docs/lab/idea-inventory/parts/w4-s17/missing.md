# w4-s17 missing and partly-done ideas (redteam-C03..C10.json under docs/lab/paper/evidence/literature/, pin f91f77541)

Almost every idea here repeats one already inventoried from the matching claim file (w4-s03..w4-s08); the dup-of ids are in ideas.tsv. New in this slice: R-IDEA-21707, R-IDEA-21709, R-IDEA-21712, R-IDEA-21740.

## Planning, roles and critics
- R-IDEA-21700 (missing): no checked LLM-only arm (the model writes the notes) to test whether the engines add anything to the LLM plan.
- R-IDEA-21706 (missing): no budget-matched single agent following the same role partition; every matched comparison in the literature favours one agent.
- R-IDEA-21707 (missing): the planning role is a single point of failure; no test plants a plausible wrong fact in the plan and counts how many tracks inherit it.
- R-IDEA-21712 (missing): role prompts are not audited or ablated for persona wording that does not bear on the task.
- R-IDEA-21710 (partly done): no findings-only or vote-of-N arm beside the LLM critic.
- R-IDEA-21711 (partly done): no warning when the critic and the generator use the same model family.
- R-IDEA-21716 (missing): tool-grounding studies have no cells where the tool returns a wrong fact.

## Edits, conflicts and staleness
- R-IDEA-21709 (partly done): parallel role jobs are merged by footprint only (src/orchestration/parallel_roles.cpp:262-295); the semantic merge check runs only on branch merges.
- R-IDEA-21731 (partly done): a proposal whose own track is current but whose harmonic context changed is not flagged.
- R-IDEA-21733 (partly done): the direct commit path still refuses any proposal made before the head moved.
- R-IDEA-21717 (partly done): model edits replace the whole score; there are no typed, range-scoped edit operations for models.
- R-IDEA-21749 (missing): conflict rates of draft-branch promotion onto a moved main are unmeasured.

## Checks, revision loops and claims
- R-IDEA-21705 (missing): no per-engine list of guaranteed (hard) and optimised (soft) rules with soft-violation counts.
- R-IDEA-21718, R-IDEA-21728 (partly done): false-accept, false-reject and coverage rates per check are not reported.
- R-IDEA-21723, R-IDEA-21726 (partly done): repair success and round curves are not split by revising model or constraint family.
- R-IDEA-21725 (partly done): only satisfied brief constraints are re-checked after a local edit; piece-wide invariants are not.
- R-IDEA-21729 (partly done): nothing forbids an LLM judge as a loop's acceptance check.
- R-IDEA-21730 (partly done): held-out measures are not tracked per revision round, so a checked score can rise while quality falls unseen.
- R-IDEA-21720 (partly done): role claims of a fix are not required to cite a measurement.
- R-IDEA-21721, R-IDEA-21722 (partly done): no labeller-agreement study on musical traces, and no resume-from-step for role sessions.

## Persistence, provenance and transfer
- R-IDEA-21734, R-IDEA-21745 (partly done): no failed-fsync, torn-write or power-loss injection on the real NTFS save path.
- R-IDEA-21746 (partly done): no race test with several agents, the CLI and MCP writing at once.
- R-IDEA-21747 (partly done): revisions do not record sampling settings or a weights checksum for the AI step that produced them.
- R-IDEA-21748, R-IDEA-21750 (partly done): restoration over real histories, second-machine transfer and a self-describing archive schema are not tested.

## Export and inspection
- R-IDEA-21740 (partly done): loss counts are not tied to a named diff tool and metric, and agreement with a second method is not reported.
- R-IDEA-21741 (missing): MusicXML export is not checked for type/duration agreement, measure fill or same-voice overlaps.

## Privacy
- R-IDEA-21753, R-IDEA-21756 (missing): the personal and creative content of payloads and role transcripts has not been measured.
