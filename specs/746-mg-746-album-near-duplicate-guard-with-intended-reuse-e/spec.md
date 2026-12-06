# Feature Specification: Album near-duplicate guard with intended-reuse exemption

**Feature Branch**: `feat/mg-702-765-album-arc` (group branch; feature MG-746, research id R6-102)

**Created**: 2026-12-06

**Status**: Draft

**Input**: User description: "MG-746 (R6-102) Album near-duplicate guard with intended-reuse exemption. Why: theme T19
(Long-form and album coherence instruments); informs paper reasons C18-R4, C19-R2 (moves no claim reason). Who: people
and agents using the MidiGenesis CLI and MCP tools, and experiment runners. Behaviour: an album cannot silently contain
near-copies, while its declared motif reuse stays allowed (C18-R4); inner-voice and re-rhythmed borrowings that pass the
top-line screen are covered (C19-R2). Basis: Broder 1997 (doi:10.1109/SEQUEN.1997.666900, resemblance and
containment); Yin et al. 2022 (doi:10.1007/s42979-022-01220-y, originality report for music generation); Choi et al.
2025 (doi:10.5281/zenodo.17811316, de-duplication of symbolic music). Acceptance: planted transposed, re-rhythmed,
re-voiced and section-transplanted copies are flagged on the right pair and span; songs sharing only bible motifs are
not flagged; threshold and detector appear in every report; the guard contains no n-gram or fingerprint code of its
own (source check). Failure that must be detectable: a planted near-copy is missed, or a pair sharing only bible motifs
is flagged."

## Context

An album may reuse its declared bible motifs on purpose; that reuse is the point of a motif bible. What it must not do
is contain a song that is a near-copy of another song, or a section lifted from one song into another, without anyone
being told. The existing near-literal screen compares top lines only, so a copy moved into an inner voice, or a copy
with a new rhythm, can pass it. The shared detector library already offers three set representations (interval steps,
step contour and onset patterns, over every voice) with exact resemblance and containment (Broder 1997), and the album
motif map locates every bible-motif occurrence. This feature combines them: per song pair it first masks the notes of
located bible-motif occurrences, then compares the masked songs whole and section by section with each representation,
and reports every flag with its detector, representation, threshold, value, pair, spans and masked spans. The
near-literal top-line screen is reported beside it as the reference detector.

## Clarifications

### Session 2026-12-06

- Q: Where do the thresholds come from? → A: Provisional defaults in code; the frozen values come from the E32
  calibration split and are recorded as a versioned change.
- Q: How does the guard relate to the whole-track album screen (R6-056) and the near-literal screen (R6-008)? → A:
  R6-056 adds a whole-track screen to album check and R6-008 is the reference screen; this guard calls R6-008 and the
  R6-219 representations and adds only the motif mask, the section containment threshold and the report; it is the
  guard the album loop uses.
- Q: Does the guard bring a second detector implementation? → A: No: one detector library (R6-019 all-voices line
  extraction and motif search, R6-219 representations, the R6-008 screen); no second implementation.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound
  connections, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Planted near-copies are flagged on the right pair and span (Priority: P1)

An experiment runner checks an album into which near-copies were planted and expects each one to be flagged on the
songs it joins and on the span it occupies.

**Why this priority**: a missed planted copy means the guard is not done (failure line 1).

**Independent Test**: `core.r6_album_dup_guard`.

**Acceptance Scenarios**:

1. **Given** an album of frozen R6-004 songs in which one song carries a transposed copy of a section of another song,
   **When** the guard runs, **Then** that pair is flagged, the flag names the source section of the first song and the
   section or bar span of the second song that holds the copy, and the flagging representation is one that is
   transposition-invariant.
2. **Given** the same album with a re-rhythmed copy (same pitches, new durations) instead, **When** the guard runs,
   **Then** the pair and span are flagged by the rhythm-invariant representation (contour).
3. **Given** the same album with a re-voiced copy (the copied line placed in a lower voice under a different top line),
   **When** the guard runs, **Then** the pair and span are flagged, while the top-line reference screen does not
   report it (the inner-voice gap the guard closes).
4. **Given** the same album with a whole section transplanted unchanged into another song, **When** the guard runs,
   **Then** the pair is flagged with the transplanted section on both sides.
5. **Given** an album of the same frozen songs without plants, **When** the guard runs, **Then** no pair is flagged.
6. **Given** any album, **When** the guard runs twice, **Then** the two reports are byte-identical.

---

### User Story 2 - Declared motif reuse is not flagged (Priority: P1)

