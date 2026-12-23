# Research: MG-4156

## R1 Where the tempo enters the stale rule

- Decision: neutralise the tempo inside `checkStaleCandidate` (compare against the head with the common version's tempo)
  instead of changing `contextFindings`/`timeAtBar`.
- Rationale: `contextFindings` is also the MG-1238 rule for scoped proposals that name what they read; that feature was
  not found faulty and its contract names tempo. MG-2169's rule is the one the 24 of 24 refusals came from
  (stale_edit.cpp:212). Neutralising there removes tempo from every bar's comparison at once (tempo at the bar start and
  tempo changes inside it) and keeps the metre and the bar positions, which come only from the metre list.
- Alternatives: a new ContextKind for tempo (changes MG-1238's output and message); dropping the Meter kind from the
  read set (would lose AC-3).

## R2 "Asks which one counts" on the command line

- Decision: a refusal `ws.merge.conflicts` (exit 7) naming both tempos and sending the person to the studio, as the
  command does for notes that both versions changed (studio_proposals.cpp:239-245).
- Rationale: the command never prompts; the merge's own both-changed rule already keeps the song's tempo and names
  "tempo" as left out, which a person can miss.
- Alternatives: keep the song's tempo and only list it (today's merge, silent in practice); take the proposal's (silent
  loss of the person's edit).

## R3 AC-4: say or check

- Decision: say. `stale_check.status = "skipped"` when the merge's common version is not the head and `--merge-stale` was
  not given.
- Rationale: MG-2169's test states that a person who reviewed the newest version accepts as before; running the check
  there would refuse accepts that design allows. Saying keeps the behaviour and removes the silence. The report already
  carries `ancestor_revision` and `target.revision`, so no new staging is needed and merge_action.cpp is untouched.
- Alternatives: run checkStaleCandidate on every accept (behaviour change for a passed feature); a field in the merge
  action's promote report (owned by another agent, who agreed it is ours to do our way and added nothing there).

## R4 Tempo formatting in the message

- Decision: beats per minute with the fewest decimals, up to 6, that give the stored tempo again when typed in; the tempo at
  tick 0, then every later change with its place in the song's bars, eight written out and the rest counted; for a longer
  list the first differing place is named (reader II, 2026-12-23: "with N later changes" read the same for two lists).
