# RP-220: Album continuity (protocol, not run)

Written 2026-12-10 ~20:30 EST by a doc-only research agent, outcome blind (no run exists; no run folder, cells file,
lane-log result field, rulings file or E31/E32 result read). Spec: `specs/rp-220-album-continuity/`.

- **Source**: steer.md 844e3741f §8 "Research order after T6 ($0)" item 11. Origin rows: IDEA-24 (row 61, album
  cross-file identity and transition oracle, declared constraints only; steer.md 93335f23b) and row 23 (hook diversity
  guard folded into E32's follow-up as a cross-seed and cross-track hook slice, not a new metric;
  `steer12-6-research-input.md` §1 and §5 item 12).
- **Status**: protocol, not run. Exploratory, $0.
- **Blockers**: T6; MG-1161 (B12 album stage contract) fixtures carrying the 14 planted cases below; for H1, E32's
  report and its frozen threshold; for album tables, the lead's hashed list.

## 1. Rules

- **Declared constraints only.** Each measure compares a constraint the album plan declares with the realised tracks.
  H1 reuses E32's near-duplicate guard at E32's frozen threshold. No new quality metric.
- **Fixture first.** A measure is `valid` only when its planted-pass case gives `holds` and its planted-fail case gives
  `violated`; otherwise it is `invalid (fixture check failed)` and is never read on an album.
- **E32 pending**: until E32 reports, H1 is `not_run (E32 pending)`; A1-A6 proceed.
- **Row labels**: `holds`; `violated (where)`; `not_applicable (not declared)`; `not_run (reason)`. A constraint the
  plan does not declare is never `holds`.
- **Versions**: the released binary sha256 and the MG-1161 schema version are recorded; rows from different binaries go
  in separate tables. A refused schema version makes the measure `not_run (schema version)`.
- **Album outputs**: only from a hashed list the lead sends after T6 (for example E31's recorded offline albums, after
  E31/E32 report); one table per build and arm; never pooled. Holdout albums are never read.
- **Version rule**: this file is fixed by the research lead's commit; its sha goes in the Report before the first row.
  A measure added or changed later is a new dated version.
- **Claims allowed**: "declared constraint X held / was violated in k of n tracks (or seams, or pairs)" for a named
  input set. Not allowed: album coherence, quality, listening, any pooled number.

## 2. Measures

| Id | Origin | Declared field | Realised field | Unit | Rule | Pass case | Fail case |
|---|---|---|---|---|---|---|---|
| A1 | IDEA-24 | track count and order | track list of the realised album | album | exact | FX-A1-P | FX-A1-F |
| A2 | IDEA-24 | tempo per track | realised tempo of each track | track | exact to 0.01 bpm | FX-A2-P | FX-A2-F |
| A3 | IDEA-24 | key and mode per track | realised key signature of each track | track | exact | FX-A3-P | FX-A3-F |
| A4 | IDEA-24 | seam relation (tempo band, key relation) between track i and i+1 | end of track i, start of track i+1 | seam | within the declared band; exact relation where no band is declared | FX-A4-P | FX-A4-F |
| A5 | IDEA-24 | shared motif assigned to a track | released all-voices motif finder at its shipped threshold | track with an assigned motif | found = holds | FX-A5-P | FX-A5-F |
| A6 | IDEA-24 | instrument palette | instrument programs used in each track | track | every program in the palette | FX-A6-P | FX-A6-F |
| H1 | row 23 | (none: guard) | E32 guard on hook pairs across tracks and across seeds | pair | flagged at E32's frozen threshold | FX-H1-P | FX-H1-F |

H1 summary: flagged pairs over pairs checked, per album and arm, with a 95% Wilson interval.

## 3. Planted fixture cases (asked of MG-1161; hashes at run)

| Case | Planted property | Expected |
|---|---|---|
| FX-A1-P | album of 4 tracks realised in the declared order | holds |
| FX-A1-F | same album with tracks 2 and 3 swapped | violated |
| FX-A2-P | every track at its declared tempo | holds |
| FX-A2-F | one track 4 bpm off its declared tempo | violated |
| FX-A3-P | every track in its declared key | holds |
| FX-A3-F | one track transposed up a whole tone | violated |
| FX-A4-P | every seam within its declared tempo band and key relation | holds |
| FX-A4-F | one seam with a tempo jump outside its band | violated |
| FX-A5-P | the shared motif placed verbatim in each assigned track | holds |
| FX-A5-F | the motif removed from one assigned track | violated |
| FX-A6-P | every track using only palette programs | holds |
| FX-A6-F | one track using a program outside the palette | violated |
| FX-H1-P | distinct hooks across tracks and seeds | holds (no pair flagged) |
| FX-H1-F | one hook copied exactly into a second track | violated (pair flagged) |

## 4. Report (empty until the run)

- Protocol sha (research lead's commit of this file): {sha}
- Binary sha256: {sha}. MG-1161 schema version: {version}

Fixture checks:

| Case | sha256 | Label | Expected | Match |
|---|---|---|---|---|

Measure status: A1 {status} · A2 {status} · A3 {status} · A4 {status} · A5 {status} · A6 {status} · H1 {status}

Album tables: none until the lead's list (one table per build and arm).

H1 summary: {flagged}/{checked}, Wilson 95% {interval}, per album and arm.

Wording check: {date EST, checker, "every sentence within §1 Claims allowed" / removed sentences}.