An album that reuses its bible motifs across songs, and shares nothing else, passes the guard; the report shows what
was masked.

**Why this priority**: a pair sharing only bible motifs that is flagged means the guard is not done (failure line 2).

**Independent Test**: `core.r6_album_dup_mask`.

**Acceptance Scenarios**:

1. **Given** two unrelated frozen songs that each carry several planted uses (exact and transposed) of the same bible
   motif, **When** the guard runs with that motif declared, **Then** the pair is not flagged and the report lists the
   masked spans (song, track, first and last bar) of each use.
2. **Given** the same two songs with the motif not declared in the bible, **When** the guard runs, **Then** nothing is
   masked and the report states that no bible motif was declared (the comparison then counts the shared motif).
3. **Given** a song whose copied section also contains a bible-motif use, **When** the guard runs, **Then** the motif
   notes are masked and the rest of the copied section is still flagged.

---

### User Story 3 - The guard from the studio CLI (Priority: P1)

A person or agent runs `midigenesis_ws studio album duplicates --project P --json` and receives the guard report of the
workspace album.

**Why this priority**: every experiment action and the album loop run the guard through the studio CLI.

**Independent Test**: `cli.r6_album_duplicates`.

**Acceptance Scenarios**:

1. **Given** a project whose album has two song versions, one holding a transplanted section of the other, **When** the
   command runs, **Then** it exits 0 with outcome `flagged` and the report names pair, spans, detector,
   representation, threshold, value and masked spans.
2. **Given** a project whose album songs share only a declared bible motif, **When** the command runs, **Then** it exits
   0 with outcome `clear` and the masked spans are listed.
3. **Given** an album with fewer than two song versions, **When** the command runs, **Then** it exits 0 with outcome
   `too_few_songs` and no pair.
4. **Given** a project without an album, **When** the command runs, **Then** it fails with `ws.album.none` (exit 7); an
   unknown `--album` token fails with `ws.album.token` (exit 2).
5. **Given** the Qt-free host, **When** the command runs, **Then** it is refused like every album command (no
   persistent store).
6. **Given** the guard's own source files, **When** the source check runs, **Then** they contain no n-gram,
   shingle, hash or fingerprint code of their own (they call the shared detector library only).

### Edge Cases

- Album tracks without a song version are listed as `not_measured` and take part in no pair.
- A song or section whose masked notes leave no window for a representation gives an `unknown` comparison for that
  representation, never a flag and never a silent zero.
- Songs without declared sections are compared in consecutive 8-bar spans in place of sections.
- A track span is one pitched track inside one section; a track with no notes in a section gives no span.
- Drum and percussion tracks take part in no representation (as in the shared library).
- One pair flagged by several representations or several section pairs lists every flag; the pair verdict is
  `flagged` once.
- A song paired with itself is never compared; each unordered pair is compared once, in album order.
- The frozen songs hold one pre-existing near-copy, measured at implementation: main-02's TUNE and main-03's VERSE_LINE
  share the interval sequence +3 +2 -2 -3 -2 -2 in quarters, so pair (main-02, main-03) is flagged on LEAD verse spans
  by interval and contour. It is reported as found, not hidden; declaring TUNE does not mask it, because under
  FOLLOW HARMONY the motif map finds only fragmented uses, which are not uses (FR-002).
- Onset (rhythm-only) spans of unrelated frozen songs reach containment 1.0 on generic accompaniment rhythms (BASS,
  KEYS), while a re-rhythmed copy reaches 0.79, so onset spans are measured and reported but raise no flag; onset
  still has a whole-song threshold.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The guard MUST compare every unordered pair of album songs with a song version, in album order, once.
- **FR-002**: Before comparison the guard MUST mask (remove) every note of every whole-motif occurrence of each declared
  bible motif in each song, as located by the album motif map query of the shared detector library (no chance draws),
  and MUST report each masked span as song, track, voice, first bar and last bar, plus the motif name.
- **FR-003**: For each pair and each representation (interval, contour, onset; default sizes of the shared library) the
  guard MUST report whole-song resemblance and both containments of the masked songs over all voices, and, for every
  pitched track within a section of one song against every pitched track within a section of the other (a track span;
  consecutive 8-bar spans when a song declares no sections; a copy usually sits on one or a few tracks, so a whole
  section of all tracks would dilute it),
  the span containment: the larger of the two containments (first span's set in the second's, and the reverse), with
  its direction.
