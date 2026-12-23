# Feature Specification: MG-3299 Seven asks the full review kept near MG-1076

**Feature Branch**: `spec/mg-3299-review` (spec ahead; built later)
**Created**: 2026-12-23
**Status**: Draft
**Input**: Ledger MG-3299 (wrong-target asks near MG-1076, predecessor MG-1076 pass), seven ACs. None of the source units (RR06-0006, RR06-0009, CX015-0269, CX013-0076, CX012-0132, CX013-0186, CX015-0270) is in the repository; the ledger's AC text is the only source, and every reading below is ours (reversible defaults, named per AC).

## What is there at 5a4c65af3e (refute first)

| AC | Ask | Found | Status |
|----|-----|-------|--------|
| AC-1 | shortcut uniqueness and a key that lists the shortcuts | MG-527 conflict analysis (src/gui/keymap.h), test `defaultMapHasNoConflictsAndKnownFixes` (tests/gui/test_keyboard_action_map.cpp:150); MG-538 keyboard reference on F1 (src/gui/mainwindow.cpp:1238-1239), tests `referenceTableMatchesLiveMap` and `studio2TableMatchesLiveMap` (463-465) | **Met elsewhere**: only a ledger test name is missing |
| AC-2 | resize a panel by keyboard | no `resizeDocks` and no panel-size command in src/gui | **Open** |
| AC-3 | another front end uses the saved key without a second entry | MG-872: `midigenesis_ws studio keys` reads the same Credential Manager vault, targets and blob as the studio's MG-871 vault (src/cli_ws/studio_host.cpp:9-10, 185-272); no test saves a key in the studio and reads it from the CLI | **Partly met**: the shared store exists, the cross-front-end proof is missing |
| AC-4 | non-colour cues still tell tracks apart at 13 tracks | `trackStyle` (src/pianoroll/palette.cpp:185-190) takes colour = id mod 12 and pattern = (id div 12) mod 4 from the stable track id; MG-532 tests the cue states, not 13 tracks | **Open**: two tracks whose ids differ by 48 get the same colour and the same pattern |
| AC-5 | quantising note ends keeps the overlaps the player meant | the record quantise (src/midi/recording.cpp:87-98) moves starts only and keeps lengths, so it can make or remove overlaps; there is no end quantise | **Open** |
| AC-6 | the shown head equals the stored identity and the audition source | the project header shows the stored revision (test `committedEditsShowStoredRevision`, tests/gui/test_project_header.cpp:144); no test ties it to what Play or an audition plays | **Partly met** |
| AC-7 | one call returns an outcome per seed, with errors per seed | `studio analyze --seeds` / `studio metrics --seeds` (src/cli/studio/studio_album_export.cpp:544-651) call `seedVariance`, which "never" returns a partial result (include/midigenesis/analysis/registry_report.h:76-78): one failing seed fails the whole call | **Open** |

## Clarifications

### Session 2026-12-23

