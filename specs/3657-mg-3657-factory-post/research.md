# Research: Song factory post-step (MG-3657)

## R1 What the judge reads

- Decision: the judge reads the product's own score of the chart (`chart::toComposition` of the expanded song: notes
  after the writer's same-pitch trim, the dialect's named tracks, sections, tempo and metre map), turned into a small
  `SongView` (lane code to notes, bar starts, sections in ticks, seconds through the time map).
- Rationale: the same notes the exporter writes; no second MIDI reader; unit tests build a `SongView` directly.
- Alternatives: re-reading `song.mid` with the SMF view (`analysis/smf_view.h`) — it has no track names, markers or tempo.

## R2 Stops

- Decision: the product reader keeps no list of written stops (the old builder's `stops`). A gap over 2 s holds unless
  it is 4 s or less and a comment line of the chart contains one of the words stop, silence, silent, gap, hole, rest,
  break (case-insensitive word start), which makes it a remark.
- Rationale: the old judge's own tolerance rule (lead decision 2026-12-12) without the builder's stop list; recorded as a
  divergence from judge.py.

## R3 Thresholds per profile

- Decision: one table per profile, transcribed from funk/cli/judge.py (2026-12-16 strict) and industrial/cli/judge.py:

| Guard | funk | industrial |
|-------|------|------------|
| few_lanes (hold under) | 3 | 18 |
| length seconds | 90-300 | 90-270 |
| copied_bars hold / remark over | 0.60 / 0.35 | 0.35 / 0.15 |
| equal_chorus hold / remark over | 16 / 8 | 8 / 4 |
| equal_chorus lanes | BASS GTL KICK | GTL BASS KICK |
| clashes hold / remark over | none / 40 | 40 / 8 |
| machine_off | off | hold > 12% of half bars, remark > 3 |
| own_parts | off | hold under 12, or doubles > 4 reaching 18 |
| flat_loudness | SNARE HATS BASS GTL GTR hold, KICK remark | off |
| range | funk RANGE table | off |
| riff lane / hook lanes | BASS else SYNB / TALK LEAD TPT SOLO VOX GTS CLAV | GTL / LEAD CHOIR GTS LEAD2 |

- Read-back metrics run for both profiles (lanes an industrial song lacks give `not_measured`).

## R4 Likeness

- Decision: the old `riff_likeness` (best rhythm overlap times the share of the most common pitch move over every
  rotation of the two-bar window, rhythm overlap at least 0.8) and `hook_likeness` (longest common run of equal
  (pitch step, time step) pairs), thresholds riff 0.85, hook 8. Catalogue inputs: a JSON object number → {riffs, hook}
  (the old fingerprints.json shape), or a folder whose `*/attempt-*/fingerprint.json` files are read (the number from
  the file). Same-number entries are skipped.

## R5 Accept and coverage

- Decision: the post-step reads, never runs, the acceptance. With `--parent`, `--binding FILE` (`mg.binding/1`, MG-3652:
  `chart_sha256`, `midi_sha256`, `verdict`) is compared with the attempt's hashes. `--coverage FILE` (MG-3647
  `mg.coverage.receipt/1`) is recorded by sha256 and its `summary` text. Rationale: the product never starts Python;
  accept.py stays the independent checker (MG-3628).

## R6 Events

- Decision: `events.jsonl`, one canonical JSON object per line with `prev_sha256` (sha256 of the previous line's bytes,
  empty for the first). Appending reads the file, checks the chain and the last line, and rewrites atomically through
  `saveAtomic` with the old bytes as an exact prefix (append-only checked by the checker: every earlier line keeps its
  hash through the chain). Times: UTC ISO 8601 and EST (fixed UTC-5).
- Attempt folders are created with `create_directory` (false when it exists → `factory.attempt_exists`); files inside are
  written with `placeNewFile` (never replace).

## R7 MG-3659 interface

- The song record `mg.factory.song/1` is built in slot-5 (branch feat/mg-3653-factory-core, not pushed at the time of
  writing). This feature exposes `post.json` and `events.jsonl` with stable names; MG-3659 references them by sha256.
  Divergence noted for the lead.
