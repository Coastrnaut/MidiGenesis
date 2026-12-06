# Feature Specification: Album, export, analyze and metrics commands on workspace revisions

**Feature Branch**: `feat/mg-691-album-export-commands`

**Created**: 2026-12-06

**Status**: Draft

**Input**: MG-691 (R6-069), theme T15 (Scriptable studio CLI for experiments); informs paper reasons C18-R1, C08-R4,
C13-R1, C09-R4 (inventory.md; moves no claim reason). Spec Kit prompts: docs/lab/round6/prompts.md#r6-069. Basis:
Pimentel et al. 2021, doi:10.1007/s10664-021-09961-9 (hidden state and out-of-order manual steps break reproducibility).

## Clarifications

### Session 2026-12-06

- Q: Where do the commands live? → A: `midigenesis_ws studio <group> <verb>`; the logic is in the Qt-free studio
  command library (src/cli/studio_*.cpp), the persistent store (and the store opener the archive needs) is injected by
  the `midigenesis_ws` studio host; `midigenesis` stays mg_core-only and gains no command. The Qt-free host
  `midigenesis_studio_core` runs analyze, metrics and the deterministic exports on `--input`/`--mgl` files.
- Q: How does this overlap with the legacy `midigenesis analyze`? → A: The legacy command keeps its current behaviour;
  every Round 6 experiment uses `studio analyze --all [--seeds]` here, which also accepts `--mgl <file>` for scores
  outside a workspace; there is no second registry-wide analyze implementation (both read the one registry report
  engine).
- Q: What does the archive contain? → A: The portable archive of the whole song workspace holding the revision,
  without transcripts (and without local-only drafts) by default, as in the studio.
- Q: Where may outputs be written? → A: Only into the `--out` folder outside the workspace; exports are derivatives
  and never change a revision.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound
  connections, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Export an exact revision headless (Priority: P1)

An experiment runner or agent names a song revision (a revision token, or a branch whose head is used) and runs
`midigenesis_ws studio export --format mid|musicxml|mgproj|archive|package --revision <token> --out <dir> --json`. The
command writes exactly what the studio writes for that revision (song MIDI, MusicXML score, project file, portable
archive, production bundle) into the output folder, plus one export manifest that names the revision token, its content
hash and the engine version, and lists every written file with its size and SHA-256.

**Why this priority**: every experiment ends in exported files; if a script export and a studio export of the same
revision can differ, no result is reproducible (failure line of R6-069).

**Independent Test**: `core.r6_studio_export_manifest` exports a fixture revision in every deterministic format and
compares every file byte for byte with the studio export of the same revision; `cli.r6_studio_analyze` repeats the
exports through `midigenesis_ws` on a project directory, archive included.

**Acceptance Scenarios**:

1. **Given** a workspace whose branch main has two revisions, **When** `studio export --format mid --revision <first>`
   runs, **Then** `song.mid` is byte-identical to the studio's song MIDI of the first revision (not of the head) and
   the manifest names the first revision's token and content hash.
2. **Given** the same revision, **When** formats `musicxml`, `mgproj` and `package` are exported, **Then** each written
   file is byte-identical to the studio export of that revision (score MusicXML, project file, every file of the
   production bundle).
3. **Given** a persistent project, **When** `--format archive` runs, **Then** one portable archive that passes the
   archive verification is written, transcripts excluded by default, and the manifest names the revision token and the
   archive's SHA-256.
4. **Given** an existing output file, **When** the export runs without `--overwrite`, **Then** it is refused with exit 7
   and nothing is written; **Given** `--dry-run`, **Then** nothing is written and the result says so.
5. **Given** an unknown revision token or an unknown format, **When** the export runs, **Then** it exits 2 with the
   error code named and writes nothing.

---

### User Story 2 - Analyze a named revision with every registered metric (Priority: P1)

