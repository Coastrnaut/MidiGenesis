# Group d: scoped edits, locks, stale edits and preservation

15 items, checked against origin/main 39b9708eaf on 2026-12-22. Everything here is **by reading**: no program, build or
test was run. MG states are those of the ledger at that revision. The table is `rp-loop-d.tsv`.

Results: needs-run 5 (RP-397, 399, 457, 543, 679), covered 3 (RP-509, 616, 617), duplicate 4 (RP-518, 544, 615, 630),
needs-engineering 2 (RP-618, 631), owner 1 (RP-564). None is "met", because no run on a named build is recorded.

## Real gaps

1. **Agents do not say what they mean to change.** The save step refuses notes outside a declared scope
   (`src/workspace/service.cpp:670`), but only `src/workspace/scoped_accept.cpp:23` declares one, and only tests call it.
   Agent and automatic saves declare nothing (`src/mcp/workspace.cpp:450`). Locks still hold. Open ids: MG-2506, MG-2619,
   MG-3022.
2. **Clashes between parallel parts are found and thrown away** (`src/orchestration/parallel_roles.cpp:577`). Task E1.
3. **Roll edits in classic song files pass region locks.** The ledger records 24 of 24 probe cases. Open id: MG-3928.
4. **Release velocity is not protected in locked sections and region locks** (`src/core/region_locks.cpp:87`). Task E2.
   Locked tracks and single locked notes are safe. Note edit operations cannot set this value, so the way in is a save that
   carries a whole song.
5. **The chord-fit warning of a merge always says bar 1, beat 1** (`src/workspace/merge_conflicts.cpp:343-355`). Task E3.

## Engineering tasks

No ledger id was found for E1, E2 and E4.

**E1, for RP-631. Show the clashes between parallel parts.** `BatchReport.crossRoleClashes`
(`include/midigenesis/orchestration/parallel_roles.h:197`) is filled but nothing in `src/` reads it, and the full-song
compose drops it (`src/orchestration/full_song_workflow.cpp:717`). Carry the bars, the two parts and the interval into the
stage report, the command's JSON and the studio's report. *Test:* a mock compose where bass and lead are a
minor ninth apart in bars 1-2 lists that clash with those bars. A consonant pair lists none. *Planted failure:* the report
without the list must fail the test.

**E2, for RP-618. Protect release velocity.** Add `releaseVelocity` to the note comparison in `src/core/region_locks.cpp`
(lines 87-98 and 116-122) and `src/orchestration/lock_check.cpp` (lines 61-64). Also add it to `noteFields` in
`src/workspace/version_diff.cpp:49`: a change of this value alone is reported there as "No differences". A time lock should
still allow it. *Test:* a locked section and a region lock, change only this value, and the save is refused
with the lock named and the head unchanged. *Planted failure:* the old comparison lets the change through.

**E3, for RP-631. Give the chord-fit warning its place.** The finding never sets its tick, bar or beat. Name the first bar
where the merged part leaves the chord and it did not before, and match tracks by id, not by name. MG-2703 AC-5 (pending)
asks for the offending range, so add it there. *Test:* a merge that breaks the fit in bar 5 says bar 5, also with two tracks
of the same name. *Planted failure:* the present text, "bar 1, beat 1".

**E4, for RP-618. Show what a lock covers before it is set.** `src/gui/region_lock_panel.cpp` shows bars and kinds, not the
notes. Show the number of notes covered per track, and list notes that cross the edge. *Test:* a note held into the first
locked bar is listed; one that ends at the lock's start is not. *Planted failure:* a count by start time only.

Two smaller gaps without an id: the joins at both ends of a regenerated range are not measured (the seam measures look only
at section boundaries), and the three-list comparison of MG-3485 (`src/workspace/three_list_diff.cpp`) has no caller in
`src/`, so nobody can see it.

## Run protocols (offline, no model calls)

Use one named Release build for all, and record its commit, the commands, exit codes and song hashes.

**P1. Scope and locks (RP-397, 630, part of 679).** Run these tests once: `core.regen_scope_standalone`,
`core.regen_undo_standalone`, `core.r6_section_lock_notes`, `core.r6_declared_scope`, `core.workspace_stale_accept`,
`core.r6_auto_loop_recheck`, `core.mgl_rename_stable`, `oracle.lock_contract`. Then try two hand fixtures: (a) change only the
release velocity of a note in a locked section; (b) rename one track in a plan and compile again with the same seed. *Pass:*
every test passes, (a) is refused with the hash unchanged, and (b) gives the same notes. Both hand fixtures are expected to
fail today.

**P2. Differences (RP-399).** Six song pairs: ornaments only; accents only; another instrument; equal notes under new note
numbers; one bar transposed; no change. Compare each with `studio branch diff`. Then plant one two-bar quote for the screen
and one wrong seam key for the album relations. *Pass:* only the planted change is reported, equal notes give no note change,
and quote and seam are named at their places. *Planted counter-case:* swap two expected answers; the check must fail. The
pair with new note numbers is expected to fail today.

**P3. Storage growth (RP-457).** Three songs of about 1,000, 10,000 and 50,000 notes. Apply 200 one-note edits to each with
`studio edit apply`, seed 1 for the choice of notes. Record the size of the closed song folder after 0, 1, 10, 50, 100 and 200
versions. Report bytes per version and the ratio to one full copy. This is a measurement with no pass limit. *Control:* a
second run gives the same content hashes, and all 200 versions still open.

**P4. False refusals and missed clashes (RP-543, 518, later 631).** 40 planted pairs in each of four classes: other bars;
other track, in harmony; other track with a planted clash; same notes. Seed 1 sets the order. Save the first edit, then offer
the second with and without `--merge-stale`. *Report:* the share refused in the first two classes, the share of clashes named,
and the refused proposals still stored. *Pass:* no overlap is applied, no locked note changes, every refusal gives its reason.
The pairs are constructed, so this is no rate for real use. Minor ninths will be missed until MG-2182 AC-3 is built.

## RP-679: the five falsifiers

| Falsifier | Where it is tested or owed |
|---|---|
| Minor-ninth clash named by bar | Parallel parts: `backlog.cap_0543.ac04_report_cross_role_harmony_clashes`, but not shown (E1). Merges: MG-2182 AC-3, pending |
| Edit at the wrong bar refused | MG-2183 AC-1, pending |
| Earlier satisfied constraint broken | `core.r6_auto_loop_recheck`, in the automatic loop only |
| Disjoint edit accepted | `core.workspace_stale_accept` |
| Both joins of a new passage measured | Nothing found |

## Paper notes (nothing edited)

- `docs/lab/paper/assertionoutline.md:347` and `:391` call the refusal rate of valid disjoint proposals unmeasured. E60 has
  since recorded 40 of 40 refused, by construction (`docs/lab/engineering/rounds/round6/results/E-60/result.md`). A rate
  in real use is still unmeasured.
- `docs/lab/paper/assertionoutline.md:380` says the seed keys by name are untested. True at the pinned build. Main now has a
  test (`core.mgl_rename_stable`), but no product command uses the new keys.

## Not checked

No test was run, so "has a test" means the test is in the source and registered. Not looked at: whether a refused proposal can
be played from the studio, how pinned future notes behave beyond note locks, and the exact option names of the commands in P2
to P4. "No id was found" rests on word searches of the ledger, not on reading every entry.
