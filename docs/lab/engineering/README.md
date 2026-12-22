# Engineering records (docs/lab/engineering)

What this is: the index of the engineering records folder: plans, release and security records, the source register
and reports.
How to run it: nothing to run; open the record you need from the tables below.

This folder holds the engineering session's steering documents and records: the AutoCreator plan, the round
folders, release and security records, the research source register, protocol and benchmark data, and generated
reports. It is engineering-owned; the rest of `docs/lab/` belongs to the research session. Documentation for people
who use or build MidiGenesis stays in [docs/](../../README.md).

## Where to start

| You want | Go to |
|---|---|
| The Round 6 plan with the Round 7 amendment (every MG entry with scope and acceptance; the current state is in the ledger) | [autocreator.md](autocreator.md) |
| The Round 7 plan (stats parity, `mg_evidence`, experiment CLI, migration, harnesses, Linux; before the MG-769 freeze) | [rounds/round7/round7-plan.md](rounds/round7/round7-plan.md) |
| Round 6 feature entries with MG ids (generated) | [rounds/round6/round6-plan.md](rounds/round6/round6-plan.md) |
| The research Round 6 plan, prompts and preregistration (research-owned) | [../round6/round6-plan.md](../round6/round6-plan.md), [../round6/prompts.md](../round6/prompts.md), [../round6/experiments-r6.md](../round6/experiments-r6.md) |
| The equivalence checklist for Round 7 migrations (research-owned) | [../paper/v2/equivalence-checklist.md](../paper/v2/equivalence-checklist.md) |
| The execution ledger | [`.autonomy/ledger.json`](../../../.autonomy/ledger.json) (validate with `mg_ledger validate`) |
| Per-feature evidence and the owner review (generated) | [reports/feature-evidence.md](reports/feature-evidence.md), [rounds/round2/owner-review.md](rounds/round2/owner-review.md) |
| Release readiness and the quality gate (generated) | [release/release-readiness.md](../../../tests/resources/generated/engineering/release/release-readiness.md), [release/quality-gate.md](release/quality-gate.md) |
| Round 6 experiment results and their registry | [rounds/round6/results/README.md](rounds/round6/results/README.md) |
| Plan amendments waiting for the next window | [rounds/round6/amendment-queue.md](rounds/round6/amendment-queue.md) |

## Top-level folders and files

| Path | What it holds |
|---|---|
| [autocreator.md](autocreator.md) | AutoCreator plan of Round 6 plus its amendments; the Round 7 entries are the "Round 7" phases of section 7. Older plans are in `rounds/archive/`. |
| [benchmarks/](../../../tests/regression/benchmarks/) | Round 1 baseline and audit, Round 2 comparative tuning, performance baseline data. |
| [licenses-review/](licenses-review/) | Packaging review, license review register, `distribution-claims.json` (read by the distribution check). 2026-12-12: the packaging evidence files are lost; eleven claims must be proven again before any release. |
| [metrics-studies/](metrics-studies/) | Metric validity study (data and write-up), baseline audit, Round 2 metric families. |
| [owner-tools/](owner-tools/) | Owner-only helpers: a Hyper-V clean-VM script and DAW import checks (REAPER script, Ableton check). |
| [process/](process/) | Regression gates and CI evidence process (MG-570). |
| [protocol/](protocol/) | Preregistrations v1/v2, protocol index, prompt sets (tuning and holdout), blind-listening procedure, human-study status (not run). |
| [release/](release/) | Release readiness, quality gate, final reconciliation (scope, record, JSON), offline regression, packaging, CI verdicts. Release is on hold. |
| [reports/](reports/) | Generated feature evidence index. The Round 1 final report is in [closed-notes](rounds/closed-notes.md), the measured performance in [studies](metrics-studies/studies.md). |
| [research/](research/) | Source register: [source-register.md](../../../tools/repo_check/data/research/source-register.md) (readable) and `register/` (one line per source in `register/sources.jsonl`, one per feature in `register/feature-map.jsonl`; keep the feature lines, tools read them), Round 2 research and backlog, research-session runbook, and [the notes behind the studio and the song tools](research/studio-research-notes.md) (28 former pages of rounds 3 to 5; checks read their part). Older notes that name `research/sources.json`, `register/sources/` or `register/feature-map/` mean these two files; `register/header.json` names the last commit with one file per record. |
| [rounds/](rounds/) | One folder per round (below). |
| [Security](../../guides/privacy-security.md) | Security trust summary, threat model (generated from `threat-register.json`), threat register. |