- **FR-004**: A flag MUST be raised when a whole-song resemblance reaches the representation's whole-song threshold or a
  span containment reaches the representation's span threshold (both inclusive). Each flag MUST name pair, kind
  (`whole` or `span`), representation, n, unit, threshold, threshold status, measured value and, for span flags, the
  span of each song (track name plus section label or bar range).
- **FR-005**: The thresholds MUST be provisional defaults fixed in code, one whole-song and one span threshold per
  representation (onset: no span threshold, with the reason in the report, see Edge Cases), reported in every report
  with status `provisional`; the frozen values come from the E32 calibration
  split and are recorded later as a versioned change. The guard MUST NOT accept caller-supplied thresholds in this
  feature.
- **FR-006**: Span comparisons MUST require both span sets to hold at least 8 distinct elements (a provisional default
  stated in the report) so a
  span of a few windows cannot raise a flag; a span below it is reported as too small, not flagged.
- **FR-007**: Per pair the report MUST also carry the near-literal top-line screen (the existing originality screen of
  the shared library, each song screened against the other) as the reference detector, with its own detector name,
  version and threshold; its result is reported, never merged into the guard's verdict.
- **FR-008**: The pair verdict MUST be `flagged` when at least one flag exists, else `clear`; the album verdict MUST be
  `flagged` when any pair is flagged, else `clear`. Every report MUST name the detector library version, every
  representation used and every threshold, also when nothing is flagged.
- **FR-009**: The guard MUST use only the shared detector library (motif map, representations, originality screen,
  voice-line extraction); it adds only the motif mask, the span containment thresholds and the report, and it is the
  guard the album loop uses (the whole-track album check screen of R6-056 is a separate caller of the same library).
  Its source files MUST contain no n-gram, shingle, hash or fingerprint code of their own,
  checked by a source test.
- **FR-010**: `midigenesis_ws studio album duplicates` MUST expose the guard (`--album TOKEN` to address an earlier
  album revision, default the head) with outcomes `flagged`, `clear` and `too_few_songs`, side effect `read`, the
  studio envelope, a closed parameter schema and a command-catalogue entry; existing error codes only
  (`ws.album.none` exit 7, `ws.album.token` exit 2, other `ws.album.*` exit 5).
- **FR-011**: Output MUST be byte-identical on rerun.
- **FR-012**: Offline only: no provider, no network, no process launch; the command writes nothing; the report carries
  no credentials, personal data or local paths. The analysis stays in the Qt-free core and takes songs and motif note
  lists, not album types.
- **FR-013**: Every value and flag MUST be described as a similarity measurement, never a judgement of originality,
  copyright or merit.
- **FR-014**: Evidence: the named tests' logs under `.autonomy/evidence/MG-746/`; test line
  `ctest --preset windows-msvc-release -R "^(core\.r6_album_dup_guard|core\.r6_album_dup_mask|cli\.r6_album_duplicates)"`.

### Key Entities

- **Masked span**: song, motif, track, voice, first bar, last bar.
- **Representation comparison**: representation, n, unit, sizes, shared, resemblance, containments, known.
- **Flag**: pair, kind, representation, threshold, status, value, span in each song.
- **Pair result**: songs, whole comparisons, span flags, reference screen result, verdict.
- **Guard report**: detector library version, thresholds, masked spans, not-measured tracks, pairs, album verdict.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 4 of 4 planted near-copy kinds (transposed, re-rhythmed, re-voiced, section-transplanted) are flagged on
  the planted pair, with a span flag whose spans contain the planted bars.
- **SC-002**: 0 flags on the unplanted album of frozen songs main-01, main-02 and main-04, and on the album
  main-01..main-04 0 flags on every pair except the one pre-existing near-copy (main-02, main-03), which is flagged on
  LEAD verse spans only; 0 flags on the pair sharing only declared bible motifs.
- **SC-003**: The re-voiced plant is flagged by the guard and not reported by the top-line reference screen.
- **SC-004**: 100% of reports (flagged or clear) name the detector library version, each representation and each
  threshold with its status.
- **SC-005**: Two runs (core and CLI) are byte-identical (0 differing bytes).
- **SC-006**: The source check finds 0 n-gram, shingle, hash or fingerprint constructs in the guard's own files.
- **SC-007**: The guard on an album of 4 frozen songs completes in under 60 s on the Release build.

## Assumptions

- Bible motifs are MGL motif bodies as the album stores them; motifs shorter than 3 pitched notes are not searchable
  and mask nothing (stated in the report).
- Provisional thresholds are chosen so that the unplanted frozen fixtures raise no flag and the planted fixtures do;
  they are reporting defaults until E32 freezes them.
- Offline only, zero outbound connections, 0 USD.
