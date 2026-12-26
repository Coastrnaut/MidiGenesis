# Feature Specification: a campaign job's seed is named as having no effect, or refused (MG-4138)

**Feature Branch**: `fix/album-job-faults` (no branch of its own)

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-4138 (re-check on 37b6567bed): seeds 11 and 12 with the same `evolutionSeed` give the same file; only
`evolutionSeed` counts. Confirmed by reading at fb5dd0b012: the campaign runner gives each job's `evolutionSeed` to the
evolution, and the evolution replaces the job's request seed by its own seed for every candidate, so a job's `seed` never
counts (the code places are listed in plan.md). The build guide shows both fields without saying so. Lead ruling
(2026-12-22): version 1 files run as today, byte for byte, and say that `seed` has no effect; version 2 refuses `seed`
beside `evolutionSeed`. Today a campaign file of any version other than 1 is refused (`campaign.bad_version`, exit 4), so
version 2 is new.

## Clarifications

### Session 2026-12-22

- Q: Does version 2 refuse a job's seed only when evolutionSeed is also given? → A: No, always: without evolutionSeed the job
  uses evolutionSeed 1 and the seed would again be silent. The message names evolutionSeed in both cases.
- Q: Where does the version 1 note appear in the run's output? → A: On standard error, one line per job, starting
  "campaign note: "; the standard output line `campaign status=...` stays as it is.
- Q: Which code and exit code does the version 2 refusal use? → A: `campaign.seed_ignored`, exit 5 (validation, as the other
  refused fields of a campaign file).
- Q: Do the checkpoint and the report change their version for a version 2 file? → A: No; both keep version 1, and the copy
  campaign.json carries the file's version.

### Session 2026-12-23

