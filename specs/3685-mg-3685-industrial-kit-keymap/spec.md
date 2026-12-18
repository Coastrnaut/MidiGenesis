# Feature Specification: Industrial kit keymap for the silent and length guards (MG-3685)

**Feature Branch**: `feat/mg-3684-3685-industrial`

**Created**: 2026-12-17

**Status**: Draft

**Input**: Owner decision 221 (17 Dec, PM relay; lead allocation). A versioned keymap for the industrial kit used in
the REAPER renders is pinned and selected per profile; the decision-140 silent guard (silent_140), the decision-141
length guard (lengths_141) and the product's sound check use it for industrial songs; the product and the Python
oracle agree on planted industrial cases; an unmapped note is reported, never cleared silently.

## Background

The must-sound guards (MG-3678) need a kit key map (mg.kit.keymap/1). Without one every verdict is `pending` (never a
pass). Music's industrial lane cannot start edits without the industrial map. The industrial renders use the kit
"full4" (session-2 kit full4L, kit version arrangement-only-2-full4-f1cd3a07a4; variant file sha256
835f083f19b49ce440e0da5809e215ffb2da2a637ec4e186681af3c0a0ee3080).

What has a measurement record (all private, read only; only hashes are committed):

| Lanes | Record | sha256 |
|---|---|---|
| 07, 10, 11, 19, 20, 21, 25, 26 (stand-in synths kept in full4) | calibrate.py output kit/calibration.json | d9e6deec7684bcf740fdd0aee47f0c2c5c82597fb642ab6de4cd874deecb9e59 |
| same, keys proven later | more.py output kit/calibration-more.json | 807878a43f880120f350dba6b707f558a59b6ba552ea04c90e3bd281b6042834 |
| same, keys that were probed | calibrate.py jobs output work/wanted.json | 07ef2fa77fb40167d8e56d932d18c6847e0efa92ea4f88446e58ddb3dfd48257 |
| 09, 12-18, 22, 23 (Kontakt instruments) | full.py RANGE, measured 13 Dec in full/test.wav, range.wav, gaps.wav | e3f632daf55a11ccd59b80db59591d0d5746fe4e24cbd25ed6d1f2c5a2bcc5e9 |
| shifts of the Kontakt lanes | kit/var-full4.json | 835f083f19b49ce440e0da5809e215ffb2da2a637ec4e186681af3c0a0ee3080 |

No calibration record exists for the drums (01-05, all played by Studio Drummer in full4), the sample lanes 06 and 08,
and 24 (Noire); those lanes are left out of the map, so their new keys are reported unknown.

## Clarifications

### Session 2026-12-17

Autonomous run: each answer is the recommended default, recorded as a reversible lead decision.

- Q: Which profile names exist? → A: only `industrial` (kit full4); funk keeps passing a keymap file until its own
  map is pinned.
- Q: Does the factory post-step (`factory post --keymap`) also take the profile? → A: no; the factory judge's
  selection is MG-3688.
- Q: Should the Kontakt lanes' measured ranges include keys the renderer would move by an octave (44-46 on the Storm
  lanes)? → A: yes; the map records what was measured to sound, and 47 (measured silent) stays silent.
