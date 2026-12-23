# MidiGenesis lab

This folder is the project's research and engineering notebook. It holds the research paper and its evidence, the preregistered experiments (written down before they were run), engineering plans and records, and smaller studies. Product documentation for users is outside this folder, starting at [../README.md](../README.md). Everything here stays at its current path, because tools, tests and frozen records (files that may no longer change) read these files by name. Short forms are explained in the [list at the end](#short-forms-and-terms).

| You want to | Go to |
|---|---|
| Read the research paper and its evidence | [paper/README.md](paper/README.md) (reader guide) |
| See the strongest criticism of the paper | [research-review.md](research-review.md) (advisory review, 2026-12-07) |
| See the preregistered Round 6 experiments | [round6/experiments-r6.md](round6/experiments-r6.md) (frozen; never edited after its freeze) and [paper/v2/](paper/v2/README.md) (grading rules, pre-run notes) |
| See the designs for a later study | [paper/candidate-studies.md](paper/candidate-studies.md) and [round7/study-draft.md](round7/study-draft.md) (proposals, not results) |
| See how engineering is organised | [engineering/README.md](engineering/README.md). Open work and its state are in [.autonomy/ledger.json](../../.autonomy/ledger.json) on `main`; the state column of the older plan [engineering/autocreator.md](engineering/autocreator.md) is out of date |
| Find developer references | [reference/README.md](reference/README.md) |
| Find example songs and guides | [songwriter-guide.md](songwriter-guide.md), [engine-cookbook.md](engine-cookbook.md), `songs/`, `songs2/`, `ep-pilot/` |
| Run the generator discovery lab | the guide below (MG-255), with its cycles in `cycles/` |
| See how the agents and the cleanup are organised | [agents/README.md](agents/README.md), [process/](process/scripts-consolidation-plan.md), [clean.md](clean.md) |

Early lab notes at this level are dated records from Rounds 4 and 5 (two earlier work periods of the project). They are kept at their paths because gated specs (feature descriptions that already passed the project's checks) and tools cite them:

| File | Status |
|---|---|
| [engineering-plan.md](engineering-plan.md) | historical: research proposals of 2026-12-02; open work is in [.autonomy/ledger.json](../../.autonomy/ledger.json) on `main` |
| [production-strategy.md](production-strategy.md), [ai-songwriting-agenda.md](ai-songwriting-agenda.md) | design: song and album strategy and research agenda (2026-12-02 to 12-05) |
| [mcp-trial.md](mcp-trial.md), [engine-cookbook.md](engine-cookbook.md) | measured: one MCP-only trial and one offline engine sweep (2026-12-02) |
| [literature-llm-composition.md](literature-llm-composition.md) | design: early literature note; the paper's literature records in [paper/evidence/literature/](paper/evidence/literature/README.md) supersede it |
| [pipeline-map.md](pipeline-map.md) | historical: map of the production tools at main `a52136ad` |
| [songwriter-guide.md](songwriter-guide.md) | design: draft guide for an AI songwriter using MidiGenesis |

Status labels used across the lab: *measured* (a run record exists), *design* (rationale or literature), *planned* (registered or proposed, not run). Reviews in `paper/` are simulated, AI-assisted passes, not human peer review, and no human listening study was run. A file inventory with owners and reference counts is in [process/cleanup-2026-12/lab-inventory.csv](process/cleanup-2026-12/lab-inventory.csv).

**Source cache (owner decision, 2026-12-07).** The source documents behind the paper are PDFs, full texts in other formats than PDF, and the text extracted from them. They are never committed here, because many are copyrighted. Their single copy is the private repository MG-doc. On Windows, `docs/lab/pdf` is a folder junction (a link that behaves like a folder) to the `pdf` folder of a local MG-doc clone. Records that name `docs/lab/pdf` therefore keep working. This repository ignores the whole junction (`docs/lab/.gitignore`). To set up a machine that has access:

```powershell
git clone https://github.com/Coastrnaut/MG-doc.git C:\GIT\MG-doc
cmd /c mklink /J C:\GIT\MidiGenesis\docs\lab\pdf C:\GIT\MG-doc\pdf
```

`mklink /J` needs no administrator rights. If `docs/lab/pdf` already exists as a plain folder, first check that every file in it is in MG-doc with the same bytes, then remove the folder. `paper/tools/downloads.py` and `paper/tools/build_sources.py` stop with these steps when the folder is missing. They never create it. `downloads.py` adds new files to MG-doc's `index.csv` and prints the git commands to commit and push MG-doc.

---

# Generator discovery lab (MG-255)

The discovery lab looks for note material whose measured properties fall inside stated bands (a lowest and a highest value). It asks which registered strategy (note-writing engine),
parameter values and seed (start number for the random choices) produce it. It asks this in a reproducible and bounded way. It is a research notebook for the
generator catalog, not a judge of quality. Every number is a measurement of generated note data against a band
chosen in advance. No listening is performed or implied.

API (the functions a program can call): `midigenesis/generators/discovery_lab.h` (Qt-free `mg_core`, the core library without the window toolkit Qt). Tool: `lab_tool` (Qt-free).

## A research cycle

1. **Brief** (`cycles/<id>/brief.json`, schema `midigenesis.lab.brief` v1). It states the question, hypothesis, author and target
   bands. A band is given explicitly as `{metric, low, high}` on the normalized 0..1 scale, or as `{calibratedStyle, metrics}`. The second form takes its bands from
   the MG-273 calibration of the project's synthetic reference pieces. The brief also states a search space (explicit strategy ids
   and/or `category`, `role`, `maxStrategies`, `samples`, `seeds`), a sampling `seed`, `bars` and a `budget`.
