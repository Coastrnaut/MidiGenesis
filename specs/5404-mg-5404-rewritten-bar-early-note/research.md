# Research: MG-5404

Read in the source at 61ca852466 with MG-5403 on top. Nothing was built. Line numbers are those of 61ca852466.

## R1 Where bars are written again

Removing by the start tick: `edit.cpp:662`, `scoped_write.cpp:110`, `motif_develop.cpp:416`, `pipeline.cpp:748`, `transaction.cpp:122`,
`take_comp.cpp:48`, `clipboard.cpp:164`, `stale_proposal.cpp:229`, `ai.cpp:1528`, `verb_reply.cpp:330`, `evolution.cpp:161` and `:191`,
`crossover_catalog.cpp:143`. Checking: `edit.cpp:372` and `:382`, `verbs.cpp:362`, `local_refinement.cpp:24`. All use the same comparison, each
with its own copy.

Not ways in: reading for metrics, reports and displays; `part_proposals.cpp:135` (writes into empty bars, removes nothing);
`selective_merge.cpp` (joins note by note, counts by bar). Corrected 2026-12-31: a merge limited to bars does choose its notes by the start
tick (`:257`, `:771`, `:820`, `:1069`), so it has the fault of this feature. It's a named limit in spec.md, Assumptions.

Added 2026-12-31 after a reading by someone else. These checks came after the program's own repairs and went by the start tick, so a repair of
a bar with an early first note was thrown away: `revision_checks.h:37` (used at `revision_specialist.cpp:200`), `transition_specialist.cpp:479`,
`form_specialist.cpp:949`, `autonomy_loop.cpp:1003`, `revision_arms.cpp:254`, `critique_iteration.cpp:328` (line numbers of aacbcee0fc). Found
beside them: `durable_critique.cpp:133` (exception bars), `revision_arms.cpp:97` (the distance a repair is judged by), `autonomy_loop.cpp:141`
(locked notes of the bars).

A role's task had the same fault, newly with this feature: the offline "Regenerate" and "Vary" remove the early first note of their first bar,
and the scope of the task called that a change outside. The scopes are `result_ingestion.cpp:223`, `contextual_actions.cpp:101`,
`region_instructions.cpp:277`, `revision_request.cpp:476`, `role_schedule.cpp:88` and `approval_inbox.cpp:466`.

The specialists, each read to the end:

| Specialist | Verdict |
|---|---|
| bass, counterpoint, percussion, orchestrator | judged the new line with the kept early first note of the next section in it, and could drop a good line: mended. The orchestrator also counted another part that opens the next section early as playing in this one: mended for a proposal; its report (`analyseOrchestration`) still reads by the start tick |
| harmony | ranks voicings; no check of notes outside: nothing to do |
| rhythm | measures onsets; the note next door can shift a distance a little, nothing is refused as outside: left |
| genre | checks that the other tracks are the same: nothing to do |
| melody | writes a motif; has no such check: nothing to do |

Left out by choice, each with its reason in spec.md, Assumptions: sections deleted, moved or copied; the clipboard's first bar; `PATCH ... CLEAR`;
the fill of a song made from a source; restyling; the notes an instruction lists; the key of equal variants; readings.

- Decision: one header `core/owned_bars.h` for all of them.
- Alternative: change each comparison in place. Rejected: one forgotten place still loses notes.

## R2 The end of the range

- Decision: a range knows for each edge whether the rule holds: the edge is a bar line, and at the end a bar follows.
- Rationale: at the end of the song no bar would own the note, so no rewrite could ever remove it.

## R3 New and kept notes on the same pitch

Today the early first note of the next bar was removed before the new notes came, so they could not meet. Now they can. `replaceRegion`
drops a new note that overlaps a kept one, so bar 1 would lose its last note.

- Decision: the new note ends where the kept one starts; at the first line, a new early note starts on the line instead.
- Alternative: drop as today. Rejected: it moves the loss from bar 2 to bar 1.

## R4 The rule of a stored change

