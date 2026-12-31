# Research (MG-4736)

## R1: refuse or merge

- Decision: refuse; the caller proposes again.
- Rationale: MG-3757 FR-004 already asks for a refusal of stale proposals, and the description of `base_revision` already says "a change
  prepared against an older one is refused". The transaction is small and the caller has it.
- Alternatives considered: a three-way merge as in `song.merge` (a new capability with conflicts to answer); applying the kept
  transaction to the current song (it would commit music that nobody has seen).

## R2: where to compare

- Decision: in `commitSong`, against the head of the branch, before the request is built.
- Alternative considered: passing the proposal's `baseToken` to the service instead of the caller's. That is refused too, but in the
  service's words ("prepare it again"), and the caller's own revision would no longer be checked.

## R3: every product path that commits a stored whole song

Read on a29f9a7077. The service itself compares only the token it is given (src/workspace/service.cpp, `req.baseToken != current`), so
each caller has to hand over, or compare, the revision its stored song was made on.
(r) = read for this feature by its builder; (s) = from a reading survey only; (o) = added by the outside reader of this specification.

| Path | Who reaches it | Stored base compared? |
|---|---|---|
| src/mcp/workspace.cpp `commitSong` | MCP `workspace.commit_song` | **no: this feature** (r) |
| src/mcp/tools/song_workspace_tools.cpp `proposeScoreOrCandidate` | MCP `song.propose` with a candidate | yes: project token, `base_revision` and head must be equal; goes to a new draft (r) |
| same file, `propose` | MCP `song.propose` with a score | nothing is stored in the server; the caller's `base_revision` must be the head; new draft (r) |
| src/workspace/commands.cpp `change.commit` | `midigenesis_ws command` and the studio's command form | nothing is stored in the server; the caller's token must be the head (r) |
| src/workspace/merge_action.cpp | MCP `song.merge`, `song.promote`; `midigenesis_ws merge`, `promote`; `studio branch merge`, `promote`; `studio proposals accept` | yes: three-way merge from the common version, then the reviewed token (r) |
| src/orchestration/collaborative_mode.cpp `promoteDraft` | Run controls, Promote draft | yes: three-way merge, or main has not moved (r) |
| same file, `stageOnDraft`; src/orchestration/guided_mode.cpp `decideCandidate` | run policy, approval inbox, patch decisions | yes: the candidate's own base token (s) |
| src/orchestration/candidates/candidate_flow.cpp `apply`, `undo` | kept candidates, AI verbs, variations, chart patch | yes: the whole song is compared with the record first (undo r, apply s) |
| src/workspace/workbench_bridge.cpp `acceptStoredCandidate` | composer workbench, composer session | yes: takes the stored token (r) |
| src/gui/composer_session.cpp | composer session, approve | yes: the song is compared with the one the change was prepared on; the stored draft only when its base is the current song (r for the draft, s for the first) |
| src/orchestration/selective_acceptance.cpp `acceptSelection` | Candidate decisions, A/B panel | yes: three-way merge and the preview's token (r) |
| src/workspace/candidate_promotion.cpp, src/workspace/selective_merge.cpp | Promote candidate and merge window | yes: three-way merge and the staged token (r) |
| mainwindow.cpp, panels.cpp, develop_idea_panel.cpp, register_planner_dialog.cpp, energy_candidate_box.cpp, brief_editor.cpp (src/gui); src/orchestration/sentence_song.cpp | selection proposal, variation, develop idea, register plan, energy, brief | yes: stored token or fingerprint (s) |
| src/gui/ai_verb_panel.cpp `applyResult`, create | AI panel, create | yes, before the commit; the commit then reads the head again (r) |
| src/cli/studio/studio_script.cpp | `studio run --atomic` | yes, before the commit; the commit then reads the head again (r) |
| src/orchestration/candidates/candidate_store.cpp `storeEditedCandidate` | approval inbox, edit candidate | **no**, on the candidate's own draft branch only; main is not touched and every edit keeps its own version (r) |
| src/workspace/autosave.cpp; src/gui/document.cpp, put back unsaved edits | autosave, recovery | yes: the token the edits started from; a moved song gets a new branch (s) |
| `restoreVersion`, undo, redo, `studio revision restore` | window and command line | by design: old content put back on purpose, against the current head (r for the script's use, s) |
| `WorkspaceService::promoteCandidate` | keep as alternative | cannot overwrite: a new branch (s) |
| src/workspace/midi_reimport.cpp `reimportMidi` | `midigenesis_ws reimport` | **no**: reads the head itself and commits the whole file, on main by default; asks for no version. Repair: MG-4766, see R4 (o, r) |
| src/workspace/scoped_accept.cpp `acceptScopedProposal`; src/workspace/stale_proposal.cpp `acceptIfDisjoint` | scoped proposals | yes: the proposal's own token, or placed on the head after a check (o) |
| src/orchestration/autonomy/autonomy_loop.cpp | the autonomous loop | yes: its own token, on the loop's branch (o, r) |
| src/cli/studio/studio_auto.cpp | `studio auto revise` | cannot overwrite: a new draft at the version of the start (o) |
| src/workspace/album_store.cpp `addTrack` | album, add track | whole song on the track's own branch; cannot replace main (o) |
| src/orchestration/proposal_review.cpp | proposal review | a note patch, not a whole song; checked again on the head (o) |
| src/workspace/chart_project.cpp `commitChartEdit` | no caller in src/ today, one test | **no**: the whole chart text on a head read inside. Whoever connects it must add the comparison (o, r) |

Read again on main c57c5d7996 on 2026-12-31. The first row is done: MG-4670 compares there. The `reimport` and the `commitChartEdit` rows are
still true (src/cli_ws/ws_cli.cpp:1731 calls `reimportMidi`; `commitChartEdit` still has no caller). Paths that this table did not name:

| Path | Who reaches it | Stored base compared? |
|---|---|---|
| src/arrange/template_alternative.cpp | arrangement template | yes: the preview's token, and it goes to a new branch |
| src/cli/studio/studio_edit.cpp `commitScore`, src/cli/studio/studio_lyric.cpp | `studio edit`, `studio lyric fit` | nothing is stored in between; the caller's `--base-revision` must be the head |
| src/orchestration/sentence_song.cpp, applying the result | the song written from a sentence | yes: main's token of the moment the result was shown (`mainToken`) |
| src/orchestration/coordinator.cpp, staging again after an approval | role proposals | a list of changes, not a whole song; withdrawn when it touches the approved change |
| src/orchestration/candidates/reimport_candidate.cpp `reimportAsCandidate` | no caller in src/ yet (MG-4766) | goes to a new branch at the version the file came from |
| src/gui/ai_new_song_window.cpp, src/mcp/workspace.cpp `createSong` | a new song | there is no earlier version |
| src/workspace/private_present.cpp, src/workspace/reference_licence.cpp | private marks, licence notes | the version is read and changed in the same step |

Not changed here, reported to the lead:

1. AI panel create and `studio run --atomic` compare first and then commit against a head read again; another writer between the two
   reads would be overwritten. Passing the compared token closes it.
2. The sentence song and the brief record main's revision when the result is ready, not when writing begins, so a change of main made
   meanwhile is not mentioned (s).

## R4: an old song sent with a fresh token (research report R274, planted fault K4)

A token says which version the caller saw last, not which version the notes were made from. Two cases:

**The program knows the base, and compares or merges it.** Every path of R3 that stores a proposal, a candidate, a draft or unsaved edits.
Also `chart.patch`: the patch file names `base_revision`, and another head is refused (`chart.patch.stale_base`,
src/orchestration/chart_patch.cpp). After this feature no path of R3 that stores the base commits over main on another one.

**The program can often find the base out.** `midigenesis_ws reimport`: a MIDI file holds no version, but the export record beside it names
one (`originFromManifest`, src/orchestration/candidates/reimport_candidate.cpp). On this branch the route doesn't look: an old file replaces newer notes,
and the older version stays in the history. MG-4766 repairs it: refused without a choice when the file came from an older version, with
the sentence and the code of this feature; the studio's File > Import MIDI asks. A file whose version cannot be found is told as such.

**The program cannot know the base.** The caller sends the whole content, and the content records no version:

| Route | What the caller sends | Effect of old content with a fresh token |
|---|---|---|
| `change.commit` through `midigenesis_ws command` and `studio do` (also previewed by `change.stage`) | complete score as JSON, `base` token | newer notes on that branch are replaced; the older version stays in the history |
| MCP `song.propose` with `score` | complete score as JSON text, `base_revision` token | main is not changed; the draft holds the old notes, and promoting it takes the newer notes out as if the draft had removed them |
| `midigenesis_ws album set --file --base` | complete album as JSON | newer album entries are replaced; the older revision stays in the history |
| `studio plan apply --mgl`, MCP `mgl.compile_candidate` | a complete plan | the song is made again from the plan; `plan apply` asks for `--replace` when that would lose music made otherwise; `compile_candidate` stores a draft |

- Decision: no check for these routes. Comparing the notes and guessing would refuse deliberate deletions, which look the same.
- Follow-up MG-4772 (lead, 2026-12-25; open, not built): an optional argument on these commands names the version the score was made from; another version
  is refused. Writing the version into the score text instead was rejected, because it changes public text and hashes. For `reimport` the same argument is `--origin` of MG-4766.
- MG-4737 shows, before a promotion, which newer notes a draft made from an older score would take out.

**Proposed help text (for the owner; not in the product).** One sentence for the `base` of `change.commit` in docs/cli/README.md, the
`score` of `song.propose` and `album set`:

> The program checks that the version you name is still the current one. It cannot check which version your score was made from: read
> the song again and make the change on that score, or newer notes are replaced. The earlier version stays in the history.
