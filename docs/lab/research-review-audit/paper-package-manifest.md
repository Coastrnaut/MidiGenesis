# Internal RC1 paper package: file manifest and copy-time cleaning

Research, 2026-12-09 (EST). Draft. Plan only: this file builds nothing, and no source file is edited. The package is a
copy. All cleaning happens on the copy.

Status: **internal RC1 exploratory research, not for submission**. The package is for owner, PM and engineering
readers. It is not a public or double-blind release.

Inputs: [rev15-artifact-manifest.md](rev15-artifact-manifest.md) (licences and sharing levels),
[rev15-fixture-scan.md](rev15-fixture-scan.md) (absolute paths, the owner's GitHub handle, the `xml.xsd` notice),
[rev06-16-internal-paper-plan.md](rev06-16-internal-paper-plan.md) section 6.1 (the 11 final files) and
[lab-consolidation-map.md](lab-consolidation-map.md) (the 12-file target).

## 0. How this package relates to the 11-file target

Most of the 11 target files do not exist yet (`technical-report.md`, `sources.md`, `reviews.md`,
`candidate-studies.md`, `findings-backlog.md`). So the RC1 package is built from today's source files. Each row
below names the target file its content goes into. Once the 11 files exist, the package shrinks to those 11 files, the
registration files and the byte-exact records in section 2.3, and this manifest is redone.

## 1. Method

- Tracked files only. Counts come from `git grep -c` on the `research/paper` working tree at `687eda93a`. When this
  session started, six tracked paper files had uncommitted edits (`manuscript.md`, `counterarguments.md`,
  `redteam-register.md`, `redteam-register.json`, `evidence/literature/C06.json`, `C11.json`); other sessions were
  committing at the same time. Recount at the package SHA.
- **Abs-path lines**: lines matching `C:[/\]GIT[/\]` (forward or back slash). This covers the repository root and
  the private sibling folders.
- **Private-name lines**: lines naming `MidiGenesis-out`, `MidiGenesis-tmp`, `MG-doc`, `MG-review-cache` or the
  holdout backup folder.
- **Handle lines**: lines with the repository owner's GitHub handle (case-insensitive). The handle is written here
  only as `<handle>`.
- Size class: S under 10 KB, M 10-100 KB, L 100 KB-1 MB, XL 1 MB or more.
- Nothing under `out/`, the holdout, its backup, the private results repository or the PDF junction was opened,
  listed or searched.

## 2. File list (109 files in)

**2026-12-12:** rows 33, 36, 38 and 40 name files that were removed; their text is in the files the rows name. The totals below are the
original count and are not recomputed.

Totals: 109 files, about 11.6 MB (36 S, 40 M, 32 L, 1 XL). 45 files have at least one hit: 956 abs-path lines,
456 private-name lines, 7 handle lines. 79 files get rule R (rewrite on copy). 30 get rule B (byte-exact); 25 of
those carry a sidecar note.

All files are project text under the MIT licence (`LICENSE`). Short attributed quotes inside the literature records
(longest 14 words, REV-15) stay with their source and locator. No source PDF, text extract or full text is in the
package.

### 2.1 Table

| # | Path | Role | Licence | Size | Abs-path lines | Private-name lines | Handle lines | Copy rule |
|---:|---|---|---|---|---:|---:|---:|---|
| 1 | `docs/lab/paper/README.md` | Reader guide and status banner (target 1) | MIT | S | 0 | 0 | 0 | R: rewrite |
| 2 | `docs/lab/paper/manuscript.md` | Internal RC1 paper, main text (target 2) | MIT | L | 0 | 0 | 0 | R: rewrite |
| 3 | `docs/lab/paper/assertionoutline.md` | Claim appendix: 20 claims, 80 reasons (target 4) | MIT | L | 0 | 0 | 0 | R: rewrite |
| 4 | `docs/lab/paper/argument-map.md` | Thesis and claim links (into target 4) | MIT | M | 0 | 0 | 0 | R: rewrite |
| 5 | `docs/lab/paper/counterarguments.md` | Counterargument per claim (into target 4) | MIT | L | 0 | 0 | 0 | R: rewrite |
| 6 | `docs/lab/paper/redteam-register.md` | Red-team dispositions (into targets 4, 8) | MIT | L | 0 | 0 | 0 | R: rewrite |
| 7 | `docs/lab/paper/redteam-register.json` | Red-team data (into target 4) | MIT | L | 0 | 0 | 0 | R: rewrite |
| 8 | `docs/lab/paper/claim-evidence-matrix.csv` | Claim-to-evidence links (into target 4) | MIT | M | 0 | 0 | 0 | R: rewrite |
| 9 | `docs/lab/paper/evidence-register.json` | Evidence register, link data (into targets 4, 7) | MIT | XL | 0 | 392 | 0 | R: rewrite |
| 10 | `docs/lab/paper/experiments.md` | Run and coverage inventory (target 5) | MIT | M | 0 | 0 | 0 | R: rewrite |
| 11 | `docs/lab/paper/preregistration.json` | X1-X7 registration (into target 5) | MIT | S | 0 | 0 | 1 | B: byte-exact |
| 12 | `docs/lab/paper/artifact-manifest.json` | X1-X7 input and executable hashes (into target 5) | MIT | S | 0 | 0 | 0 | R: rewrite |
| 13 | `docs/lab/paper/exp/x8-plan.md` | X8 plan (into target 3) | MIT | S | 0 | 0 | 0 | R: rewrite |
| 14 | `docs/lab/paper/exp/x8-results.md` | X8 results text (into target 3) | MIT | M | 0 | 0 | 0 | R: rewrite |
| 15 | `docs/lab/paper/exp/x8-results.json` | X8 result data with plan hash checks | MIT | M | 187 | 0 | 0 | B: byte-exact + sidecar |
| 16 | `docs/lab/paper/deviations.md` | Disclosure log, items 1-34 (target 6; registration file) | MIT | M | 0 | 0 | 0 | B: byte-exact |
| 17 | `docs/lab/paper/v2/deviation-log.md` | Round 6 deviation log (registration file) | MIT | M | 0 | 1 | 0 | B: byte-exact + sidecar |
| 18 | `docs/lab/paper/v2/decision-rules.md` | Historical grading rules (frozen by sha256) | MIT | S | 0 | 0 | 0 | B: byte-exact |
| 19 | `docs/lab/paper/v2/rp031-protocol.md` | RP-031 protocol (hash cited by deviation items 32-34) | MIT | S | 0 | 2 | 0 | B: byte-exact + sidecar |
| 20 | `docs/lab/paper/v2/paid-supplement-draft.md` | Paid supplement protocol (hash cited by deviation items 32-34) | MIT | M | 2 | 4 | 0 | B: byte-exact + sidecar |
| 21 | `docs/lab/paper/v2/rp031-report.md` | RP-031 report skeleton (into target 5) | MIT | M | 1 | 4 | 0 | R: rewrite |
| 22 | `docs/lab/paper/v2/README.md` | v2 folder guide | MIT | S | 0 | 0 | 0 | R: rewrite |
| 23 | `docs/lab/paper/v2/limitations-prerun.md` | Pre-run limitations (into target 2, section 8) | MIT | S | 0 | 0 | 0 | R: rewrite |
| 24 | `docs/lab/paper/v2/regrade-worksheet.md` | Historical grades (into target 3) | MIT | M | 0 | 0 | 0 | R: rewrite |
| 25 | `docs/lab/paper/v2/regrade-worksheet.csv` | Historical grades, data (into target 3) | MIT | M | 0 | 0 | 0 | R: rewrite |
| 26 | `docs/lab/paper/v2/reproduction-plan.md` | Reproduction principles (into target 9) | MIT | S | 0 | 2 | 0 | R: rewrite |
| 27 | `docs/lab/round6/experiments-r6.md` | Round 6 experiment registration (registration file) | MIT | L | 0 | 0 | 0 | B: byte-exact |
| 28 | `docs/lab/paper/SOURCES.md` | Source register, human view (target 7) | MIT | L | 0 | 0 | 0 | R: rewrite |
| 29 | `docs/lab/paper/sources.csv` | Source register data: metadata, URLs, sha256 | MIT | L | 0 | 0 | 0 | R: rewrite |
| 30 | `docs/lab/paper/bibliography.bib` | Bibliography | MIT | L | 0 | 0 | 0 | R: rewrite |
| 31 | `docs/lab/paper/protocol.md` | Literature method (into target 7) | MIT | S | 0 | 0 | 0 | R: rewrite |
| 32 | `docs/lab/paper/search-design.md` | Search design (into target 7) | MIT | S | 0 | 0 | 0 | R: rewrite |
| 33 | `docs/lab/paper/researchquestions.md` | Removed 2026-12-12; its text is in `docs/lab/paper/candidate-studies.md`, section "Merged from docs/lab/paper/researchquestions.md" | - | - | - | - | - | not packaged |
| 34 | `docs/lab/paper/scope.md` | Scope (into target 2, section 1) | MIT | S | 0 | 0 | 0 | R: rewrite |
| 35 | `docs/lab/paper/novelty-matrix.md` | Related-work matrix (into targets 2, 3) | MIT | M | 0 | 0 | 0 | R: rewrite |
| 36 | `docs/lab/paper/baseline.md` | Removed 2026-12-12; its text is in `docs/lab/paper/technical-report.md`, section "Merged from docs/lab/paper/baseline.md" | - | - | - | - | - | not packaged |
| 37 | `docs/lab/paper/adversarial-review.md` | Review record (into target 8) | MIT | M | 0 | 0 | 0 | R: rewrite |
| 38 | `docs/lab/paper/final-audit.md` | Removed 2026-12-12; its text is in `docs/lab/paper/reviews.md`, section "Merged from docs/lab/paper/final-audit.md" | - | - | - | - | - | not packaged |
| 39 | `docs/lab/paper/validation-report.md` | Review record, generated view (into target 8) | MIT | S | 0 | 0 | 0 | R: rewrite |
| 40 | `docs/lab/paper/manuscript-node-audit.md` | Removed 2026-12-12; its text is in `docs/lab/paper/reviews.md`, section "Merged from docs/lab/paper/manuscript-node-audit.md" | - | - | - | - | - | not packaged |
| 41 | `docs/lab/paper/archive/reread-audit/manifest.json` | Reread-audit pin and per-link PDF hash checks | MIT | L | 373 | 0 | 0 | B: byte-exact + sidecar |
| 42 | `docs/lab/paper/archive/reread-audit/reread-summary.md` | Reread-audit summary (into target 8) | MIT | M | 0 | 0 | 0 | R: rewrite |
| 43 | `docs/lab/research-review.md` | Advisory review and REV register (into target 8) | MIT | L | 7 | 16 | 4 | R: rewrite |
| 44 | `docs/lab/research-review-audit/rev02-source-audit.md` | REV-02 link audit summary (into targets 4, 8) | MIT | M | 0 | 0 | 0 | R: rewrite |
| 45 | `docs/lab/research-review-audit/rev06-16-internal-paper-plan.md` | Plan for the RC1 paper and final set | MIT | M | 0 | 0 | 0 | R: rewrite |
| 46 | `docs/lab/research-review-audit/rev15-artifact-manifest.md` | Licence and sharing record (REV-15) | MIT | M | 0 | 13 | 0 | R: rewrite |
| 47 | `docs/lab/songwriter-guide.md` | Practical guide (target 11) | MIT | S | 0 | 0 | 0 | R: rewrite |
| 48 | `LICENSE` | MIT licence of the project | MIT (the licence itself) | S | 0 | 0 | 1 | B: byte-exact |
| 49 | `docs/licenses/THIRD_PARTY_NOTICES.md` | Third-party notices | MIT (project text naming third-party licences) | S | 0 | 0 | 1 | R: rewrite |
| 50 | `docs/lab/paper/evidence/literature/C01.json` | Literature evidence for claim C01 (into targets 4, 7) | MIT | L | 0 | 2 | 0 | R: rewrite |
| 51 | `docs/lab/paper/evidence/literature/C02.json` | Literature evidence for claim C02 (into targets 4, 7) | MIT | L | 0 | 2 | 0 | R: rewrite |
| 52 | `docs/lab/paper/evidence/literature/C03.json` | Literature evidence for claim C03 (into targets 4, 7) | MIT | L | 0 | 0 | 0 | R: rewrite |
| 53 | `docs/lab/paper/evidence/literature/C04.json` | Literature evidence for claim C04 (into targets 4, 7) | MIT | L | 0 | 0 | 0 | R: rewrite |
| 54 | `docs/lab/paper/evidence/literature/C05.json` | Literature evidence for claim C05 (into targets 4, 7) | MIT | L | 0 | 1 | 0 | R: rewrite |
| 55 | `docs/lab/paper/evidence/literature/C06.json` | Literature evidence for claim C06 (into targets 4, 7) | MIT | L | 0 | 3 | 0 | R: rewrite |
| 56 | `docs/lab/paper/evidence/literature/C07.json` | Literature evidence for claim C07 (into targets 4, 7) | MIT | L | 0 | 0 | 0 | R: rewrite |
| 57 | `docs/lab/paper/evidence/literature/C08.json` | Literature evidence for claim C08 (into targets 4, 7) | MIT | L | 0 | 0 | 0 | R: rewrite |
| 58 | `docs/lab/paper/evidence/literature/C09.json` | Literature evidence for claim C09 (into targets 4, 7) | MIT | L | 0 | 1 | 0 | R: rewrite |
| 59 | `docs/lab/paper/evidence/literature/C10.json` | Literature evidence for claim C10 (into targets 4, 7) | MIT | L | 0 | 0 | 0 | R: rewrite |
| 60 | `docs/lab/paper/evidence/literature/C11.json` | Literature evidence for claim C11 (into targets 4, 7) | MIT | L | 0 | 7 | 0 | R: rewrite |
| 61 | `docs/lab/paper/evidence/literature/C12.json` | Literature evidence for claim C12 (into targets 4, 7) | MIT | L | 0 | 0 | 0 | R: rewrite |
| 62 | `docs/lab/paper/evidence/literature/C13.json` | Literature evidence for claim C13 (into targets 4, 7) | MIT | L | 0 | 2 | 0 | R: rewrite |
| 63 | `docs/lab/paper/evidence/literature/C14.json` | Literature evidence for claim C14 (into targets 4, 7) | MIT | L | 0 | 0 | 0 | R: rewrite |
| 64 | `docs/lab/paper/evidence/literature/C15.json` | Literature evidence for claim C15 (into targets 4, 7) | MIT | L | 0 | 2 | 0 | R: rewrite |
| 65 | `docs/lab/paper/evidence/literature/C16.json` | Literature evidence for claim C16 (into targets 4, 7) | MIT | L | 0 | 0 | 0 | R: rewrite |
| 66 | `docs/lab/paper/evidence/literature/C17.json` | Literature evidence for claim C17 (into targets 4, 7) | MIT | L | 0 | 1 | 0 | R: rewrite |
| 67 | `docs/lab/paper/evidence/literature/C18.json` | Literature evidence for claim C18 (into targets 4, 7) | MIT | L | 0 | 0 | 0 | R: rewrite |
| 68 | `docs/lab/paper/evidence/literature/C19.json` | Literature evidence for claim C19 (into targets 4, 7) | MIT | L | 12 | 0 | 0 | R: rewrite |
| 69 | `docs/lab/paper/evidence/literature/C20.json` | Literature evidence for claim C20 (into targets 4, 7) | MIT | L | 0 | 1 | 0 | R: rewrite |
| 70 | `docs/lab/paper/argument-nodes/C01.md` | Argument node for claim C01 (into target 4) | MIT | S | 0 | 0 | 0 | R: rewrite |
| 71 | `docs/lab/paper/argument-nodes/C02.md` | Argument node for claim C02 (into target 4) | MIT | S | 0 | 0 | 0 | R: rewrite |
| 72 | `docs/lab/paper/argument-nodes/C03.md` | Argument node for claim C03 (into target 4) | MIT | S | 0 | 0 | 0 | R: rewrite |
| 73 | `docs/lab/paper/argument-nodes/C04.md` | Argument node for claim C04 (into target 4) | MIT | S | 0 | 0 | 0 | R: rewrite |
| 74 | `docs/lab/paper/argument-nodes/C05.md` | Argument node for claim C05 (into target 4) | MIT | S | 0 | 0 | 0 | R: rewrite |
| 75 | `docs/lab/paper/argument-nodes/C06.md` | Argument node for claim C06 (into target 4) | MIT | S | 0 | 0 | 0 | R: rewrite |
| 76 | `docs/lab/paper/argument-nodes/C07.md` | Argument node for claim C07 (into target 4) | MIT | S | 0 | 0 | 0 | R: rewrite |
| 77 | `docs/lab/paper/argument-nodes/C08.md` | Argument node for claim C08 (into target 4) | MIT | S | 0 | 0 | 0 | R: rewrite |
| 78 | `docs/lab/paper/argument-nodes/C09.md` | Argument node for claim C09 (into target 4) | MIT | S | 0 | 0 | 0 | R: rewrite |
| 79 | `docs/lab/paper/argument-nodes/C10.md` | Argument node for claim C10 (into target 4) | MIT | S | 0 | 0 | 0 | R: rewrite |
| 80 | `docs/lab/paper/argument-nodes/C11.md` | Argument node for claim C11 (into target 4) | MIT | S | 0 | 0 | 0 | R: rewrite |
| 81 | `docs/lab/paper/argument-nodes/C12.md` | Argument node for claim C12 (into target 4) | MIT | S | 0 | 0 | 0 | R: rewrite |
| 82 | `docs/lab/paper/argument-nodes/C13.md` | Argument node for claim C13 (into target 4) | MIT | S | 0 | 0 | 0 | R: rewrite |
| 83 | `docs/lab/paper/argument-nodes/C14.md` | Argument node for claim C14 (into target 4) | MIT | S | 0 | 0 | 0 | R: rewrite |
| 84 | `docs/lab/paper/argument-nodes/C15.md` | Argument node for claim C15 (into target 4) | MIT | S | 0 | 0 | 0 | R: rewrite |
| 85 | `docs/lab/paper/argument-nodes/C16.md` | Argument node for claim C16 (into target 4) | MIT | S | 0 | 0 | 0 | R: rewrite |
| 86 | `docs/lab/paper/argument-nodes/C17.md` | Argument node for claim C17 (into target 4) | MIT | S | 0 | 0 | 0 | R: rewrite |
| 87 | `docs/lab/paper/argument-nodes/C18.md` | Argument node for claim C18 (into target 4) | MIT | S | 0 | 0 | 0 | R: rewrite |
| 88 | `docs/lab/paper/argument-nodes/C19.md` | Argument node for claim C19 (into target 4) | MIT | S | 0 | 0 | 0 | R: rewrite |
| 89 | `docs/lab/paper/argument-nodes/C20.md` | Argument node for claim C20 (into target 4) | MIT | S | 0 | 0 | 0 | R: rewrite |
| 90 | `docs/lab/paper/archive/reread-audit/reread-C01.json` | Reread-audit record for claim C01, with hash_ok fields | MIT | L | 17 | 0 | 0 | B: byte-exact + sidecar |
| 91 | `docs/lab/paper/archive/reread-audit/reread-C02.json` | Reread-audit record for claim C02, with hash_ok fields | MIT | M | 18 | 0 | 0 | B: byte-exact + sidecar |
| 92 | `docs/lab/paper/archive/reread-audit/reread-C03.json` | Reread-audit record for claim C03, with hash_ok fields | MIT | M | 21 | 0 | 0 | B: byte-exact + sidecar |
| 93 | `docs/lab/paper/archive/reread-audit/reread-C04.json` | Reread-audit record for claim C04, with hash_ok fields | MIT | M | 22 | 0 | 0 | B: byte-exact + sidecar |
| 94 | `docs/lab/paper/archive/reread-audit/reread-C05.json` | Reread-audit record for claim C05, with hash_ok fields | MIT | M | 16 | 0 | 0 | B: byte-exact + sidecar |
| 95 | `docs/lab/paper/archive/reread-audit/reread-C06.json` | Reread-audit record for claim C06, with hash_ok fields | MIT | M | 21 | 0 | 0 | B: byte-exact + sidecar |
| 96 | `docs/lab/paper/archive/reread-audit/reread-C07.json` | Reread-audit record for claim C07, with hash_ok fields | MIT | M | 16 | 0 | 0 | B: byte-exact + sidecar |
| 97 | `docs/lab/paper/archive/reread-audit/reread-C08.json` | Reread-audit record for claim C08, with hash_ok fields | MIT | M | 15 | 0 | 0 | B: byte-exact + sidecar |
| 98 | `docs/lab/paper/archive/reread-audit/reread-C09.json` | Reread-audit record for claim C09, with hash_ok fields | MIT | M | 15 | 0 | 0 | B: byte-exact + sidecar |
| 99 | `docs/lab/paper/archive/reread-audit/reread-C10.json` | Reread-audit record for claim C10, with hash_ok fields | MIT | M | 24 | 0 | 0 | B: byte-exact + sidecar |
| 100 | `docs/lab/paper/archive/reread-audit/reread-C11.json` | Reread-audit record for claim C11, with hash_ok fields | MIT | M | 15 | 0 | 0 | B: byte-exact + sidecar |
| 101 | `docs/lab/paper/archive/reread-audit/reread-C12.json` | Reread-audit record for claim C12, with hash_ok fields | MIT | M | 29 | 0 | 0 | B: byte-exact + sidecar |
| 102 | `docs/lab/paper/archive/reread-audit/reread-C13.json` | Reread-audit record for claim C13, with hash_ok fields | MIT | M | 27 | 0 | 0 | B: byte-exact + sidecar |
| 103 | `docs/lab/paper/archive/reread-audit/reread-C14.json` | Reread-audit record for claim C14, with hash_ok fields | MIT | M | 15 | 0 | 0 | B: byte-exact + sidecar |
| 104 | `docs/lab/paper/archive/reread-audit/reread-C15.json` | Reread-audit record for claim C15, with hash_ok fields | MIT | M | 15 | 0 | 0 | B: byte-exact + sidecar |
| 105 | `docs/lab/paper/archive/reread-audit/reread-C16.json` | Reread-audit record for claim C16, with hash_ok fields | MIT | M | 18 | 0 | 0 | B: byte-exact + sidecar |
| 106 | `docs/lab/paper/archive/reread-audit/reread-C17.json` | Reread-audit record for claim C17, with hash_ok fields | MIT | M | 17 | 0 | 0 | B: byte-exact + sidecar |
| 107 | `docs/lab/paper/archive/reread-audit/reread-C18.json` | Reread-audit record for claim C18, with hash_ok fields | MIT | M | 17 | 0 | 0 | B: byte-exact + sidecar |
| 108 | `docs/lab/paper/archive/reread-audit/reread-C19.json` | Reread-audit record for claim C19, with hash_ok fields | MIT | M | 17 | 0 | 0 | B: byte-exact + sidecar |
| 109 | `docs/lab/paper/archive/reread-audit/reread-C20.json` | Reread-audit record for claim C20, with hash_ok fields | MIT | M | 18 | 0 | 0 | B: byte-exact + sidecar |

### 2.2 Which files have hits

- Rule B with hits (sidecar): `exp/x8-results.json` (187 abs-path lines), `archive/reread-audit/manifest.json` (373),
  `reread-C01..C20.json` (15-29 each, 373 in all), `v2/paid-supplement-draft.md` (2 abs-path, 4 private-name),
  `v2/rp031-protocol.md` (2 private-name), `v2/deviation-log.md` (1 private-name).
- Rule B with the handle only: `preregistration.json` (`repo` field) and `LICENSE` (copyright line). Both stay as they
  are. No sidecar.
- Rule R with hits: `evidence-register.json` (392 private-name lines, all the label of the private PDF archive),
  `research-review.md` (7 abs-path, 16 private-name, 4 handle), `rev15-artifact-manifest.md` (13 private-name),
  `evidence/literature/C19.json` (12 abs-path), ten other `C##.json` files (1-7 private-name lines each),
  `v2/rp031-report.md` (1 abs-path, 4 private-name), `v2/reproduction-plan.md` (2 private-name), `baseline.md`
  (1 abs-path), `THIRD_PARTY_NOTICES.md` (1 handle, a public repository URL).

### 2.3 Why rule B

Rule B files are copied byte for byte, because a rewrite would change bytes that a hash or a registration pins.

| File | What pins it |
|---|---|
| `exp/x8-results.json` | X8 result record; plan sha256 match counts; numbers quoted by the manuscript and REV-04 |
| `archive/reread-audit/manifest.json` | `_pin` block (commit, `register_sha256`); one `sha256` and `sha_ok` per counted link (373) |
| `archive/reread-audit/reread-C01..C20.json` | per-link `hash_ok` and `hash_failed` results of the same audit |
| `preregistration.json` | its sha256 is recorded in `artifact-manifest.json` (`inputs`) |
| `deviations.md`, `v2/deviation-log.md`, `round6/experiments-r6.md` | registration files listed in `tools/ledger/repath.cpp` |
| `v2/decision-rules.md` | frozen by sha256 in an RP-184 status record |
| `v2/rp031-protocol.md`, `v2/paid-supplement-draft.md` | protocol hashes cited by deviation items 32-34 |
| `LICENSE` | MIT requires the notice to be kept as written |

## 3. Copy-time cleaning rules

### 3.1 Rule R: rewrite on the copy

Apply these replacements in this order, on the copy only. Each pattern is matched with forward and back slashes.
Change nothing else: keep encoding, line endings and every other byte.

| Order | Pattern | Replacement | Why |
|---:|---|---|---|
| 1 | `https://github.com/<handle>/MG-doc` and any URL path after it | `<private-source-archive>` | private repository; no link to it |
| 2 | `C:/GIT/MidiGenesis/docs/lab/pdf/` and `C:/GIT/MidiGenesis/docs/pdf/` | `<private-source-archive>/pdf/` | `docs/lab/pdf` is a junction to the private archive, so a repo-relative path would point at nothing in the package |
| 3 | `C:/GIT/MG-doc` | `<private-source-archive>` | private source archive |
| 4 | `C:/GIT/MidiGenesis-out` | `<private-results-repo>` | private paid-run results repository |
| 5 | `C:/GIT/MidiGenesis-tmp` | `<scratch-folder>` | local scratch folder |
| 6 | `C:/GIT/MG-review-cache` | `<private-review-cache>` | local review cache |
| 7 | the holdout backup folder, with or without `C:/GIT/` | `<holdout-backup>` | sealed holdout custody; never named |
| 8 | `C:/GIT/MidiGenesis/.claude/worktrees/` | `<worktree>/` | local agent worktrees |
| 9 | `C:/GIT/MidiGenesis/` | empty (the rest is the repository-relative path) | repository root |
| 10 | `C:/GIT/MidiGenesis` not followed by a slash or `-` | `.` | repository root as a word |
| 11 | bare `MidiGenesis-out`, `MidiGenesis-tmp`, `MG-doc`, `MG-review-cache`, holdout backup name | the matching placeholder from rows 3-7 | prose mentions |

Then check the copy. It must have zero matches for `C:[/\]GIT`, `[A-Za-z]:[/\]Users[/\]` (other than the existing
`you`, `x` and `someone` placeholders), and every private name in row 11. Any match stops the build for that file.
Paths that become repository-relative but point outside the package (for example `.autonomy/evidence/...`, `out/...`,
`build/...`) stay as text. They are locators, not files in the package.

The handle is kept in public repository URLs (`github.com/<handle>/MidiGenesis/...`). This package is internal. A
later double-blind package needs its own pass over all 24 files that carry the handle (REV-15 scan).

### 3.2 Rule B: byte-exact copy with a sidecar

Copy the file unchanged. Check that the sha256 of the copy equals the sha256 of the source at the package SHA. When
the file has abs-path or private-name hits, add a sidecar `<file name>.packaging-note.md` next to it:

```
Packaging note for <path>
Source: <path> at commit <package SHA>, sha256 <hex>. Copied byte-exact.
This file is not cleaned, because <reason from 2.3>.
It contains <n> absolute local paths and <m> private folder names, on lines <list>.
Read them with the cleaning table of paper-package-manifest.md section 3.1:
  C:/GIT/MidiGenesis/ = repository root; docs/lab/pdf/ = <private-source-archive>/pdf/;
  MidiGenesis-out = <private-results-repo>; MidiGenesis-tmp = <scratch-folder>;
  MG-doc = <private-source-archive>.
The private folders are not in this package.
```

The sidecar quotes no line text. It gives line numbers and counts only.

### 3.3 Package record

The package carries one `PACKAGE.md` at its root: package SHA, build date, and for every file the source path, the
source sha256, the copy sha256 (equal for rule B), the rule and the replacement count. It is generated at build time.
It is not a source file.

## 4. Files left out

Scope counted here: `docs/lab/paper/` and `docs/lab/research-review-audit/` (609 tracked files). 104 are in the
package and **505 are left out**. Five more package files come from outside that scope (`round6/experiments-r6.md`,
`songwriter-guide.md`, `research-review.md`, `LICENSE`, `THIRD_PARTY_NOTICES.md`).

| Left out | Files | Reason |
|---|---:|---|
| `paper/evidence/literature/` other than `C01..C20.json` (review rounds, red-team, screening, search logs, README, WORKER-BRIEF) | 236 | working records; verified links already sit in `C##.json` and `assertionoutline.md`; counts go to `sources.md` |
| `paper/evidence/literature/candidates/` | 101 | unscreened scout candidates; never evidence |
| `paper/archive/review-wave1/`, `review-wave2/` | 58 | raw review records; outcomes are in `final-audit.md`, `adversarial-review.md` and the red-team register. `citation-health.json` names cached PDF files. Most of these files were removed on 2026-12-12; git history has them |
| `paper/archive/reread-audit/` briefs, README and `fixes-C01..C20.md` | 23 | worker briefs and applied fix lists; results are in `reread-summary.md` and the byte-exact records |
| `paper/exp/*.py`, `exp/briefs.json` | 15 | X1-X8 scripts and inputs; history stays citable by SHA, and `artifact-manifest.json` keeps their hashes; Python leaves in Round 8 |
| `paper/tools/*.py` | 7 | source-register and download tools; they read key files at run time and name the private archive |
| `paper/v2/` drafts: `placeholders.md`, `narrative-plan.md`, `sections-5-7-draft.md`, `factcheck-brief.md`, `redteam-brief.md`, `paid-supplement-row-draft.md`, `rp031-stage1-commands.md`, `equivalence-checklist.md`, `reproduction-rules.md` | 9 | drafts, briefs and command sheets; content is in the manuscript, `experiments.md` or the protocols |
| `paper/sources.json` | 1 | same data as `sources.csv` |
| `paper/screening.csv`, `search-log.jsonl`, `access-probes.jsonl` | 3 | screening and access logs; only their counts and method go in |
| `paper/ledger.json`, `handoff.md`, `seed-literature.md` | 3 | work-item ledger, superseded hand-off, search seeds |
| `research-review-audit/` other than the 3 kept files | 49 | working audit files: edit lists already applied (`rev05/07/08/17` JSON and CSV), per-claim fix notes, scans and drafts. `rev15-fixture-scan.md` is left out because it is a record of the machine layout; its verdicts are carried by this manifest. This manifest is left out too; it describes the package and is not part of it |

Always left out, outside that scope:

- `docs/lab/pdf/` and every cached PDF, text extract or full text: never redistributed (REV-15 rule).
- The private results repository, the private source archive, the scratch folder and every paid-run output: private.
- The sealed holdout and its backup: never opened, listed or packaged.
- `out/`, `build/`, `.autonomy/evidence` and gate logs: local outputs; may hold paths or secrets.
- `docs/lab/engineering/**` and other `docs/lab` folders (eng-support, round6 other than `experiments-r6.md`,
  round7, round8, songs, prompt-kit, reference, design and the rest): not part of the paper. `eng-support/opportunities*.md`
  alone carries 189 abs-path lines.
- `tests/**` fixtures, including the MusicXML XSD files and the Qt documentation stubs: test data, not paper text.
- Untracked files: never packaged.

## 5. Notices to include

The package root gets one `NOTICE.md` with these three blocks.

1. **MIT (always).** A verbatim copy of `LICENSE` (copyright line unchanged) and one sentence: "All files in this
   package are MidiGenesis project text under the MIT licence above, except short quotations, which remain the work
   of their cited authors."
2. **W3C (always, because `rev15-artifact-manifest.md` and `THIRD_PARTY_NOTICES.md` describe the vendored schemas).**
   "`musicxml.xsd` and `xlink.xsd` (MusicXML 4.0, W3C Music Notation Community Group): W3C Community Final
   Specification Agreement. `xml.xsd`: Copyright (c) World Wide Web Consortium. W3C Software and Document License
   (2023), https://www.w3.org/copyright/software-license-2023/. The schema files are not in this package." If a later
   package adds any XSD file, ship it unmodified with this block.
3. **GNU FDL 1.3 (statement only).** "Text taken from the Qt documentation belongs to The Qt Company and is under the
   GNU Free Documentation License 1.3. This package quotes no Qt documentation text. The Qt documentation stubs in the
   repository tests are project-written stand-ins (REV-15)." If any Qt documentation text is added, also include
   `docs/licenses/texts/GFDL-1.3.txt`.

## 6. Pre-release checklist

1. [ ] Package SHA chosen on `research/paper` with a clean working tree; all counts in section 2 recounted there.
2. [ ] The owner or PM confirms the package stays internal (not public, not double-blind).
3. [ ] Every one of the 109 source files is tracked and present at the package SHA; nothing untracked is copied.
4. [ ] Rule R applied in the order of section 3.1; replacement counts recorded per file in `PACKAGE.md`.
5. [ ] Post-check on every rule R copy: zero `C:[/\]GIT`, zero private folder names, zero user-profile paths
   other than the existing placeholders.
6. [ ] Every rule B copy has the same sha256 as its source; the 25 sidecars exist and list line numbers only.
7. [ ] No source file was changed: `git status` on the source tree is unchanged after the build.
8. [ ] No PDF, `.txt` extract, `.xml`/`.html`/`.docx` full text, MIDI or paid-run output is in the package
   (search the package by extension).
9. [ ] Secret scan on the package: no `sk-ant-` value longer than the known placeholders, no `Bearer` or
   `x-api-key` value, no PEM key. Expected: 0 real items (REV-15).
10. [ ] No personal name, e-mail address or OS user name appears in the package other than authors of cited works
    and the copyright line of `LICENSE`.
11. [ ] Every file carries or sits under the internal status banner ("Internal RC1 exploratory research - not for
    submission"); `paper/README.md` states it.
12. [ ] `NOTICE.md` has the three blocks of section 5; `LICENSE` copied verbatim.
13. [ ] Quotes stay short: the longest quote in the `C##.json` files is still 14 words or fewer.
14. [ ] No RC1 result is in the package before the PM releases it; result tables stay as they are in the sources.
15. [ ] `PACKAGE.md` generated and its own sha256 recorded with the PM.

## 7. Open points

- The 11 target files do not exist yet. This list follows today's sources and must be redone once they land.
- Rule B keeps local paths inside 25 hash-bearing records. The sidecars explain them. If the owner prefers, those
  records can be left out instead and cited by commit SHA; the manuscript numbers they back are already in
  `experiments.md` and `exp/x8-results.md`.
- The handle stays in public repository URLs. A public or double-blind package needs a separate pass and owner approval.