A researcher runs `studio analyze --all --revision <token> --json` (or `studio metrics --revision <token>`) and gets the
value of every metric of the registry for that revision, each with family and kind, unknown values shown as unknown
(JSON null and `unknown: true`), and the statement `diagnostic, not quality`. With `--seeds 1,2,3` the revision's plan is
realised once per listed seed and the per-metric mean, SD and bootstrap interval over the seeds are reported.

**Why this priority**: this is the one `analyze --all` implementation of Round 6 (review finding 2); every metric
experiment reads its numbers from it.

**Independent Test**: `cli.r6_studio_analyze` runs `analyze --all`, `analyze` and `metrics` on a project revision and
on an MGL file, checks the metric list against the registry, the null labelling of unknown values and the seed report.

**Acceptance Scenarios**:

1. **Given** a revision, **When** `studio analyze --all` runs, **Then** the result lists every registered metric once,
   in registry order, with the registry size equal to the listed count.
2. **Given** a metric that cannot be computed for the revision, **When** any analyze or metrics output is printed,
   **Then** its value is null and labelled unknown; it is never printed as 0.
3. **Given** `analyze` without `--all`, **Then** only the baseline metric set is listed, with the same entry shape and
   `scope: baseline`.
4. **Given** `--seeds 1,2` on a revision with an attached plan (or `--mgl FILE`), **Then** both realisations are listed
   with their score hashes and per-metric statistics; **Given** a revision without an attached plan, **Then** the seeds
   request is refused (exit 5) because there is nothing to realise again.
5. **Given** `studio metrics --revision <token>`, **Then** a compact map of metric id to value (or null) is printed,
   with the list of unknown ids and `diagnostic, not quality`.

---

### User Story 3 - Assemble and check an album headless (Priority: P2)

