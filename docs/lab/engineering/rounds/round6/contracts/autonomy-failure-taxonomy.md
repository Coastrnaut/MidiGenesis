# Autonomy failure taxonomy (MG-763, R6-094)

Version `mg-763/1`, frozen before E29. A later code is an addition with a version bump, never a rename or removal.
The table below is the deliverable: CTest `core.r6_auto_failure_taxonomy` parses it and requires it to equal the
library's `failureCodes()` (`include/midigenesis/orchestration/autonomy_faults.h`) row for row, and the sha256 of the
canonical table JSON (`taxonomyHash()`) to equal its pinned value.

Families: music (a failed check of one song, located to a track and bar range, a section or the whole song), album (a
failed album check, located to one track or one seam between adjacent tracks), process (a failure step of a loop run,
location `run`), and `unclassified` (a failure the table does not know: its raw code is kept and it is counted, never
dropped). Seam faults (`auto.music.seam`) are reported and counted but never repaired: the seam metrics are E29
held-out guards. A located or counted fault is data in the run record, never an error result or an exit code.

| code | family | meaning | location kind | repair target |
|---|---|---|---|---|
| auto.music.tempo | music | realised tempo differs from the brief, or a steady tempo drift inside a section | section | tempo |
| auto.music.metre | music | realised metre differs from the brief | song | plan |
| auto.music.key | music | realised key differs from the brief | song | plan |
| auto.music.length | music | realised length differs from the brief | song | plan |
| auto.music.sections | music | section count or bars per section differ from the brief (located to the missing bars) | section | section |
| auto.music.chord_fit | music | chord-tone share below the threshold (located to the bars with no chord tone) | track_bars | track_bars |
| auto.music.register_collision | music | notes of a non-bass track at or below the bass's highest note in a 2-bar window | track_bars | track_bars |
| auto.music.recurrence | music | exact recurrence over the declared ceiling (located to the copied bars) | track_bars | track_bars |
| auto.music.seam | music | a section seam outside its band (held-out guard: reported, never repaired) | section | none |
| auto.music.located | music | a located constraint of the brief is not met | track_bars | track_bars |
| auto.album.palette | album | a track uses a program outside the album palette or misses the harmonic signature | album_track | track |
| auto.album.duplicate | album | a pair of tracks is a near duplicate (located to the later track) | album_track | track |
| auto.album.motif_coverage | album | a bible motif is not above chance on the album (located to each track without it) | album_track | track |
| auto.album.relation | album | a declared song-to-song key, tempo or seam relation fails (located to the seam) | album_seam | track |
| auto.process.provider_refusal | process | the provider refused the request | run | none |
| auto.process.malformed_reply | process | the reply is not a valid MGL plan | run | none |
| auto.process.lint_failure | process | the reply parses but fails an MGL lint rule of error severity | run | none |
| auto.process.timeout | process | the provider request timed out | run | none |
| auto.process.budget_stop | process | a budget stop rule ended the run | run | none |
| auto.process.lock_refusal | process | the repair target is locked or excluded by the person | run | none |
| auto.process.stale_revision | process | the song changed under the step (stale revision) | run | none |
| auto.process.no_candidate | process | no repair candidate was returned | run | none |
| auto.process.recheck_refusal | process | the full re-check refused a candidate that breaks a satisfied check | run | none |
| unclassified | unclassified | a failure the taxonomy does not know (raw code kept, counted) | run | none |

Step classification (from the step kind and its refusal code): `plan_refused:timeout` and `no_candidate:timeout` ->
timeout; `plan_refused:refusal` or `policy_refused` -> provider_refusal; `no_candidate:*` -> no_candidate;
`plan_malformed:lint.*` -> lint_failure; `plan_malformed:mgl.*` -> malformed_reply; `lock`, `excluded`, `span_leak` ->
lock_refusal; `repair_refused:*stale*` -> stale_revision; `orch.recheck.broken` -> recheck_refusal; a stop rule
`budget_*` or `not_admitted:*limit*` -> budget_stop; a run error whose code names a stale revision -> stale_revision;
anything else -> `unclassified` (raw code kept).