- Q: Which keymap document does the product hash when the profile is used? → A: the embedded bytes, parsed and
  fingerprinted exactly as a file with the same bytes (so the hash equals the oracle's fingerprint).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Industrial songs are checked against the industrial kit (Priority: P1)

Music runs the product's sound check on an industrial step by naming the industrial profile instead of a keymap file;
the check uses the pinned industrial map and names its hash.

**Why this priority**: without a map every industrial verdict is pending; with a wrong map notes are cleared or
blocked wrongly.

**Independent Test**: a planted industrial step with a note moved onto key 47 + shift on a guitar lane (Storm's silent
key) is reported silent; the result names the industrial map's hash.

**Acceptance Scenarios**:

1. **Given** a planted step that moves a guitar-lane note (lane 12) to the written key 23 (trigger 47), **When** the
   sound check runs with the industrial profile, **Then** silent_new counts it and the status is `fail`.
2. **Given** a planted step that adds a new key on a drum lane (01 Kick) or on 24 Piano and bells, **When** checked,
   **Then** the note is counted unknown (unmapped lane), the status is `pending`, and it is never cleared.
3. **Given** a planted step whose notes all stay inside mapped ranges, **When** checked, **Then** the status is `pass`
   and the result carries the map's sha256.
4. **Given** both a profile and a keymap file, or an unknown profile name, **When** the check runs, **Then** it is
   refused as a usage error.

### User Story 2 - The product and the oracle agree on industrial cases (Priority: P1)

**Why this priority**: accept.py runs both and calls any disagreement inconclusive.

**Independent Test**: on each planted industrial case, the product's silent and length sections equal the review
scripts' sections field by field, with the same map.

**Acceptance Scenarios**:

1. **Given** the planted cases (silent 47, lead-lane unknown outside triggers 60..104, unmapped drum and Noire keys,
   a note shorter than O's lane minimum), **When** both run with the industrial map, **Then** every field is equal.

### User Story 3 - accept.py selects the same map by profile (Priority: P2)

**Independent Test**: `--keymap-profile industrial` loads the pinned file after checking its manifest sha256; a stale
file is refused.

**Acceptance Scenarios**:

1. **Given** `--keymap-profile industrial`, **When** accept.py runs, **Then** the silent and length sections and the
   product sound check use the pinned map and carry its sha256.
2. **Given** a map file whose bytes differ from the manifest, **When** selected, **Then** accept.py stops with a usage
   error naming the stale map.
3. **Given** both `--keymap` and `--keymap-profile`, **When** started, **Then** it is a usage error.

### Edge Cases

- Lanes 17 and 18: the per-song lead octave (0 or -12, set per title at render) moves the trigger; only triggers that
  land inside the used Storm range 48..104 under both octaves (triggers 60..104) count as ok, the rest are unknown (needing a probe receipt), never silent (the renderer would move them by an octave).
- A track whose name is not one of the kit's lane names is unmapped (unknown), as in MG-3678.
- Keys proven to sound only after the main calibration (calibration-more) are ok and count as probed.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The repository MUST hold one pinned industrial keymap (mg.kit.keymap/1) for kit full4 with 18 lanes:
  the 8 calibrated stand-in lanes, the 8 Kontakt lanes and the two lead lanes, each with its shift, its sounding
  ranges and its probed ranges, as derived in the Background.
- **FR-002**: The map MUST name, in its sources, every record it was derived from with its sha256, and which records
  each lane uses; its note MUST say which lanes are unmapped and why.
- **FR-003**: Lanes without a calibration record (01-06, 08, 24) MUST NOT be listed, so their new keys are reported
  unknown.
- **FR-004**: The map MUST be listed in the resource manifest with its sha256 and built into the product; the build
  refuses bytes that differ from the manifest.
- **FR-005**: The product MUST select a keymap by profile name (`industrial`); an unknown profile is refused with one
  error code.
- **FR-006**: The product's sound check MUST accept the profile instead of a keymap file (never both), and its result
  MUST carry the map's sha256 as with a file, and name the profile (`keymap_profile`) when one was used.
- **FR-007**: accept.py MUST accept the same profile, load the same file, check its bytes against the manifest sha256,
  and use it for silent_140, lengths_141 and the product sound check.
- **FR-008**: On planted industrial cases the product and the review scripts MUST give equal silent and length sections.
- **FR-009**: Only derived ranges, shifts and hashes are committed; no Music file, render or chart.

### Key Entities

- **Industrial keymap**: the mg.kit.keymap/1 document (lanes, note, sources).
- **Keymap profile**: a name (`industrial`) that selects one pinned keymap.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 18 lanes mapped, 8 lanes left unmapped, each mapped lane traceable to at least one hashed record.
- **SC-002**: On every planted industrial case the product and the oracle agree on 100% of fields.
- **SC-003**: An industrial step with a note on an unmapped lane or an unprobed key is never `pass` (0 cleared).
- **SC-004**: The keymap hash in the product's result equals the review scripts' fingerprint of the same file.

## Assumptions

- The album renders use kit full4 (REBUILD-KIT.md "session-2 kit full4L"); a later kit gets its own versioned map.
- full.py's RANGE table is the measurement record of the Kontakt lanes (its comments name the measuring renders); its
  current sha256 is recorded (the album-1 candidate note pinned an earlier full.py, 2b5b9ff3…; RANGE is unchanged in
  meaning for full4, the full5 override of lane 18 does not apply).
- Automatic selection from a contract's genre profile and the factory judge's selection are MG-3688's work.
- Tests use planted MIDI built in memory, never Music's files.
