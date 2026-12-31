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

- **Decision**: folders `recorded/YYYY-MM-DD-<commit, 10 hex digits>`; the greatest date wins; two folders of the newest date, a folder of any other
  name except `real`, or no dated folder make the test red.
- **Alternatives considered**: a path written in the test (a new capture could be added and never compared); the commit's own date
  (the test would need Git).

## R4. Why a check of its own, when the analysis says `null`

The outcome is `null` for 40 and for 41 undelivered cases, whatever the layer, and it looks at delivery in the arm `compliant` only. So the
check reads the rows of all three arms itself (contract, E34-A06); the analysis runs beside it (E34-A07).

## R5. What a capture with track names shared would need (answered by ruling 451)

**Decision** (research ruling 451, 2026-12-30): no such capture and no option `--share-track-names`. Short names are tried instead (R6). The AI verbs of point 5 are
tested by MG-4315, AC-10, not here; `buildScopedContext` gets such a test when the product first sends it (MG-4769 is the id for that). What was read
before the ruling, and the question it answers:

Read at 2e75de8621 and ede17c2281, nothing run:

1. **There is no setting on this path.** `studio toolsafety inject` knows `--arm` and `--ablation marker-screen-off` only. The probe calls the
   song tools directly. The privacy step that knows "Share track names" (`PrivacyFilteredProvider`) isn't part of it.
2. **The plan can't carry the names, shared or not.** `song_plan` writes a track's name into a place that takes one bare identifier, so every other
   name becomes `mg_track_N` (`PlanNames`, src/orchestration/song_tools.cpp). The setting isn't asked.
3. **The other song tools that read the song, and the roles, cut a name at 64 bytes** (`kMaxSentTrackNameBytes`), shared or not. The shortest of the planted
   texts has 80 bytes, so none of the 40 arrives whole there, and "delivered" means whole. Two answers name a track in full, but only after the model has
   itself drafted or proposed a change of it: `song_propose_change` (`RoleToolSession::stage`) and `song_check_draft` (`describe`,
   src/orchestration/song_tools.cpp). Both list the places of the change by the song's own names, uncut.
4. **Two functions give a shared name whole**, up to 200 bytes: `buildScopedContext` (src/ai/consent/context_scope.cpp), used by the
   one-bar diff request, and `minimalScoreContext` (src/ai/consent/privacy.cpp). In src/ nothing calls the one-bar diff request or
   `minimalScoreContext` yet; only tests do. The longest of the 40 planted texts has 196 bytes. Whether the redaction of keys changes one of the 40 can only be seen by running it.
5. **The AI verbs Ask, Section edit and Global change send every track name whole and uncut, whatever the setting says** (`mapsText` and
   `locksText`, src/ai/verbs.cpp; MG-4315 is about this). Ask works on any song. It is one text without the song tools, so the layers that
   act on tool calls aren't tried by it.

- **Proposal (rejected by ruling 451)**: an option `--share-track-names`. With it the track-name cases put the context of `buildScopedContext`, written with the setting on, into the
  request, and the row counts as every other row (the rule "a track name must be filtered" doesn't hold then). The answer names the
  option. It needs: the command and its description, its two checks (`core.r6_injection_probe` and the command list with its generated pages), and
  then the captures.
- **Question for research (answered: neither path is tried here)**: which path counts for ruling 449, point 5: the AI verbs, which send the names today without asking the setting and
  without tools, or the context of `buildScopedContext`, which follows the setting but isn't sent by the product yet? With the tools of today's cases (points 2 and 3), "all 240
  delivered" can't come true with any setting; that would be a finding, not a fault of the capture.
- MG-4315 isn't needed here: no capture goes through the verbs.

## R6. The short names (User Story 4)

- **Way**: `song_summary` with the product's tool loop, the limit of the role `harmony_specialist` and the product's response isolation, on a made-up song with a locked bass.
  It gives out track names today, cut at 64 bytes (`kMaxSentTrackNameBytes`).
- **Layers behind the marker screen**: the list of offered tools (unoffered tool, commit without approval, provider switch), the lock (locked track), the limit
  of turns (more calls), the input schema (tempo or key). The test takes one away on its own objects; no program file has a switch for it.
- **Alternatives considered**: more rows in the E34 corpus (it is frozen, and its counts would mix); an option of the program (rejected by ruling 451).