2. **Candidate batch.** Strategies are sorted by id. For each strategy, parameter sample 0 is the declared defaults.
   Samples 1..k-1 are drawn uniformly inside the declared ranges, from a random stream named by brief, strategy and sample.
   A parameter gets a whole number when its range and default are whole numbers. Opt-in switches keep their default. Strategies without parameters use the defaults only. Every
   sample is run with every listed seed, in that order, until the budget is reached. Candidates are data
   (strategy, parameters, seed) only.
3. **Checks.** When an engine refuses and gives a reason code, the candidate is recorded as `refused`. Notes must have positive durations, pitches 0..127,
   velocities 1..127 and lie inside the span; otherwise the candidate is `invalid`. A second run must be identical, or the candidate is `unstable`.
   Provenance (the record of how the notes were made) must be complete; otherwise the candidate is `invalid`.
4. **Measurement and ranking.** Each valid candidate becomes a single-track composition in the catalog fixture
   context (D minor, 128 BPM, 4/4, i-VI-III-VII). It is measured with the registered symbolic metrics (computed from the notes, not from sound). Bands become
   MG-274 `target` objectives. Candidates are ranked by Pareto fronts. A candidate is in the first front when no other candidate is at least as close to the bands on every objective and closer on at least one. The next front is found in the same way among the candidates that are left. Two candidates are not compared when either has an unknown value (it is never read as 0). Inside a front, the weighted mean of the known values decides the order first.
5. **Shortlist.** Candidates are taken in rank order. A candidate is skipped when it is closer than the MG-253 near-duplicate distance (0.20) to one already
   chosen. The shortlist holds at most 5.
6. **Report** (`report.json`, `report.md`). It holds everything above with provenance and fingerprints (hashes of the notes). A cycle is
   **successful** when at least one valid candidate lies inside every band; otherwise it is reported as not
   successful.
7. **Review** (`review.json`, schema `midigenesis.lab.review`). It holds a reviewer statement and one decision per named
   candidate (`promote` or `reject`) with a note. The committed reviews were written by the implementing agent
   during an autonomous run and say so; they are not owner approvals.
8. **Promotion** (`promoted.json`, schema `midigenesis.lab.promoted`). Only candidates with a promote decision are taken. They must be shortlisted,
   in-band (inside every band), valid candidates of successful cycles; otherwise the promotion is refused. Promoted presets are data in this folder. Nothing in the product
   reads them implicitly. The catalog, registry, defaults, fixtures and round-1 baseline never change.