An experiment script runs `studio album create`, `studio album add-track`, `studio album order`, `studio album check` and
`studio album export` on a persistent project; the album lives in the same album store the studio uses, every change is
an album revision prepared against the current album token, and `check` reports the palette results (does every track
use only the bible's palette programs) and the order results (arc template rules) with an overall `outcome`.

**Why this priority**: album experiments (E-series album arms) need headless album steps; second to single-song
export and analysis.

**Independent Test**: `core.r6_studio_album` drives the album commands in process on an in-memory persistent host and
checks revisions, palette and order results and the byte identity of the album export with the album store's export.

**Acceptance Scenarios**:

1. **Given** an empty project, **When** `album create --title T --keys "C major"` runs, **Then** album revision 1
   exists; a second create is refused with exit 7.
2. **Given** an album, **When** `album add-track --mgl FILE --id ID` runs, **Then** the track gets its own branch and
   song version and a new album revision; a stale `--album-base` token is refused with exit 7.
3. **Given** an album whose bible palette names programs, **When** `album check` runs, **Then** the result holds
   `palette` (per-track pass/fail/not_applicable with the off-palette programs) and `order` (every arc rule with its
   outcome), and `outcome` is `fail` when either reports a failure, with exit 0.
4. **Given** `album order`, **Then** the proposed order and its report are shown and nothing changes; with `--apply`
   the order is stored as a new album revision.
5. **Given** `album export --out DIR`, **Then** the files written are byte-identical to the album store's export of the
   same album revision, and an export manifest names the album token, every track's song revision and the engine
   version.
6. **Given** the Qt-free host without a persistent store, **When** any album command runs, **Then** it is refused with
   exit 7 `studio.host.no_persistent_store`.

### Edge Cases

- Revision token that exists on another branch than `--branch`: `--revision` wins and `--branch` with `--revision`
  together is a usage error (as `studio snapshot`).
- A revision with no notes: MIDI and project export still work; an empty MusicXML or MIDI byte stream is an export error
  (exit 6), never an empty file.
- Archive on the Qt-free host or with `--input`: refused with exit 7 (`studio.host.no_persistent_store`) because an
  archive is made from a persistent song workspace.
- `--seeds` with a duplicate, zero, non-number or more than 100 seeds: usage error (exit 2).
- Album with no tracks: `check` reports not applicable rules and `export` is refused (album store error, exit 5).
- Album tracks without a song version: palette result `not_applicable` for that track.
- An output folder inside the project directory: refused with exit 7.
- `--mgl` together with `--project` or `--input`: usage error (exit 2).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The commands `studio export`, `studio analyze`, `studio metrics`, `studio album create`, `studio album
  add-track`, `studio album order`, `studio album check` and `studio album export` MUST be registered in the one studio
  command table, follow the R6-061 envelope and exit-code table (no new exit code), appear in the command catalog with
  closed parameter schemas, result schemas, side effects and run examples, and add nothing to the legacy `midigenesis`
  executable.
- **FR-002**: Export, analyze and metrics MUST address one revision: `--revision <token>` (any revision of the
  workspace) or the head of `--branch` (default `main`); the result MUST name the revision token, the content hash and
  the score hash of the addressed revision.
- **FR-003**: `studio export` MUST write, for the addressed revision, the bytes the studio writes for it: `mid` the song
  MIDI file, `musicxml` the score MusicXML, `mgproj` the project file, `package` the production bundle with the studio's
  default options, `archive` the portable archive (transcripts and local-only drafts excluded) of the persistent
  workspace holding the revision.
- **FR-004**: Every export MUST write an export manifest beside its files with schema `mg.studio.export_manifest/1`,
  the format, the revision token, the content hash, the score hash, the engine version and every written file (name,
  bytes, SHA-256); the manifest MUST contain no absolute path and no time stamp, so exporting the same revision twice
  gives byte-identical manifests (archive: the archive file itself carries its own creation time and id, so only the
  `mid`, `musicxml`, `mgproj` and `package` outputs are byte-reproducible).
- **FR-005**: Outputs MUST go only to the `--out` folder outside the project directory; an existing file is refused
  without `--overwrite` (exit 7); `--dry-run` writes nothing and says so (`written: false`): for `mid`, `musicxml`
  and `mgproj` the result still gives the bytes and SHA-256 the file would have; for `package`, `archive` and the album
  export (folders or archives produced by their own writers) it lists the planned names only, with null sizes and
  hashes.
- **FR-006**: `studio analyze --all` MUST list every registered metric of the metric registry once, in registry order,
  with id, family, kind, value, raw value, units, confidence, unknown flag and explanation, plus the registry size and
  the interpretation `diagnostic, not quality`; it is the only registry-wide analyze command of Round 6.
- **FR-007**: `studio analyze` without `--all` MUST list the baseline metric set in the same entry shape and say
  `scope: baseline`; with `--all` it says `scope: all`.
- **FR-008**: An unknown or non-finite metric value MUST be output as JSON null with `unknown: true`; no analyze or
  metrics output may print 0 for an unknown value.
- **FR-009**: `studio metrics` MUST print a compact map metric id to value or null, the sorted list of unknown ids,
  the known count, the registry size and `diagnostic, not quality`.
- **FR-010**: `--seeds <list>` (comma-separated whole numbers 1..18446744073709551615 without spaces, unique,
  1 to 100 of them) on analyze and metrics MUST
  realise the revision's attached plan once per seed (or the MGL file given with `--mgl`) and report per-metric known
  and unknown counts, mean, SD and bootstrap interval (null when not computable), the seeds and each realisation's
  score hash. A revision without an attached plan MUST be refused with `studio.validation.no_plan` (exit 5).
- **FR-011**: `--mgl FILE` MUST analyze an MGL plan outside any workspace (realised with seed 1 unless `--seeds` is
  given), naming the file by last path component and SHA-256 only. On analyze and metrics `--mgl` opens the song like `--input`, so
  there it is a usage error together with `--project` or `--input` (`studio.usage.song`, exit 2); `album add-track`
  reads its `--mgl` plan with `--project`.
- **FR-012**: The album commands MUST use the album store of the workspace (one album per workspace, revisions as
  album events), act as the person, need a persistent project and refuse on hosts without one with
  `studio.host.no_persistent_store` (exit 7). `create` takes `--file ALBUM.json` or `--title` with `--keys`; `add-track`
  takes `--mgl FILE --id ID [--title] [--slot]`; `order` previews and with `--apply` stores; changes are prepared against
  `--album-base TOKEN`, default the album head read in the same command; a stale token is refused (exit 7).
- **FR-013**: `studio album check` MUST report `order` (every rule of the album's arc template with outcome and the
  numbers that decided it, violations, findings, key flow) and `palette` (per album track: pass when every pitched,
  non-drum track of its song uses a program listed in the bible palette, fail with the off-palette programs, or
  not_applicable when the palette is empty or the track has no song version; plus palette parts no track uses), and
  `result.outcome` `pass` or `fail` with exit 0.
- **FR-014**: `studio album export --out DIR` MUST write the album store's export bundle (one `.mid` and `.mgl` per
  track plus the album's `manifest.json`) byte-identical to the album store export of the same album revision, plus the
  export manifest naming the album token, every track's song revision and the engine version; `--album-revision TOKEN`
  selects an earlier album revision for `check` and `export`.
- **FR-015**: All commands MUST be offline (no provider, no network, no process launch), 0 USD, and never write the
  workspace except the album changes of FR-012; exports are derivatives and never change a revision. As no provider is
  contacted, there is no request to resend and no provider to switch to; no credentials are read or written.

### Key Entities

- **Revision address**: revision token or branch head; content hash, score hash.
- **Export manifest**: schema, format, revision token, content hash, score hash, engine version, files (name, bytes,
  SHA-256).
- **Metric report entry**: id, family, kind, value or null, raw or null, units, confidence, unknown, explanation.
- **Seed report**: seeds, realisation score hashes, per-metric known/unknown counts and statistics.
- **Album check**: order rules, palette results, outcome.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For a fixture revision, 100% of exported `mid`, `musicxml`, `mgproj` and `package` files are
  byte-identical to the studio export of the same revision, and a second export gives byte-identical files and
  manifests.
- **SC-002**: `analyze --all` lists exactly as many metrics as the registry holds (the same ids, in order) on both
  studio hosts.
- **SC-003**: 0 unknown metric values are printed as 0 across analyze, analyze --all, metrics and seed reports.
- **SC-004**: `album check` reports both a palette and an order result in 100% of runs on an album with tracks, and a
  planted off-palette program is reported as a palette failure.
- **SC-005**: The named tests `core.r6_studio_album`, `core.r6_studio_export_manifest` and `cli.r6_studio_analyze` pass:
  `ctest --preset windows-msvc-release -R "^(core\.r6_studio_album|core\.r6_studio_export_manifest|cli\.r6_studio_analyze)"`.
  Evidence: the `cli.r6_studio_analyze` transcript (`r6_studio_analyze_transcript.txt` in the test's work folder,
  copied to `.autonomy/evidence/MG-691/`) and the export manifests it writes.

## Assumptions

- The studio export functions are those of mg_core the studio calls: song MIDI as the production MIDI song file (equal
  to the default SMF writer), score MusicXML, project text, production bundle with default options and no compose
  request (a workspace revision stores none), portable archive with default policy.
- File stem of single-song exports is `song` (`song.mid`, `song.musicxml`, `song.mgproj`, `song.mgarchive`, folder
  `song/` for the package), the manifest is `song.<format>.manifest.json`; the album manifest is
  `album.export.manifest.json`.
- The baseline metric set is the legacy default analyze set (39 metrics).
- Package audio is rendered by the built-in oscillator backend (a FluidSynth backend is a Qt-layer choice of the
  studio; the CLI never loads it).
