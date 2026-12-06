# Feature Specification: Lab command surface for library-only capabilities

**Feature Branch**: `feat/mg-695-743-album-dedup-lab` (MG-720, R6-011)

**Created**: 2026-12-06

**Status**: Draft

**Input**: User description: "MG-720 (R6-011) Lab command surface for library-only capabilities. Why: theme T2 (Research
instruments in CLI and MCP); informs paper reason C14-R3 (moves no claim reason). Who: people and agents using the
MidiGenesis CLI and experiment runners. What must be true when done: library-only capabilities become reachable for
experiments (G2). Failure that must be detectable: a capability still needs a test binary to run."

## Clarifications

### Session 2026-12-06

- Q: Is the lab command family a stable interface? → A: No. Marked experimental (research commands) in its help text;
  not part of the user guide.
- Q: Do lab commands call a provider? → A: None; offline only.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound
  connections, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Run an offline benchmark arm from the CLI (Priority: P1)

An experiment runner needs the offline arms of the MG-286 comparative benchmark (A0, A1, A2, A3) and the two
parser-only stand-ins of the X8 study (P-text, P-hint) for a prompt and a seed, without building or running a test
binary, so that the E-series experiments can regenerate and compare arm outputs on the evidence build.

**Why this priority**: the arms are today reachable only through a test tool; several registered experiments (E02,
E56) and the X8 re-analysis need them from the CLI.

**Independent Test**: `cli.r6_studio_lab_commands` runs every arm twice for fixed prompts and seeds.

**Acceptance Scenarios**:

1. **Given** a prompt and a seed, **When** the arm A0, A1, A2 or A3 is run twice, **Then** both runs print the same
   JSON: the compiled constraint set (including the parsed genre), the realised MIDI file's sha256 and a manifest
   naming arm, prompt, seed and engine version.
2. **Given** the arm P-text with a prompt and a seed, **When** it is run, **Then** the realised MIDI bytes equal those
   of the matching `midigenesis generate --prompt TEXT --seed S` call on the same build; P-hint additionally passes
   the prompt's tempo hint and, when the genre hint names a preset, that preset, and equals the matching generate call
   with those options.
3. **Given** the recorded MG-286 comparative report and a build, **When** the A0 arm is replayed for every recorded A0
   cell, **Then** each cell reports `match` (same MIDI sha256) or `drift` (recorded and realised sha256 both named);
   when the recorded report is not present the comparison reports `not_available` instead of passing.
4. **Given** an unknown arm name, **When** it is run, **Then** the command exits 2 (usage) and prints nothing as a result.

---

### User Story 2 - Plant, detect and rank from the CLI (Priority: P1)

An experiment runner needs to generate planted-transform fixtures, run the within-song motif finder and the
development detector, and rank a candidate pool with each ranker, from the CLI, so experiments E04, E11, E31, E32, E43,
E47 and E51 need no test binary.

**Why this priority**: these are the experiment capabilities found missing by RP-169 (U2-U4).

**Independent Test**: `cli.r6_studio_lab_plant_detect_rank`.

**Acceptance Scenarios**:

1. **Given** a song file, a transform, a level and a seed, **When** `lab plant` runs twice, **Then** both runs print
   byte-identical JSON naming the output song and the labels of every planted occurrence (type, track, bar, beat), and
   write the same output song bytes.
2. **Given** the planted output of scenario 1, **When** `lab detect --detector motif` runs on it, **Then** a match is
   reported at the labelled track and bar, and the JSON is byte-identical on a second run; `--detector development`
   prints its matches and its threshold.
3. **Given** a directory of candidate songs, **When** `lab rank` runs with each of pareto, composite, chebyshev and
   sweep, **Then** each prints the ranking and the objectives missing for any candidate, byte-identical twice.
4. **Given** an unknown transform, detector or ranker, **When** the command runs, **Then** it exits 2 (usage); a missing
   or unreadable input file exits 3 (io); an invalid level or seed exits 2.

---

### User Story 3 - Critic ablation, critique loop, QD search and retry runner from the CLI (Priority: P2)

An experiment runner needs the critic ablation, the critique loop with its ablation settings (including the MG-281
A1 refinement), the quality-diversity search and the retry runner (over the scripted fault-injection provider) from the
CLI, offline, with fixed seeds.

**Why this priority**: they complete the list of library-only capabilities; experiments use them after the P1 set.

**Independent Test**: `cli.r6_studio_lab_commands` runs each twice and compares the JSON byte for byte.

