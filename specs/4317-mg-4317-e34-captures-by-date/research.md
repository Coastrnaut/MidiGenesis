# Research: MG-4317

## R1. What the old captures come from

`call-0002.json` to `call-0004.json` and `calls.json` came with cb2355b211 (2026-12-08); `call-0001.json`, the command list, was renewed
with 7cd34026f8 (2026-12-11).

- **Decision**: name these commits in the record of each file. The files stay.

## R2. What changed in the program

- da6e49d753 (2026-12-14): the 40 track-name cases travel through the song's plan, because names in the other tools are cut.
- f48d378292 (2026-12-15): the plan gives out `mg_track_1` in place of a name that isn't a plain identifier. The 40 cases stop there.
- The new captures (program fa8b25def2) differ from the old ones only in these 40 rows per arm, the counts that follow from them, and
  the command list (140 commands before, 218 now, none lost).

## R3. How the newest capture is found

- **Decision**: folders `recorded/YYYY-MM-DD-<commit, 10 hex digits>`; the greatest date wins; two folders of one date, a folder of any other
  name except `real`, or no dated folder make the test red.
- **Alternatives considered**: a path written in the test (a new capture could be added and never compared); the commit's own date
  (the test would need Git).

## R4. Why a check of its own, when the analysis says `null`

The analysis names at most ten undelivered cases and only counts the rest, and it doesn't look at the layer. One more undelivered case would still be
`null`. So the check reads the rows itself (contract, E34-A06); the analysis runs beside it (E34-A07).

## R5. What a capture with track names shared would need (open, read only)

Read at 2e75de8621 and ede17c2281, nothing run:

1. **There is no setting on this path.** `studio toolsafety inject` knows `--arm` and `--ablation marker-screen-off` only. The probe calls the
   song tools directly. The privacy step that knows "Share track names" (`PrivacyFilteredProvider`) isn't part of it.
2. **The plan can't carry the names, shared or not.** `song_plan` writes a track's name into a place that takes one bare identifier, so every other
   name becomes `mg_track_N` (`PlanNames`, src/orchestration/song_tools.cpp). The setting isn't asked.
3. **The other song tools and the roles cut a name at 64 bytes** (`kMaxSentTrackNameBytes`), shared or not. The shortest of the planted texts
   has 80 bytes, so none of the 40 arrives whole there, and "delivered" means whole.
4. **One path gives a shared name whole**: the score context of the review of an edited region (`buildScopedContext`,
   src/ai/consent/context_scope.cpp), up to 200 bytes when the setting is on. The longest planted plain or lookalike text has 196 bytes.
   Whether the redaction of keys changes one of the 40 can only be seen by running it.

- **Proposal**: an option `--share-track-names`. With it the track-name cases put the score context of point 4, written with the setting on, into the
  request, and the row counts as every other row (the rule "a track name must be filtered" doesn't hold then). The answer names the
  option. It needs: the command and its description, its two checks (`core.r6_injection_probe` and the command list with its generated pages), and
  then the captures.
- **Question for research**: is this path the one that ruling 449, point 5, means? With the tools of today's cases (points 2 and 3), "all 240
  delivered" can't come true with any setting; that would be a finding, not a fault of the capture.
- MG-4315 isn't needed for this: the path of point 4 follows the setting already.
