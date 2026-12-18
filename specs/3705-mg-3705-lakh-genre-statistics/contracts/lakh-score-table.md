# Contract: inputs from MG-3704 and MG-3703 (all kept in MidiGenesis-tmp, never committed)

## corpus.tsv (MG-3704 `lakh-select`)

UTF-8, LF, header line, tab-separated, one row per kept file in ascending MD5 order.

| Column | Required | Use here |
|---|---|---|
| `path` | yes | join key with the table's `file` |
| `md5` | yes | uniqueness check only |
| `track` | yes | MSD track id; joins CD2C, CD2 and Last.fm |
| `score` | yes | not used |
| `artist_key` | yes | T3, cluster bootstrap; never recomputed (research condition 2026-12-18) |
| `fold` | yes | 0..4; rotations; never recomputed |
| `lead_median_pitch` | no | median MIDI pitch of the lead lane under MG-3706's declared MIDI lead rule (empty = no lead lane); feeds `lead_median_pitch_p50` (FR-027); when the column is absent that field is `null` |

Column order is free; columns are found by header name. Extra columns are ignored. If MG-3704 settles on other header
names, a wording note maps them; the meaning cannot change.

## selection.json (MG-3704)

Schema `mg.lakh.selection.v1`. Its counts are copied unchanged into the output `selection` block, with its sha256.

## Stage tables (MG-3703 `studio metrics batch`, run by MG-3704)

Header: `file sha256 scorer_sha256 lead_track row_status <id>... status:<id>...` (tab-separated).
- `file`: the list entry, equal to corpus.tsv `path` for stage 1.
- `row_status`: `ok` or `error: …`.
- `<id>` columns: metric values as written by MG-3703; empty = unknown. The command parses them as doubles and never
  writes them back.
- `status:<id>` columns: not used (MG-3706 may read precondition status from MG-3704's summary).
- Stage 2 (`--rest-table`) has the same header; its rows carry no artist key and no genre.

## Label files (tagtraum, research downloads)

`msd_tagtraum_cd2c.cls`, `msd_tagtraum_cd2.cls`: lines starting `#` skipped; `track<TAB>label[<TAB>minority]`. The
CD2C label set is read from the file.

## Last.fm export (optional)

`tid<TAB>tag<TAB>val`, one line per (track, tag), made by the quickstart command from `lastfm_tags.db`. No header.
