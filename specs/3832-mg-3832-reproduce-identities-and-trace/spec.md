# Feature Specification: Reproduce reports its identities, its trace and its limits (MG-3832)

**Feature Branch**: `feat/g-open-points`

**Created**: 2026-12-21

**Status**: Draft

**Input**: User description: "MG-3832 Reproduce: transform trace, separate identities, seed scope and a planted different build (AC-2 to AC-8 of MG-2635, extends the passed MG-670, source R8-362). Offline, no provider call."

## Clarifications

### Session 2026-12-21

Answered with documented defaults by the implementing agent (the lead's brief: ask nobody, record as reversible).

- Q: Where does the export manifest take the model request from, when the exporter sees only the song and not its project? → A: From the project's version record when the export runs on a project version; else from the model named in the song's own part records; else "not recorded".
- Q: Is the old combined outcome word removed? → A: No. It stays with its meaning (are the notes equal), and the three answers stand beside it. Output identity is identical, different or not compared exactly when the old word is reproduced, not reproduced or not compared.
- Q: Does a compile switch that the person sets by hand count against a fair replay? → A: Yes, when it differs from what the song stores; setting the stored value again does not.
- Q: May the archive check write anything? → A: Only a temporary unpacked copy, which is removed again, also after a failure. The song and the archive are not changed.
- Q: What makes two plans different in the comparison of hosted answers? → A: Their content hash. Results are different when their notes differ. Both counts are given.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Three answers instead of one verdict (Priority: P1)

A person or an agent replays the stored plan of a song and asks "did it reproduce?". One word is not enough: the notes may be equal although another build made the replay, or differ because the seed was not the recorded one. The report answers three questions apart from each other: are the notes the recorded ones (output identity), was this a fair replay of the record (replay validity), and does this program give the same notes when it runs the same replay again (invocation reproducibility).

**Why this priority**: one combined word hides the reason, and wrong conclusions about a changed build or seed follow.

**Independent Test**: replay a stored song with its own seed, with another seed, and after its record names another build; each answer changes on its own (`backlog.r8_362.ac02`, `backlog.r8_362.ac08`).

**Acceptance Scenarios**:

1. **Given** a stored song with a plan and a seed, **When** it is reproduced, **Then** the report says identical, valid and repeated, each with its evidence. (AC-1)
2. **Given** the same song and another seed, **When** it is reproduced, **Then** output identity is different, replay validity is invalid with the seed as the reason, and invocation reproducibility is still repeated. (AC-1)
3. **Given** a song whose version names another build, **When** it is reproduced, **Then** the build match is different, each differing value is listed with both sides, and replay validity is invalid because of the build, also when the notes are equal. (AC-7)

---

### User Story 2 - See what was done to the material (Priority: P1)

After a plan is compiled the writer wants to know how each part of the result was made: which engine wrote it, which theme was played and how it was changed (moved, inverted, cut off), where a fallback engine wrote a section and where a repair was made. The compile knows this, and the replay drops it today.

**Why this priority**: without the trace a reproduced song cannot be explained.

**Independent Test**: reproduce a plan with a theme in two sections, one of them developed, and an engine part; the report lists each step (`backlog.r8_362.ac03`).

**Acceptance Scenarios**:

1. **Given** a plan with a theme that is developed in one section, **When** it is reproduced, **Then** the trace lists for each part and section where the notes come from and what was done to them, in a fixed order. (AC-2)
2. **Given** the same plan and seed twice, **When** both are reproduced, **Then** the two traces are equal. (AC-2)

---

### User Story 3 - Know what the seed covers (Priority: P1)

The person reads a seed in a report and thinks that it brings back everything, also the plan that a language model wrote. The report and the export manifest say what the seed covers and what it does not, and they show the model request and the plan as two separate records.

**Why this priority**: a seed taken for more than it is leads to promises the program cannot keep.

**Independent Test**: a song whose plan came from a recorded model request and one whose plan was typed; both name the seed scope and keep the two records apart (`backlog.r8_362.ac05`).

**Acceptance Scenarios**:

1. **Given** any replay, **When** its report is read, **Then** it names the seed, where the seed comes from, what it governs and what it does not govern. (AC-4)
2. **Given** a plan that a model wrote, **When** it is reproduced, **Then** the model request (model, number of the audit record) and the plan (content hash, the version that saved it) are two records. (AC-4)
3. **Given** a plan without a recorded request, **When** it is reproduced, **Then** the model request reads "not recorded" and the plan is still named. (AC-4)
4. **Given** a song, **When** its package is exported, **Then** the reproducibility manifest holds the seed scope, the model request and the plan as three separate entries. (AC-4)

---

### User Story 4 - Two kinds of difference (Priority: P2)

A hosted model can give another plan each time it is asked. That is another kind of difference than a replay of one recorded plan that gives other notes. A researcher hands the report other recorded plans for the same request. The report compares them all under the same seed, settings and build, and gives each comparison its own label.

**Why this priority**: mixing the two kinds makes a stable program look unstable, or an unstable model look stable.

**Independent Test**: one stored plan and two other recorded plans (`backlog.r8_362.ac04`).

**Acceptance Scenarios**:

1. **Given** a recorded plan and other recorded plans, **When** it is reproduced with them, **Then** the replay is labelled "recorded plan reproduction" and the comparison of the plans "hosted variability", each naming what was held equal and what varied. (AC-3)
2. **Given** another plan that does not compile, **When** it is compared, **Then** it is listed as not comparable with the reason, and the replay's own answers do not change. (AC-3)
3. **Given** no other plan, **When** the song is reproduced, **Then** hosted variability reads "not measured". (AC-3)

---

### User Story 5 - Spread over seeds, and what it is not (Priority: P2)

The person wants to know how much the notes of the stored plan vary with the seed. The report compiles the stored plan with several seeds and gives the distribution, conditioned on that plan. It says in words that replaying one plan does not estimate how much a model's answers vary.

**Why this priority**: a replay that always gives the same notes is easily read as "the model is stable".

**Independent Test**: a plan with engine parts and a plan in which every note is written (`backlog.r8_362.ac07`).

**Acceptance Scenarios**:

1. **Given** a stored plan, **When** it is reproduced with a number of seeds, **Then** the report gives the seeds, the number of different results, the lowest and highest note count and the number of different results of each part, all under the plan's hash. (AC-6)
2. **Given** any replay, **When** its report is read, **Then** it says that the sampling spread of the model is not estimated, and gives no number for it. (AC-6)

---

### User Story 6 - The history behind the song (Priority: P2)

A song was archived. Later the person reproduces it from the working folder. Same notes on the same build do not prove that the history is the archived one. With the archive given, the report checks each archived version against the song: content, parents, author and the build that wrote it.

**Why this priority**: it is the only check that sees a record that was changed afterwards.

**Independent Test**: archive a song and reproduce it with the archive; then reproduce a song whose record of one version differs (`backlog.r8_362.ac06`).

**Acceptance Scenarios**:

1. **Given** a song and its own archive, **When** it is reproduced with the archive, **Then** the lineage is verified and the builds of the versions behind the plan are listed. (AC-5)
2. **Given** a song in which an archived version has another content, parent, author or build, **When** it is reproduced with the archive, **Then** the lineage is changed, the version and the value are named, and replay validity is invalid, also when the notes are equal. (AC-5)
3. **Given** no archive, **When** the song is reproduced, **Then** the song's own chain of versions is checked and the archive part reads "not checked". (AC-5)

### Edge Cases

- A plan file without a song: there is no record to compare with; replay validity is "limited" and names what is not known.
- Versions made after the archive are allowed; they are counted and do not change the verdict.
- An archive of another song: the lineage is changed, with that reason.
- An archive that cannot be read, or whose hashes do not match: the command is refused with the archive's own error; nothing is guessed.
- A version written before builds were recorded: build match "unknown", replay validity "limited".
- A seed of the distribution with which the plan does not compile: it is listed as failed and not counted as a result.
- An archive given with a plan file and no song, more than 16 other plans, or another plan above 1 MiB: refused as a usage error; nothing is replayed.
- A seed distribution over one seed has no spread: one result, equal lowest and highest note count.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The reproduce report MUST give output identity (identical, different, not compared), replay validity (valid, limited, invalid) and invocation reproducibility (repeated, not repeated) as three entries, each with its evidence.
- **FR-002**: Replay validity MUST list its checks (plan, seed, settings, build, lineage), each as met, failed or unknown with a reason. It is invalid when a check failed, limited when none failed and at least one is unknown, else valid. The checks are:
  - plan: met when the replayed plan is the one stored with the song's version; unknown for a plan file without a song.
  - seed: met when the seed is the one stored with the song; failed when it is another; unknown when none is stored.
  - settings: met when the stored compile settings are used; failed when one was replaced by another value; unknown for a plan file without a song.
  - build: met, failed or unknown when the build match reads same, different or unknown.
  - lineage: met when every version that was checked agrees; failed when the lineage is changed; unknown when there is no song.
- **FR-003**: Invocation reproducibility MUST come from running the same replay twice and comparing all bytes of the result. The entry MUST say that it covers this program on this machine only.
- **FR-004**: The transform trace MUST survive the replay and MUST list, for each part and section, the origin of the notes, the operation and the number of notes, plus each fallback and each repair, in a fixed order.
- **FR-005**: The report MUST label the replay of the recorded plan and the comparison of other recorded plans differently, naming for each what is held equal and what varies, and giving the number of different plans (by content hash) and of different results. The other plans MUST be compiled with the same seed, settings and build. The report MUST say that it cannot check that the plans answer the same request.
- **FR-006**: The report MUST name the seed, its source (stored with the song, given, default), what it governs and what it does not govern. It governs the notes that the engines draw for the stored plan, and the small moves of a stored drum feel. It does not govern the text of the plan, the answer of a model, notes that are written in the plan, or the result of another build.
- **FR-007**: The report MUST hold the model request and the plan as separate records; the request reads "not recorded" when no version names one.
- **FR-008**: The reproducibility manifest of an export MUST hold the seed scope, the model request and the plan as separate entries. The model request comes from the version record of the project, else from the model named in the parts of the song, else it reads "not recorded".
- **FR-009**: The report MUST check the chain of versions from the replayed one to the first and, when an archive is given, every archived version against the song. Any difference MUST make the lineage "changed" and name the version and the value.
- **FR-010**: The report MUST give the distribution over seeds conditioned on the stored plan, for eight seeds unless the person asks for another number from 1 to 64, and MUST always state that replay does not estimate the sampling spread of a model.
- **FR-011**: When the recorded build differs from this one, the build match MUST read "different" and each differing value MUST be named with both sides.
- **FR-012**: Everything MUST work offline without a provider call, MUST read only (an archive is unpacked into a temporary copy that is always removed), and MUST keep every existing field, outcome and exit code of the report. The report MUST NOT hold prompt text, answers of a model, keys or folder paths; of a model request it names only the model and the number of the audit record.

### Key Entities

- **Identity answers**: the three entries of FR-001, each a state and its evidence.
- **Trace step**: part, section, bar, origin, operation, number of notes.
- **Seed scope**: seed, source, what it governs, what it does not govern.
- **Lineage result**: state, number of versions checked, differences, builds seen.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In three planted situations (as recorded, other seed, other build) exactly the expected answers change (`backlog.r8_362.ac02`, `backlog.r8_362.ac08`).
- **SC-002**: The note counts of the trace steps add up to the notes of the test song, and the developed theme names its development (`backlog.r8_362.ac03`).
- **SC-003**: Both labels occur in one report, with the number of different plans and of different results (`backlog.r8_362.ac04`).
- **SC-004**: The report and the manifest name the seed scope and hold the request and the plan apart, with and without a recorded request (`backlog.r8_362.ac05`).
- **SC-005**: One changed value in one archived version is found and named (`backlog.r8_362.ac06`).
- **SC-006**: A plan of written notes gives one result for all seeds, an engine plan more than one, and no number is given for the model's spread (`backlog.r8_362.ac07`).
- **SC-007**: The existing reproduce tests pass unchanged, and the song's stored content is the same before and after a replay with every option, without any network code involved (`backlog.r8_362.ac02`, `backlog.r8_362.ac06`).

## Assumptions

- The trace is rebuilt from the plan, the seed and the stored settings each time. It is not written into the song, because that would change every stored song.
- "The studio" of AC-4 is the studio command family, where reproduce lives. The window has no reproduce view, and adding one is out of scope.
- The agent tool that replays plan text without a song keeps its answer.
- Depends on MG-670 (replay), MG-645 (recorded builds), MG-390 (history description), MG-1236 (recorded model request) and MG-2635 (the version that saved the plan).