- Q: AC-1 is met by MG-527 and MG-538; what does MG-3299 add? → A: Ledger names only: `backlog.mg3299.ac01_shortcuts_unique` and `backlog.mg3299.ac01_shortcuts_listed` run the existing tests unchanged. No product change.
- Q: AC-2, which keyboard way? → A: Our reading: four View-menu commands, "Panel &wider", "Panel &narrower", "Panel &taller", "Panel &shorter", act on the dock panel that holds the keyboard focus, by 40 logical pixels per press, within the panel's minimum and maximum sizes. No default key (every Ctrl+Alt+Shift+arrow is taken by the piano roll, MG-1560); the commands are reached by the menu access keys and can be given keys in Tools > Keyboard shortcuts (MG-527). With no focused dock panel, or a floating one, the command says so in the status bar and changes nothing. The new size is kept with the window layout as other dock sizes are.
- Q: AC-3, which other front end and which proof? → A: Our reading: the command line (`midigenesis_ws studio keys list`). A synthetic key saved through the studio's key dialog into the isolated test ring (MIDIGENESIS_KEYRING_TEST_PREFIX) is listed by the command line by its label with no second entry and no key text in any output. Nothing is sent; no provider is called.
- Q: AC-4, what must hold at 13 tracks? → A: In any song of up to 48 tracks, no two tracks share both colour and pattern, and every track shows its number label. Colours stay as today (id mod 12); the pattern becomes the count of earlier tracks in the song (song order) with the same colour, mod 4. For tracks with ids 0..47 in order this gives today's patterns, so existing renders of such songs do not change.
- Q: AC-5, what is an intended overlap, and where is the end quantise? → A: Our reading: a new "Quantize ends" option of the record take's quantize preview (off by default). A note whose raw end is later than the raw start of the next note on the same track (any pitch) overlaps on purpose: after quantising, its end stays later than that note's quantised start. A note whose raw end is at or before the next raw start must not end after the next quantised start. Every quantised length is at least one tick. With the option off, nothing changes from today.
- Q: AC-5, which grid and strength do the ends use? → A: The same grid and strength the person chose for the starts; an end moves toward its nearest grid line by that strength, then the overlap rule is applied.
- Q: AC-6, which audition source? → A: Our reading: after a committed edit, the header's revision, the workspace's stored head and the revision that Transport > Play plays are the same token. While a candidate is auditioned, the header adds "auditioning candidate <short hash> on <base revision>" and the played notes are the candidate's.
- Q: AC-7, how are per-seed errors returned and what is the exit? → A: `studio analyze --seeds` and `studio metrics --seeds` return one row per seed in `realisations`: `{seed, score_hash}` or `{seed, error:{code, message}}`. Statistics use the seeds that realised; `failed` names how many did not and appears only when it is not zero, so a run where every seed realises prints the same bytes as today (the MG-667 goldens stay). Exit 0 when at least one seed realised; when none did, the call fails as today with the first seed's error. A seed list of one is unchanged.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Resize a panel without a mouse (Priority: P1, AC-2)

**Independent Test**: studio offscreen: focus the Tracks panel, trigger "Panel wider" through View by keyboard, and read the dock width.

1. **Given** the Tracks panel docked at the left with the focus in it, **When** the person presses Alt+V then the access key of "Panel wider", **Then** the panel is 40 pixels wider (or at its maximum) and the focus stays where it was.
2. **Given** the focus in no dock panel, **When** "Panel wider" is used, **Then** the status bar says "No docked panel has the focus" and no size changes.
3. **Given** a planted copy whose command does nothing, **Then** scenario 1 fails.

### User Story 2 - Tracks stay apart without colour at 13 tracks (Priority: P1, AC-4)

