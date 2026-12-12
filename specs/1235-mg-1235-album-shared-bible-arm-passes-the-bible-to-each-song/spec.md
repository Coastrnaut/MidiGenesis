# Feature Specification: Album shared-bible arm passes the bible to each song

**Feature Branch**: `1235-mg-1235-album-shared-bible-arm-passes-the-bible-to-each-song` (spec directory; work happens
on the group branch `feat/mg-1227-1254-provider-audit`)

**Created**: 2026-12-12

**Status**: Draft

**Input**: Ledger MG-1235 (owner 2026-12-11 22:07 EST via PM, "Allocate as backlog now (Recommended)"; started in
group G-D on 2026-12-12): "auto album's shared-bible arm passes the bible to each independently realised song, so arm B
and arm C outputs differ." Source group PG-11. Nearest: MG-788 (E31); MG-1136..1138 fixed only the E31 log and summary.

## Context

Album experiment E31 compares three arms: A (the album loop), B (songs made independently but sharing one album bible)
and C (songs made independently with no shared bible). In the recorded runs B and C produced the same songs, because
nothing gave the bible to the songs: the comparison was reported as `b_c_by_construction`. This feature makes the
shared-bible arm real: every song of arm B is asked for with the bible in its request and is realised under the bible,
so a bible that matters changes the songs, and the request records show that every song (not only the first) got it.

## Clarifications

### Session 2026-12-12

Resolved autonomously with reversible documented defaults (owner standing rule: work autonomously; no questions held).

- Q: What does "passes the bible to each song" mean in practice? → A: Two things per song: (1) the song's request to
  the model carries the bible (its keys, tempo band, harmonic signature, palette and motifs) and the bible id; (2) the
  song's plan is realised under the bible: its key is moved into the bible's key set and its tempos into the bible's
  tempo band. Arm C does neither.
- Q: How is a key outside the bible's key set moved? → A: To the bible key nearest on the circle of fifths (fewest
  steps; ties go to the earlier key in the bible's list). A key already in the set is kept.
- Q: How is a tempo outside the band moved? → A: Clamped to the nearest band edge; a tempo inside the band is kept.
- Q: What is the bible id? → A: `bible-` followed by the first 16 hex digits of the SHA-256 of the bible's canonical
  JSON, so the same bible always gets the same id.
- Q: Which provider is used? → A: Any; the evidence uses a mock provider only (no real model, no network, 0 USD). The
  provider's answer is the song's MGL plan; a song whose answer is empty uses the brief's plan for that song.
- Q: What is out of scope? → A: Applying the bible's motifs and palette to the music, and changing the recorded E31
  tool steps; both are follow-ups. Arm A (the album loop) is unchanged.
- Q: Where is the arm connected? → A: In the experiment command `studio auto album`, as `--arm shared-bible` or
  `--arm independent`; without `--arm` (or with `--arm loop`) the command runs the album loop exactly as before. The arm
  is an experiment arm, so it is not offered in the studio window. It writes nothing to the project and uses no real
  provider: the songs come from the album brief's own plans. (Connect work, 2026-12-12.)
- Q: What is the planted brief? → A: Two short in-repo MGL plans written for the test (no copied music): song one in
  E minor at 150 BPM, song two in F# major at 64 BPM, with a bible of keys {C major, A minor} and tempo band 90..120.
  Both bible keys sit at the same circle-of-fifths position (C major and its relative A minor), so the tie rule picks
  C major for both songs: arm B moves song one from E minor (1 step) to C major and 150 to 120 BPM, and song two from
  F# major (6 steps) to C major and 64 to 90 BPM.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The bible changes the songs (Priority: P1)

A researcher runs the shared-bible arm and the no-bible arm on the same planted two-song brief with the same seeds.
The songs of the two arms differ wherever the bible asks for a different key or tempo.

**Independent Test**: A planted brief whose two songs lie outside the bible's keys and tempo band: arm B's song hashes
differ from arm C's for both songs; arm C's songs equal the brief's songs realised directly (AC-1).

**Acceptance Scenarios**:

1. **Given** a planted 2-song brief and a bible whose keys and tempo band exclude both songs, **When** arms B and C run
   with the same seed, **Then** both song hashes differ between B and C, and B's songs carry bible keys and tempos.
2. **Given** a bible that already contains both songs' keys and tempos, **When** both arms run, **Then** the hashes are
   equal (the bible changed nothing, as expected).

---

### User Story 2 - Every song's request names the bible (Priority: P1)

**Independent Test**: The mock provider's log holds one request per song; in arm B every request names the bible id
(not only the first); in arm C none does (AC-2).

**Acceptance Scenarios**:

1. **Given** arm B with two songs, **When** it runs, **Then** the arm result lists two request records, each with the
   bible id and the request digest, and the provider saw the bible id in both requests' text.

### Edge Cases

- The provider fails for a song: the arm stops with that song's provider error; nothing is invented.
- A song's plan does not parse or compile: the arm stops with the MGL error naming the song.
- A plan without a KEY statement: no key is set by the bible (the song keeps the compiler default); tempos still clamp.
- An empty song list: refused (`album.bible_arm.songs`).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The shared-bible arm MUST send each song's request with the bible and the bible id in it, for every song.
- **FR-002**: The no-bible arm MUST send each song's request without any bible text or id.
- **FR-003**: The shared-bible arm MUST realise each song's plan under the bible: key into the key set (nearest circle-
  of-fifths step, ties to the earlier key), tempos clamped into the band.
- **FR-004**: Each song's result MUST record the track id, the bible id (or none), the request digest, the song hash
  (SHA-256 of its MIDI file) and which bible changes were applied.
- **FR-005**: The bible id MUST be stable: the same bible gives the same id.
- **FR-006**: Both arms MUST use the same seed per song so the only difference is the bible.
- **FR-007**: Errors (provider failure, MGL errors, empty song list) MUST stop the arm with a stated code; no song is
  invented or skipped silently.
- **FR-008**: The module stays free of Qt and network code; the evidence uses a mock provider (0 real sends).

- **FR-009**: `studio auto album` MUST accept `--arm loop|shared-bible|independent` (default `loop`, with today's output).
  The two other arms MUST return `mg.album_bible_arm/1`, MUST NOT change the project, MUST take the bible and the plans
  from the album brief, and MUST refuse the options that only the loop uses (`--scripts`, `--budget`, `--stop`,
  `--passes`, `--album-patience`, `--guard`) and every provider but `offline`.
- **FR-010**: `--arm shared-bible` with a brief whose bible is empty MUST be refused, since it could not differ from
  `--arm independent`.

### Key Entities

- **Bible arm options**: songs (id, plan text), optional bible, seed, model label.
- **Song result**: track id, bible id or none, request digest, song hash, applied changes (`key`, `tempo`).
- **Arm result**: the song results in order (JSON `mg.album_bible_arm/1`).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the planted brief 2 of 2 song hashes differ between arm B and arm C at the same seed (AC-1).
- **SC-002**: 2 of 2 arm-B request records and provider requests name the bible id; 0 of 2 arm-C ones do (AC-2).
- **SC-003**: With a bible containing the songs' keys and tempos, 2 of 2 hashes are equal between arms (no false effect).

- **SC-004**: On the command line the two arms give different song hashes for a brief whose songs lie outside the bible,
  0 changes to the project, and the same result when run again.

## Assumptions

- E31's recorded arm B/C steps (`album create`, `album add-track`) and its frozen scripts are not changed. A new experiment
  can call the two arms; that needs research's protocol first. Historical E31 records keep `b_c_by_construction`.
- Motif and palette application is a follow-up; the request still carries them.