A kept review round is made again from its patch and compared by version hash (`durable_critique.cpp:465-490`, "does not reproduce its
recorded version"). `reopenRejectedRound` (`critique_loop_review.cpp:82`) reads a rejected one. These are the only two readers of stored
patches. Region edits, takes and pastes store the finished song and are never made again.

- Decision: field `early_notes` in `regenerate_phrase` and `replace_motif` (both write bars again through `replaceRegion`), 0 or 1. Absent: 0 for the stored-change reader, 1 for the request reader. An absent
  value is written back as absent, so a stored patch keeps its bytes.
- Alternative: raise `mgl_patch` to 2. Rejected: every old patch file would be refused.
- The patch text of a provider's answer goes through the request reader. The patch help of the four MCP tools names the field (FR-010); no role of the program gets these tools.

## R5 The evolution

A campaign can be stopped and resumed (`campaign.cpp:500`, `staged_campaign.cpp:626`), and stored cells are made again and compared by hash
(`lab_commands.cpp`). The random draws depend on which notes are in the bars, so the rule changes every later step of a run.

- Decision: a rule number in the stored settings of a run; absent means 0. The mutation, the crossover and the refinement check get the same
  number. This is a step of its own (tasks, phase 8).
- As built: the key is `earlyNotes` inside `evolution` of the stored campaign and of the staged campaign, 0 or 1; it is written only when
  set. A file without it is read as "not named". Started in a new folder it gets 1, and 1 is stored. Started in a folder that already
  holds a campaign, it takes what that campaign says. If that names nothing, the run goes by the old rule and its file keeps its bytes.
- An operator of the catalogue sees an early first note of its bars on the line while it works; afterwards the note gets its lead back.
  Quantizing leaves it on the line. New notes are fitted beside the kept ones as in FR-005.
- The recorded lab protocol of the comparison benchmark keeps the old rule. The two lab reports that name their settings now name the rule
  (`early_notes` in `lab critic-ablation` and in `refinement` of `lab critique-loop --mode a1`). A search over the whole song has no edges, so nothing changes.

## R6 Golden values

| Value | Test | Why |
|---|---|---|
| `839487193ebc…` (song hash) | `core.engine_that_played.compose_draft`, A:8,B:2 with 3 rounds | rounds write bars again; it changes with MG-5403 already |
| bars of T038 (chorale A:3,B:5) | `core.engine_that_played` | the A at tick 1918 stays |

May change: `r1-3b32b7f5…` and `r1-9cd04806…` of `core.engine_that_played` (one plan patch each; the first run decides). Expected to stay:
the song hashes with 0 rounds beyond the change of MG-5403, `core.mcp_propose_candidate` (tool descriptions), `draft_review` (old rounds).
Values that depend on the text of a patch (`patch_hash` of a new round) change, because the text names the rule. One test pins such a text, found in gate 39:

| Test | Old value | New value | Why |
|---|---|---|---|
| `core.melody_guards`, search with `guards:false` | `997c5f9045819cb2` | `023c9bb8bf653b42` | the answer holds the patch of each of its two stored candidates; their four `regenerate_phrase` steps now name `early_notes` 1. No note changes: without that field the old value comes back exactly, and it covers the revision (hash of plan and notes) of both candidates and the values of every song tried. With the rule left out in the program (a trial, not kept) the old value came back too. The test checks both values. |

The evolution adds: `evo.evolve_small` in `tests/fixtures/regression/library_v7.txt`, if a step of that run writes at a bar line with an early
note, and with it `evolve_small` `b899306b…` in `tests/regression/benchmarks/perf-baseline-v1.json:68` (the same run). The patch help adds: four lines of `tests/fixtures/mcp/interop/tools.catalog.txt` and four of the tool census. The ten values of
`r7_campaign_identity_check` stay, because the test now starts from a campaign that is stored without a rule.
A new campaign makes other songs than those ten values: it stores and uses rule 1 (case `campaign_new`). The owner is told before the join.
The list line by line, with what must, may and must not change: `closeout/golden-5403-5404.md` (kept outside the repository).
Any other change in the first run is a fault or must be added here with its reason.

## R6a Waiting proposals, candidates and accepting

- A proposal (`ScopedProposal`) lives in memory only. What is stored is a kept candidate (`mg.candidate/2`), and its edited versions are
  checked against its bars. So the number goes into both.
- Found while this was written: the save of an accepted proposal checked its scope by the start tick alone. Bar 2 written again was refused
  with `ws.service.out_of_scope`, because its old early first note starts before bar 2. The declared scope now follows the proposal's rule.
- The number is outside the text of a candidate's id. Otherwise every id in a stored song would change.

## R7 A finding outside this feature

While a new song is made, a repeated section is copied by the start tick after humanizing (`song.cpp:1274` and `:1280`). The copy lacks the
early first note of the section and gets the one of the next section. It is reported to the lead; it would change songs of `generate`.