## Round folders

| Path | What it holds |
|---|---|
| [rounds/archive/](rounds/archive/) | Archived AutoCreator plans for Rounds 1-5 and the retired Round 1 model candidates. Frozen as written: their links use the pre-move paths. |
| [rounds/round2/](rounds/round2/) | Generated Round 1 baseline reconciliation and generated owner review (the owner review covers every round). |
| [rounds/migrations.md](rounds/migrations.md) | What rounds 2 to 5 changed in running the repository, one section per round (project size limits, follow-up notes). |
| [rounds/round3/](rounds/round3/) | Studio 2.0: ADR, evaluation protocol and walkthroughs, [recorded measurements and gates of rounds 3 to 5](rounds/round3/performance/measured-results.md), seven screenshots, handoff, ledger append. The interface pages that checks read (capability map, glossary, keyboard, wireframes, inventory and more) are in [tools/repo_check/data/ux](../../../tools/repo_check/data/ux/), the design system in [tools/repo_check/data/design](../../../tools/repo_check/data/design/design-system.md), the list of edit paths in [edit-paths.md](../../../tools/repo_check/data/edit-paths.md). |
| [rounds/round4/](rounds/round4/) | AI-first studio: [round4-plan.md](rounds/round4/round4-plan.md), accessibility gate, screenshots list, page structure of the studio, handoff. |
| [rounds/round5/](rounds/round5/) | [round5-plan.md](rounds/round5/round5-plan.md), handoff, ledger append. |
| [rounds/round6/](rounds/round6/) | Paper v2 evidence pack: [round6-plan.md](rounds/round6/round6-plan.md) (generated), `ledger-append.json` and `ledger-amend-*.json` (data the ledger tool reads), `id-map.json`, contracts (theory, metrics, CLI; `*.frozen.json` are frozen), metric cards (generated), operator guides, red-team dispositions, results, evidence release, bench schema, claim-table rules (frozen), process rules, amendment queue. |
| [rounds/round7/](rounds/round7/) | [round7-plan.md](rounds/round7/round7-plan.md), the equivalence records of the moved experiments, the Track B (Linux/WSL reproduction) runbook and the research-opportunity backlog. |
| [rounds/closed-notes.md](rounds/closed-notes.md) | Closed working notes: Python-to-C++ inventory, Linux trial and fix briefs, one amendment window, two branch reviews, the Round 1 final report, the MIDI-for-Ableton plan, two small records. |
| [rounds/round8/](rounds/round8/) | [round8-plan.md](rounds/round8/round8-plan.md), the master plan (never edited), its two amendments, the [design questions and whole planning notes of open features](rounds/round8/design-questions.md), the first inventory draft, ledger append. |

## Generated files: do not hand-edit

Regenerate these with their tool; the header of each names it. Some headers still name a Python script from before
the C++ tooling (MG-836..869): where a C++ tool replaced it, that tool writes the same header; files whose generator
was retired (MG-867) are kept as records and are not regenerated.

