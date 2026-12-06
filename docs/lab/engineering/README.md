# Engineering records (docs/lab/engineering)

This folder holds the engineering session's steering documents and records: the AutoCreator plan, the round
folders, release and security records, the research source register, protocol and benchmark data, and generated
reports. It is engineering-owned; the rest of `docs/lab/` belongs to the research session. Documentation for people
who use or build MidiGenesis stays in [docs/](../../README.md).

The move was made on 2026-12-03 (owner request: "the doc folder should have just files useful for the users and
developers, the lab folder holds all steering and other research documentation"). Every file was moved with
`git mv`, so `git log --follow` shows its history. Scripts, CTest, CMake, C++ test helpers, docs links and the ledger's
round-block paths were updated to the new locations. Historical evidence under `.autonomy/` and the Spec Kit
artifacts under `specs/` were left as written; they name the old paths as they were at the time.

## Mapping (old path -> new path)

441 files moved.

| Old path | New path | Why |
|---|---|---|
| `autocreator.md` | `docs/lab/engineering/autocreator.md` | Active AutoCreator plan (steering) |
| `docs/archive/` (6) | `docs/lab/engineering/rounds/archive/` | Archived round plans and retired model candidates |
| `docs/round2-owner-review.md` | `docs/lab/engineering/rounds/round2/owner-review.md` | Generated owner review (`ledger.py owner-review --write`) |
| `docs/round2-migration.md` | `docs/lab/engineering/rounds/round2/migration.md` | Round 2 activation record |
| `docs/round2-baseline.md` | `docs/lab/engineering/rounds/round2/baseline.md` | Generated Round 1 baseline reconciliation (`mg_ledger baseline report`) |
| `docs/round3/` (351) | `docs/lab/engineering/rounds/round3/` | Round 3 plan records, UX research, evaluation records, handoff |
| `docs/round4/` (23) | `docs/lab/engineering/rounds/round4/` | Round 4 plan, ledger-append manifest, handoff, UX catalogue |
| `docs/round5/` (10) | `docs/lab/engineering/rounds/round5/` | Round 5 plan, ledger-append manifest, research notes |
| `docs/release/` (10) | `docs/lab/engineering/release/` | Release readiness, quality gate, final reconciliation, packaging records |
| `docs/security.md` | `docs/lab/engineering/security/security.md` | Security trust summary (users: `docs/guides/privacy-security.md`) |
| `docs/security/` (2) | `docs/lab/engineering/security/` | Threat model and threat register |
| `docs/research.md` | `docs/lab/engineering/research/research.md` | Research-session runbook |
| `docs/research/` (6) | `docs/lab/engineering/research/` | Source register, sources.json, Round 2 research and backlog |
| `docs/protocol/` (11) | `docs/lab/engineering/protocol/` | Preregistration, prompts, human-study protocol |
| `docs/benchmarks/` (5) | `docs/lab/engineering/benchmarks/` | Baseline and comparative benchmark data |
| `docs/final-report.md` | `docs/lab/engineering/reports/final-report.md` | Round 1 final reconciliation report |
| `docs/performance.md` | `docs/lab/engineering/reports/performance.md` | Measured performance record |
| `docs/guides/feature-evidence.md` | `docs/lab/engineering/reports/feature-evidence.md` | Generated per-feature evidence index (`feature_evidence.py`) |
| `docs/metrics/validity-study.json`, `.md` | `docs/lab/engineering/metrics-studies/` | Metric validity study data (reproduced by `validity_tool`) |
| `docs/metrics/baseline-audit.md` | `docs/lab/engineering/metrics-studies/baseline-audit.md` | MG-257 metric audit record |
| `docs/metrics/round2-families.md` | `docs/lab/engineering/metrics-studies/round2-families.md` | Round 2 metric family rationale |
| `docs/licenses/packaging-review.md` | `docs/lab/engineering/licenses-review/packaging-review.md` | Packaging review and owner decisions |
| `docs/licenses/review-register.md` | `docs/lab/engineering/licenses-review/review-register.md` | License review register |
| `docs/licenses/distribution-claims.json` | `docs/lab/engineering/licenses-review/distribution-claims.json` | Claim register read by `distribution_check.py` |
| `docs/pdf/.gitignore` | `docs/lab/pdf/.gitignore` | Ignore rule for the research PDF cache (PDFs are never committed) |
| `docs/guides/owner-validation.md` | `docs/lab/owner/owner-validation.md` | Owner-only hardware and installation checks (read by `governance.owner_scripts`, `owner_walkthrough`, `final_reconcile`) |
| `docs/guides/listening-loop.md` | `docs/lab/owner/listening-loop.md` | Owner blind listening loop (BLIND-LISTENING-R5 procedure) |
| `docs/guides/regression-and-ci.md` | `docs/lab/engineering/process/regression-and-ci.md` | Regression gates and CI evidence process (MG-570) |
| `docs/catalog/integration.md` | `docs/lab/catalog/integration.md` | Generated catalog integration report (MG-252; `catalog_tool integration-report`, `catalog.integration`) |
| `docs/catalog/semantic-diversity.md` | `docs/lab/catalog/semantic-diversity.md` | Generated multi-seed diversity report (MG-253; `catalog_tool diversity-report`, `catalog.semantic_diversity`) |

Kept in `docs/` because users or developers read them: `docs/licenses/THIRD_PARTY_NOTICES.md` (installed with the
package) and `docs/licenses/dependencies.json` (named in package manifests and the SBOM), the guides, MGL, MCP,
architecture, catalog, metrics catalog/registry/schema, production, evolution, process and samples.
`docs/lab/owner/owner-validation.md` is the owner's step-by-step guide; the ledger records of MG-299 and MG-351 cite it
as real-validation evidence (final reconciliation rule R5 checks its path and SHA-256), so the move needs a matching
ledger path and hash update by the lead. It still names `docs/licenses/packaging-review.md`, now at
`docs/lab/engineering/licenses-review/packaging-review.md`.

## Notes

- The ledger's round blocks keep `plan: autocreator.md` as the name of the active plan; the file itself is
  `docs/lab/engineering/autocreator.md`. The historical lookups `git show <rev>:autocreator.md` in the migration
  checks still read the root path at those old revisions.
- Records inside `.autonomy/ledger.json` features (notes, divergences, real-validation evidence paths) are covered by
  the baseline digests and were not edited.
- No tracked files were deleted: the stale-looking logs under `.autonomy/logs/` are historical evidence and stay.