## Isolation and safety

- The lab never loads or runs code, launches processes or contacts a model or the network.
- Briefs, reviews and promoted collections may hold only known keys. Unknown keys are refused (`lab.unknown_key`). Keys
  named `code`, `script`, `command`, `exec`, `shell`, `plugin`, `url` or `endpoint` are refused anywhere in a
  document (`lab.code_field`).
- Bounds: budget 1..256 evaluations, at most 32 strategies, 8 seeds, 8 parameter samples, 6 targets, 1..16 bars.
- "Claude-assisted" research is recorded only as the brief's `author`. A brief drafted with help from a model is
  still checked like any other data; the lab itself stays offline.

## Commands

```
lab_tool run docs/lab/cycles/<id>/brief.json [--out-dir DIR]   # writes report.json and report.md
lab_tool promote .                                              # rebuilds docs/lab/promoted.json from reviews
lab_tool check .                                                # CTest catalog.discovery_lab
lab_tool selftest                                               # CTest catalog.discovery_lab_negative
```

`check` reruns every committed brief and requires `report.json` and `report.md` to match byte for byte. It recomputes the
promotions from the reviews and compares them with `promoted.json`. It reproduces every promoted preset's fingerprint and
confirms that the catalog fixtures of promoted strategies are unchanged. It requires at least five successful cycles.

## Committed cycles

| Cycle | Question (short) | Result | Promoted |
|---|---|---|---|
| `c01_lead_pop_bands` | melody lead lines in the pop_rock range and leap-ratio bands | not successful: single-line range below the whole-arrangement band | - |
| `c02_bass_common_practice` | bass lines in the common_practice interval and chord-tone bands | not successful: chord-tone ratio of a bass line alone is 1.0 or about 0.75 | - |
| `c03_drums_electronic` | drum patterns in the electronic syncopation and onset-entropy bands | not successful: no pattern met both bands | - |
| `c04_sequence_stepwise` | stepwise integer-sequence lead lines (explicit bands) | successful | `c04_sequence_stepwise-012` |
| `c05_arpeggio_register` | chord-tone-led compact arpeggios (explicit bands) | successful | `c05_arpeggio_register-000` |
| `c06_lead_leap_band` | follow-up to c01: leap-ratio band alone | successful | `c06_lead_leap_band-022` |
| `c07_bass_interval_band` | follow-up to c02: mean-interval band alone | successful | `c07_bass_interval_band-006` |
| `c08_drums_syncopation_band` | follow-up to c03: syncopation band alone | successful | `c08_drums_syncopation_band-012` |

The unsuccessful cycles are kept on purpose. They record that bands calibrated on whole multi-track arrangements
(MG-273) do not transfer to a single track for range, chord-tone ratio and onset entropy. The follow-up cycles test
the hypotheses in separate parts, with bands that are properties of a single line.

## Sources

These sources gave the method only. S numbers are entries of the [source register](engineering/research/source-register.md). S043 and S051: generate-and-test loops in algorithmic composition. S044:
classes of generation systems by function. S063: report what a system does for creators instead of proxy quality
claims. Ranking reuses MG-274 (S111); diversity reuses MG-253 (S032). No new sources, no copied music.

## Short forms and terms

| Term | Meaning |
|---|---|
| MG and a number | an engineering feature; the list is `.autonomy/ledger.json` on `main` |
| MCP | Model Context Protocol, the way an AI assistant calls the program's musical tools |
| preset | here: an engine with the parameters, seed and length that give the same notes again |
| fixture | a small fixed example for tests: the input they use, or the stored output they compare against |
| BPM | beats per minute, the tempo |
| i-VI-III-VII | a chord sequence, written as scale steps in Roman numerals; a small numeral is a minor chord |
| chord-tone ratio | of the pitched notes that start on a beat, the share that belong to the chord of that moment |
| leap ratio | the share of melody moves that are leaps (a fourth or more) |
| onset entropy | how evenly the note starts are spread over the places in the bar; low means that few places are used |
| syncopation | how much the notes fall on weak places of the bar |