- Q: Which planted faults does SC-004 count? → A: The two of the test contract C-3 (v1_note, v2_refuse), plus the US1 AS4-AS5 faults caught by the parts both and v1_resume (reader acac, 2026-12-23, seed-versions.md CHK017, requirements.md #7 and #15).
- Q: What is User Story 4's acceptance scenario? → A: Given docs/guides/build.md, When read, Then it says evolutionSeed sets a job's songs, seed has no effect in version 1 (named in the run) and version 2 refuses it (reader acac, 2026-12-23, requirements.md #9).

### Session 2026-12-25

Checklist repair (requirements review of 2026-12-25, gate 6), wording only; reversible lead decisions, no one asked.

- Q: Where do the code places of the Input and the Assumptions go? → A: To plan.md (section "Code places read for the
  spec"); the spec keeps what they show in plain words. No requirement changes.
- Q: What are "the MG-986 pins" and "the guard (MG-4180)"? → A: The MG-986 pins are the ten recorded fingerprints (hashes)
  of the files that the small sample campaign writes, which an existing test compares on every run; the guard is the
  campaign's check that turns down a job's chosen song (MG-4180), after which the campaign goes on with the next job.
- Q: Why are User Stories 3 and 4 priority P2? → A: Neither changes what a person sees in a run: User Story 3 proves that
  jobs without `seed` keep their songs, and User Story 4 brings the guide in line; both matter once User Stories 1 and 2
  stand.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A version 1 file says that `seed` has no effect (Priority: P1)

A person runs `midigenesis campaign FILE --dir DIR` with a version 1 file whose job gives `seed` and `evolutionSeed`. The
run writes the same files with the same bytes as today (the report gains only `notes`), and both the run's output and `campaign_report.json` say, per job, that `seed`
has no effect and that `evolutionSeed` sets the job's songs.

**Why this priority**: today the field is silent; the person believes the seed counts.

**Independent Test**: a version 1 file with one job (`seed` 5, `evolutionSeed` 11) is run; the standard error output has the
note and the report's `notes` list names the job, seed 5 and evolutionSeed 11.

**Acceptance Scenarios**:

1. **Given** that file, **When** it is run, **Then** exit 0, the note is on standard error and in the report's `notes`.
2. **Given** a report of that run with `notes` removed (planted fault: today's silent field), **Then** the test rejects it.
3. **Given** a version 1 job without `seed`, **When** the file is run for the first time, **Then** there is no note for it
   (after a resume see scenario 5).
4. **Given** a version 1 job with its own `seed` 5 beside a `request` object, **When** it is run, **Then** the note names
   seed 5; a run without the note is rejected (planted fault).
5. **Given** a version 1 campaign stopped with `--max-jobs 1`, **When** it is resumed, **Then** the resumed run gives the
   note of the job with seed 5 on standard error and in the report; a resume without its note is rejected (planted fault).

### User Story 2 - A version 2 file refuses `seed` (Priority: P1)

A person writes `"version": 2`. A job that gives `seed` (the shorthand field or `request.seed`) is refused before anything
runs, with a message that names `evolutionSeed`.

**Independent Test**: a version 2 file with `seed` beside `evolutionSeed` exits 5 with `campaign.seed_ignored` and a message
naming evolutionSeed; no output folder content is written.

**Acceptance Scenarios**:

1. **Given** a version 2 job with `seed` 5 and `evolutionSeed` 11, **When** it is run, **Then** exit 5, code
   `campaign.seed_ignored`, the message names `evolutionSeed`, and the folder holds no campaign.json.
2. **Given** a version 2 job with `request.seed`, **Then** the same refusal.
3. **Given** the answer of a version 2 run that accepted `seed` silently (planted fault: today's silent field), **Then** the
   test rejects it.
4. **Given** a version 2 file without `seed`, **When** it is run, interrupted with `--max-jobs 1` and resumed, **Then** both
   runs succeed: its copy campaign.json says version 2 and holds no `seed`.

### User Story 3 - A job without `seed` gives the same bytes (Priority: P2)

A person who never wrote `seed` moves a campaign file from version 1 to version 2, or keeps an old version 1 file, and gets
exactly the songs they got before: the change touches only jobs that give `seed`.

**Why this priority**: it protects existing campaigns and their recorded songs, but it adds nothing a person sees; the note
and the refusal (P1) come first.

**Independent Test**: the same job without `seed` in a version 1 and a version 2 file gives the same best.mid; the MG-986
pins (the ten recorded fingerprints of the files the small sample campaign writes) are unchanged.

**Acceptance Scenarios**:

1. **Given** one job without `seed`, **When** it is run as version 1 and as version 2, **Then** the two best.mid files are
   byte for byte the same.
2. **Given** tests/fixtures/campaign_small.json, **Then** core.r7_campaign_identity passes with its pins unchanged.

### User Story 4 - build.md says what each field does (Priority: P2)

A person writing a campaign file reads the build guide and learns that `evolutionSeed` sets a job's songs and that `seed`
has no effect in version 1 and is refused in version 2.

**Why this priority**: the guide is where a person first meets the two fields, but the run itself already says it (P1), so
the guide follows.

**Independent Test**: docs/guides/build.md says that `evolutionSeed` sets a job's songs, that `seed` has no effect in a
campaign (version 1 says so in the run; version 2 refuses it), and describes version 2.

**Acceptance Scenarios**:

1. **Given** docs/guides/build.md, **When** read, **Then** it says evolutionSeed sets a job's songs, seed has no effect in
   version 1 (named in the run) and version 2 refuses it.

### Edge Cases

- Resume of a version 1 campaign reads the copy campaign.json, which (as today) holds each job's request with its seed; the
  resumed run therefore names the note for every job, also for one that gave no seed (it names the copy's seed, 1 by
  default). The note is true for each of them.
- A job may give `seed` itself and also a `request` object (with or without `request.seed`). Both places count: version 2
  refuses either, version 1 names each given value. The copy keeps only the request, so after a resume the note names the
  request's seed.
- A version 2 job rejected by the guard (MG-4180: the campaign's check that turns down a job's chosen song) writes a result.json without a request seed, like a finished job.
- Known limit (research reading B; lead 2026-12-22): the version 1 note is printed when the run ends, not before the first
  job, so a run that stops with a write fault or `campaign.job_failed`, or is killed, gives the note only on its resume.
  Printing it before the first job goes with the later id that checks each job's form before a campaign starts.
- Version 3 or any other unknown version stays refused as today (`campaign.bad_version`, exit 4).
- A version 2 job without `evolutionSeed` uses evolutionSeed 1 as in version 1; it may still not give `seed`.
- The checkpoint and the report keep their schemas and versions; only the report gains `notes`, written only when there is
  a note.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001** (AC-1): For a version 1 file, each job that gives `seed` (its own `seed`, also beside a `request` object, or
  `request.seed`) MUST get the note (on standard error as a line starting
  "campaign note: ") "job 'ID': seed S has no effect;
  evolutionSeed E sets this job's songs (campaign version 1)", on standard error and in `notes` of campaign_report.json,
  after the first run and after `--resume` alike.
- **FR-002** (AC-1): For a version 1 file (`"version": 1`, or no `version` key as today), campaign.json, checkpoint.json
  (apart from its measured times), every best.mid and every result.json (apart from its measured times) MUST be the same
  bytes as today; campaign_report.json changes only by `notes`. Standard output keeps its one `campaign status=` line.
- **FR-003** (AC-1): A version 2 file MUST refuse a job's `seed` (its own `seed`, also beside a `request` object, or `request.seed`, with or without
  `evolutionSeed`) with `campaign.seed_ignored` and the message "job 'ID': campaign version 2 has no job seed; remove
  'seed' (or request.seed): evolutionSeed sets this job's songs"
  (exit 5), before any file is written: the `--dir` folder then holds no campaign.json, checkpoint.json, jobs folder or
  campaign_report.json.
- **FR-004**: A version 2 file MUST be written to the copy campaign.json and each job's result.json without a request seed,
  so that its resume reads it back.
- **FR-005** (AC-2): A job without `seed` MUST give the same best.mid in version 1 and version 2.
- **FR-006** (AC-3): docs/guides/build.md MUST say what `seed` and `evolutionSeed` do in each version.
- **FR-007**: Each acceptance test MUST reject its planted fault. The check that judges a real run is also given a planted
  answer and must call it wrong: version 1, the real run's report with `notes` removed and its standard error without the
  note; version 2, an answer with exit 0, no message and a written campaign.json (as a silent accept would leave).
- **FR-008**: The tests run the `midigenesis campaign` command line offline on small synthetic campaign files.

### Key Entities

- **Campaign file version**: 1 (as today) or 2 (no job seed).
- **notes**: list of sentences in campaign_report.json, present only when not empty.

## Success Criteria *(mandatory)*

- **SC-001**: On a first run a version 1 file with `seed` gives 1 note per job that gives it, on both channels, also for
  a seed beside a `request` object; 0 notes for a job without `seed`. A resumed run gives the note again.
- **SC-002**: 3 of 3 version 2 spellings of a seed (shorthand, `request.seed`, own seed beside `request`) are refused with a message naming evolutionSeed; 0 files written.
- **SC-003**: The 10 MG-986 pins stay unchanged; version 1 and version 2 best.mid of a job without seed are equal.
- **SC-004**: 2 of 2 planted faults of cli.campaign_seed (v1_note, v2_refuse) are rejected, and the US1 AS4-AS5 faults by
  the parts both and v1_resume.

## Assumptions

- The seed has no effect because the evolution reseeds every candidate; making it count would change the pinned version 1
  bytes, which the ruling keeps.
- No pin covers campaign_report.json: the test core.r7_campaign_identity (MG-986) pins campaign.json, checkpoint.json
  without times, best.mid and result.json without times, and the script it runs copies a fixed list of report keys that
  does not include `notes`.
- Campaign kinds covered: every campaign file run with `midigenesis campaign` (run and `--resume`). Staged campaigns (which
  have their own `seed`) are not part of this.
- No provider, no network; the MGL schema and grammar are not changed.