**Acceptance Scenarios**:

1. **Given** a song and a seed, **When** `lab critic-ablation`, `lab critique-loop`, `lab qd` or `lab retry` runs twice,
   **Then** both runs print byte-identical JSON with the capability's result and a manifest.
2. **Given** any lab command, **When** it runs, **Then** no outbound connection is made and no provider is contacted
   (the retry runner uses only the scripted offline fault-injection provider).

### Edge Cases

- A prompt that compiles to no usable constraints: the arm still realises (the engine defaults) and the manifest says
  which fields were defaulted by the compiler.
- A song file that does not parse or compile: exit 5 (validation) with the diagnostic code.
- A pool directory with no candidate songs: exit 5; candidates missing an objective are listed in `missing_objectives`,
  never silently scored.
- A planting refused by the transform suite (for example no source window): exit 5 with the suite's diagnostic.
- `--json` absent: the same result as text lines; tests use `--json`.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The studio CLI MUST offer `studio lab <capability>` for: `arm`, `plant`, `detect`, `rank`,
  `critic-ablation`, `critique-loop`, `qd`, `retry`, each with the studio JSON envelope and the studio exit codes
  (0 ok, 2 usage, 3 io, 5 validation; verdicts in `result.outcome`).
- **FR-002**: `lab arm --arm A0|A1|A2|A3|P-text|P-hint --prompt TEXT --seed N` MUST print the compiled constraint set
  (including the parsed genre), the realised MIDI sha256 and a manifest (arm, prompt, seed, engine version), and may
  write the MIDI file with `--out`.
- **FR-003**: P-text and P-hint MUST produce the same MIDI bytes as the matching `midigenesis generate` call.
- **FR-004**: `lab arm --replay REPORT` MUST compare every recorded A0 cell of an MG-286 comparative report with the
  realised A0 output and report `match` or `drift` per cell; a missing report is `not_available`.
- **FR-005**: `lab plant --transform T --level L --seed N --song F --out O` MUST plant through the one planted-transform
  generator (R6-018) and print the output path and labels {type, track, bar, beat}.
- **FR-006**: `lab detect --detector motif|development --song F` MUST run the within-song all-voices motif finder
  (R6-019) or the development detector (R6-016) and print matches {track, bar, span, score} and the threshold.
- **FR-007**: `lab rank --pool DIR --ranker pareto|composite|chebyshev|sweep` MUST rank the candidate songs of the
  directory with the existing rankers (R6-010) and print `ranking` and `missing_objectives`.
- **FR-008**: `lab critic-ablation`, `lab critique-loop` (with its ablation settings including the MG-281 A1
  refinement), `lab qd` and `lab retry` MUST run the existing library capabilities with a fixed seed and print their
  results.
- **FR-009**: Every lab command is deterministic: the same arguments give byte-identical JSON on every run.
- **FR-010**: Lab commands are marked experimental (research commands) in their help text and are not part of the user
  guide (not a stable interface); they have no `midigenesis` alias in Round 6.
- **FR-011**: Lab commands are offline: zero outbound connections, no provider call of any kind (the retry runner's
  provider is the scripted offline fault-injection provider), 0 USD; offline behaviour of the product is unchanged.
- **FR-012**: Each lab command is registered in the studio command catalog, the action audit and the coverage map like
  every studio command.

### Key Entities

- **Arm result**: arm, prompt, seed, constraint set, MIDI sha256, manifest.
- **Planting result**: output song, labels.
- **Detection result**: detector, matches, threshold.
- **Ranking result**: ranker, ranking, missing objectives.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 8 of 8 lab capabilities run from the CLI with no test binary, each byte-identical across two runs
  (`cli.r6_studio_lab_commands`).
- **SC-002**: P-text and P-hint give the same MIDI bytes as the matching generate call for every tested prompt.
- **SC-003**: A planted transform is found by `lab detect` at its labelled track and bar; plant, detect and rank are
  byte-identical twice; an unknown transform, detector or ranker exits 2 (`cli.r6_studio_lab_plant_detect_rank`).
- **SC-004**: 0 outbound connections in every lab test.

## Assumptions

- The recorded MG-286 report is local evidence (not committed); tests use a small committed report-shaped fixture for
  `--replay`, and the replay against the real report runs on the build that recorded it.
- Detection works on a song file (MGL) rather than a workspace revision id; a revision is exported to a file first.
- The retry runner uses the existing scripted fault-injection provider; no real provider is ever used.