1. **Given** a song of 13 tracks with ids 0..12, **Then** tracks 0 and 12 share a colour and differ in pattern, and all 13 number labels are drawn.
2. **Given** a song of 13 tracks whose ids are 0, 48 and eleven others, **Then** tracks 0 and 48 share a colour and differ in pattern (today they share both).
3. **Given** a planted copy that styles by id only (today's rule), **Then** scenario 2 fails.

### User Story 3 - Quantise a take's ends and keep its legato (Priority: P2, AC-5)

1. **Given** a take of two notes where the first is held 30 ticks past the start of the second, **When** it is kept quantised with ends on, **Then** the first still ends after the second's quantised start.
2. **Given** a take where the first note ends 20 ticks before the second, **Then** after quantising it does not end after the second's quantised start.
3. **Given** ends off, **Then** the kept notes equal today's quantised take byte for byte.
4. **Given** a planted copy that snaps every end to the nearest grid line, **Then** scenario 1 or 2 fails.

### User Story 4 - One call, a result per seed (Priority: P2, AC-7)

1. **Given** `studio analyze --seeds 1,2,3` where seed 2 cannot be realised (planted realiser in the test), **Then** the call exits 0, `realisations` has three rows in seed order, row 2 carries its error code and message, the statistics use seeds 1 and 3, and `failed` is 1.
2. **Given** every seed failing, **Then** the call fails as today with seed 1's error.
3. **Given** a planted copy that drops failed rows, **Then** scenario 1 fails.

### User Story 5 - The shown head is what is stored and played (Priority: P3, AC-6)

1. **Given** a committed edit, **Then** the header's revision, the stored head and the revision Play reads are one token.
2. **Given** a candidate auditioned from the candidate browser, **Then** the header names the candidate and its base revision, and the notes played are the candidate's; when the audition stops, the header shows the head again.

### User Story 6 - The saved key works in the command line (Priority: P3, AC-3)

1. **Given** a synthetic key saved through the studio's key dialog into the test ring, **When** `midigenesis_ws studio keys list` runs with the same test prefix, **Then** it lists the key's label without asking for the key, and no output holds the key text.
2. **Given** a planted copy where the command line uses a different ring prefix, **Then** scenario 1 fails.

### Edge Cases

- AC-2: a panel already at its maximum or minimum is not changed and the status bar says so; tabbed dock panels resize their dock area.
- AC-4: more than 48 tracks: patterns repeat after four tracks of one colour; the number label still tells them apart.
- AC-5: a take of one note; notes on the same start; a quantised start that moves past the next note's start.
- AC-7: a duplicate or zero seed is still refused as today (`studio.usage.seeds`).

## Requirements *(mandatory)*

- **FR-001 (AC-1)**: Two ledger test names MUST run the existing MG-527 and MG-538 tests unchanged.
- **FR-002 (AC-2)**: The View menu MUST offer the four panel-size commands of the Clarifications, keyboard-reachable, with the stated refusals.
- **FR-003 (AC-3)**: A key saved by the studio MUST be listed by the command line from the same store with no second entry and no key text in any output.
- **FR-004 (AC-4)**: No two tracks of a song of up to 48 tracks MAY share both colour and pattern; colours and the patterns of tracks with ids 0..47 in order stay as today.
- **FR-005 (AC-5)**: The record take's quantize MUST offer "Quantize ends" (off by default) with the overlap rule of the Clarifications.
- **FR-006 (AC-6)**: The header's revision, the stored head and the Play source MUST be one token after a commit; an audition MUST be named in the header.
- **FR-007 (AC-7)**: `studio analyze --seeds` and `studio metrics --seeds` MUST return a row per seed with its own error and statistics over the realised seeds, with the exit rule of the Clarifications.
- **FR-008**: Each AC MUST have a test on the user's way (studio offscreen, or the command line) that fails on its planted copy; plants live in the tests only.

### Key Entities

- **Seed outcome** (AC-7): one per listed seed, in seed order: the seed and either its score hash or its error (code, message).
- **Track style** (AC-4): a track's colour, pattern and number label; colour from the track id, pattern from the same-colour order in the song.
- **Take quantize options** (AC-5): grid, strength and the new "Quantize ends" choice; a preview option, never stored.

## Success Criteria *(mandatory)*

- **SC-001**: 7 of 7 ACs map to a named test; AC-1's two names pass with no product change.
- **SC-002**: each of the six planted copies (AC-2, 3, 4, 5, 6, 7) is caught; AC-1's existing tests carry their own negative control (`conflictKindsAreDetected`).
- **SC-003**: existing tests of MG-527, MG-532, MG-538, MG-691 (analyze and metrics) and MG-872 pass unchanged except where FR-007 adds the per-seed rows.

## Assumptions

- Every reading is ours and reversible; the lead may rule another. CX015-0270 may have meant another call (for example variant jobs); only FR-007's command and test change then.
- The AC-7 change alters the `seedVariance` promise "never a partial result" and the analyze/metrics JSON; it is a changed public contract under this MG id.
- No provider, no network, no holdout path, no Music folder, no real credentials (synthetic keys in the isolated test ring only). Size: about 6 h, which is over the 3-hour split rule; see the plan for the split.