- [reports/feature-evidence.md](reports/feature-evidence.md): `mg_ledger evidence`
- [rounds/round2/owner-review.md](rounds/round2/owner-review.md): `mg_ledger owner-review --write` (CTest `governance.owner_review` fails when stale)
- [rounds/round2/baseline.md](../../../tests/resources/generated/engineering/rounds/round2/baseline.md): `mg_ledger baseline report`
- [rounds/round6/round6-plan.md](rounds/round6/round6-plan.md): `mg_ledger` plan section
- [release/release-readiness.md](../../../tests/resources/generated/engineering/release/release-readiness.md): `mg_repo_check release-readiness write`
- [release/quality-gate.md](release/quality-gate.md): `mg_repo_check quality-gate run`
- [release/final-reconciliation.md](release/final-reconciliation.md) and its JSON: generator retired by MG-867, kept as the MG-301/MG-580 record
- [rounds/round3/ux/usability-baseline.md](../../../tests/resources/generated/engineering/rounds/round3/ux/usability-baseline.md): `mg_repo_check ux-baseline write`
- [rounds/round4/role-toolsets.md](../../../tests/resources/generated/engineering/rounds/round4/role-toolsets.md): `mg_repo_check role-toolsets-doc write`
- [rounds/round4/scripted-journeys.md](../../../tests/resources/generated/engineering/rounds/round4/scripted-journeys.md): `mg_repo_check round4-journeys --write`
- [rounds/round4/panel-reference.md](../../../tests/resources/generated/engineering/rounds/round4/panel-reference.md) and [rounds/round4/ux/ia-catalogue.md](../../../tests/resources/generated/engineering/rounds/round4/ux/ia-catalogue.md): from `ia-catalogue.json`
- [rounds/round6/metric-validity.md](../../../tests/resources/generated/engineering/rounds/round6/metric-validity.md): `mg_repo_check metric-validity-table write`
- [rounds/round6/metric-relations.md](../../../tests/resources/generated/engineering/rounds/round6/metric-relations.md) and [rounds/round6/mgl-diagnostic-quality.md](../../../tests/resources/generated/engineering/rounds/round6/mgl-diagnostic-quality.md): `mg_core_tests ... --write`
- [rounds/round6/mgl-error-taxonomy.md](../../../tests/resources/generated/engineering/rounds/round6/mgl-error-taxonomy.md), [rounds/round6/validity-summary.md](rounds/round6/validity-summary.md), [rounds/round6/results/registry.md](rounds/round6/results/registry.md)
- `rounds/round6/metric-cards/*.md`: `midigenesis_ws studio metrics card --all --markdown`
- [rounds/round6/evidence-release/](rounds/round6/evidence-release/) reports (`cli.md`, `citation-integrity.md` and JSON)
- [security/threat-model.md](../../../tests/resources/generated/engineering/security/threat-model.md): from `threat-register.json`
- [Round-1 benchmark audit](metrics-studies/studies.md#round-1-benchmark-audit-mg-141): generator retired by MG-867, kept as the MG-141 record

Frozen or hashed records are never edited, only superseded: `rounds/archive/`, `rounds/round6/claim-table-rules.md`,
`rounds/round6/contracts/*.frozen.json`, and every `ledger-append.json` / `ledger-amend-*.json` already applied.

## Move record (2026-12-03)

The move was made on 2026-12-03 (owner request: "the doc folder should have just files useful for the users and
developers, the lab folder holds all steering and other research documentation"). Every file was moved with
`git mv`, so `git log --follow` shows its history. Scripts, CTest, CMake, C++ test helpers, docs links and the ledger's
round-block paths were updated to the new locations. Historical evidence under `.autonomy/` and the Spec Kit
artifacts under `specs/` were left as written; they name the old paths as they were at the time.

### Mapping (old path -> new path)

441 files moved.

| Old path | New path | Why |
|---|---|---|
| `autocreator.md` | `docs/lab/engineering/autocreator.md` | Active AutoCreator plan (steering) |
| `docs/archive/` (6) | `docs/lab/engineering/rounds/archive/` | Archived round plans and retired model candidates |
| `docs/round2-owner-review.md` | `docs/lab/engineering/rounds/round2/owner-review.md` | Generated owner review (`ledger.py owner-review --write`) |
| `docs/round2-migration.md` | `docs/lab/engineering/rounds/migrations.md` | Round 2 activation record |
| `docs/round2-baseline.md` | `docs/lab/engineering/rounds/round2/baseline.md` | Generated Round 1 baseline reconciliation (`mg_ledger baseline report`) |
| `docs/round3/` (351) | `docs/lab/engineering/rounds/round3/` | Round 3 plan records, UX research, evaluation records, handoff |
| `docs/round4/` (23) | `docs/lab/engineering/rounds/round4/` | Round 4 plan, ledger-append manifest, handoff, UX catalogue |
| `docs/round5/` (10) | `docs/lab/engineering/rounds/round5/` | Round 5 plan, ledger-append manifest, research notes |
| `docs/release/` (10) | `docs/lab/engineering/release/` | Release readiness, quality gate, final reconciliation, packaging records |
| `docs/security.md` | `docs/guides/privacy-security.md` | Security trust summary (users: `docs/guides/privacy-security.md`) |
| `docs/security/` (2) | `docs/architecture/threat-register.json` | Threat model and threat register |
| `docs/research.md` | `docs/lab/engineering/research/research.md` | Research-session runbook |
| `docs/research/` (6) | `docs/lab/engineering/research/` | Source register, sources.json, Round 2 research and backlog |
| `docs/protocol/` (11) | `docs/lab/engineering/protocol/` | Preregistration, prompts, human-study protocol |
| `docs/benchmarks/` (5) | `tests/regression/benchmarks/` | Baseline and comparative benchmark data |
| `docs/final-report.md` | `docs/lab/engineering/rounds/closed-notes.md` | Round 1 final reconciliation report |
| `docs/performance.md` | `docs/lab/engineering/metrics-studies/studies.md` | Measured performance record |
| `docs/guides/feature-evidence.md` | `docs/lab/engineering/reports/feature-evidence.md` | Generated per-feature evidence index (`feature_evidence.py`) |
| `docs/metrics/validity-study.json`, `.md` | `docs/lab/engineering/metrics-studies/` | Metric validity study data (reproduced by `validity_tool`) |
| `docs/metrics/baseline-audit.md` | `docs/lab/engineering/metrics-studies/studies.md` | MG-257 metric audit record |
| `docs/metrics/round2-families.md` | `docs/lab/engineering/metrics-studies/studies.md` | Round 2 metric family rationale |
| `docs/licenses/packaging-review.md` | `docs/lab/engineering/licenses-review/packaging-review.md` | Packaging review and owner decisions |
| `docs/licenses/review-register.md` | `docs/lab/engineering/licenses-review/review-register.md` | License review register |
| `docs/licenses/distribution-claims.json` | `docs/lab/engineering/licenses-review/distribution-claims.json` | Claim register read by `distribution_check.py` |
| `docs/pdf/.gitignore` | `docs/lab/pdf/.gitignore` | Ignore rule for the research PDF cache (PDFs are never committed) |
| `docs/guides/owner-validation.md` | `docs/lab/owner/owner-validation.md` | Owner-only hardware and installation checks (read by `governance.owner_scripts`, `owner_walkthrough`, `final_reconcile`) |
| `docs/guides/listening-loop.md` | `docs/lab/owner/listening-loop.md` | Owner blind listening loop (`BLIND-LISTENING-R5` procedure) |
| `docs/guides/regression-and-ci.md` | [Build guide](../../guides/build.md#regression-and-ci) | Regression gates and CI evidence process (MG-570) |
| `docs/catalog/integration.md` | `docs/lab/catalog/integration.md` | Generated catalog integration report (MG-252; `catalog_tool integration-report`, `catalog.integration`) |
| `docs/catalog/semantic-diversity.md` | `docs/lab/catalog/semantic-diversity.md` | Generated multi-seed diversity report (MG-253; `catalog_tool diversity-report`, `catalog.semantic_diversity`) |

Kept in `docs/` because users or developers read them: `docs/licenses/THIRD_PARTY_NOTICES.md` (installed with the
package) and `docs/licenses/dependencies.json` (named in package manifests and the SBOM), the guides, MGL, MCP,
architecture, catalog, metrics catalog/registry/schema, production, evolution, process and samples.
`docs/lab/owner/owner-validation.md` is the owner's step-by-step guide; the ledger records of MG-299 and MG-351 cite it
as real-validation evidence (final reconciliation rule R5 checks its path and SHA-256), so the move needs a matching
ledger path and hash update by the lead. It still names `docs/licenses/packaging-review.md`, now at
`docs/lab/engineering/licenses-review/packaging-review.md`.

### Notes

- The ledger's round blocks keep `plan: autocreator.md` as the name of the active plan; the file itself is
  `docs/lab/engineering/autocreator.md`. The historical lookups `git show <rev>:autocreator.md` in the migration
  checks still read the root path at those old revisions.
- Records inside `.autonomy/ledger.json` features (notes, divergences, real-validation evidence paths) are covered by
  the baseline digests and were not edited.
- No tracked files were deleted: the stale-looking logs under `.autonomy/logs/` are historical evidence and stay.
