# MidiGenesis documentation modernization master plan

**Date:** 2026-12-08. **Status:** owner-approved architecture; planning only. This commit authorizes recording the plan, not implementing it. **Companion:** [clean.md](../clean.md). PM coordinates engineering and research ownership.

## 1. Objective and authority

Replace disconnected AI-authored prose with one formal, versioned, traceable documentation library. Separate physical authoritative records from logical presentation. Preserve history, scientific limitations, negative results and machine-consumed contracts. Do not impose a new prerequisite on MG-769 or interrupt active work. Existing owner amendments, constitution, CLAUDE.md, active ledgers and registered research contracts govern within their domains. Resolve conflicts through PM and relevant leads.

| Decision | Approval | Binding direction |
|---|---|---|
| DOCMOD-01 | 1B | Sphinx + MyST + Sphinx-Needs |
| DOCMOD-02 | 2B | Unified library of 11 volumes |
| DOCMOD-03 | 3B | Deterministic Spec Kit extraction and traceability |
| DOCMOD-04 | 4A | Exact frozen paths and bytes; read-only views |
| DOCMOD-05 | 5B | C++ extraction and validation; Sphinx rendering |
| DOCMOD-06 | 6B | Annotated archive tag, original history, migration catalog |
| DOCMOD-07 | 7B | arc42, ADRs and Diátaxis |
| DOCMOD-08 | 8B | Consolidated active steering register and canonical role prompts |
| DOCMOD-09 | 9B | On-demand and CI generation |
| DOCMOD-10 | 10B | GitHub Pages and versioned PDF manuals |
| DOCMOD-11 | 11A | Fully autonomous editorial rewriting of eligible content |
| DOCMOD-12 | 12B | Read-only planning now; physical migration after approved evidence window |
| DOCMOD-13 | 13B | Documentation acceptance and structured extraction in future Spec Kit workflow |
| DOCMOD-14 | 14B | Mandatory independent documentation CI and integrity checks |
| DOCMOD-15 | 15B | Curated scientific volumes with access to original evidence |

Editorial autonomy never overrides immutable records or authorization boundaries.

## 2. Repository findings and baseline limitations

The original clean.md inventory at c3ae86fcd77edf3b217a4a82e354c2ad7462ca0a contained 2,654 files, 48.76 MB: paper 548 files/26.39 MB, engineering 1,776/13.79 MB, round6 56/3.52 MB, eng-support 45/1.74 MB, reference 67/1.43 MB. These are historical, not current counts. The later inventory found 1,255 files not named explicitly, many consumed through globs and registries; identical stubs and empty negative-result records were not redundant. C++ style_band_sources.cpp consumed literature data. Thirteen derived views reproduced with documented line-ending, timestamp and cache-path differences. A prior path migration temporarily reduced source discovery from 697 to 17 works because of hardcoded paths; fixes restored 697.

The execution record in clean.md describes moves from paper/lit to paper/evidence/literature, paper/peer-review to paper/archive/review-wave1, paper/review2 to paper/archive/review-wave2, and paper/audit to paper/archive/reread-audit. Reconcile actual HEAD, C39 and mg_ledger repath before proposing any additional migration. Reuse [inventory](cleanup-2026-12/lab-inventory.csv), [path map](cleanup-2026-12/path-map.md), [paper guide](../paper/README.md), [research review](../research-review.md) and [engineering steering](../engineering/steer.md). Do not repeat completed cleanup.

Targeted reads of clean.md, CLAUDE.md, CMakeLists.txt, constitution and steer.md inform this plan; they were not all pinned to one commit. No full dependency audit or independent test run has occurred. Refresh and pin HEAD before execution. The steering record at 6123ea6d47252611e83bd8dfb8485c89fc7518eb recorded 993 features, 918 pass, 72 pending, 3 blocked; these are historical, not current status. Round 7 engineering precedes MG-769 and evidence runs. Windows x64 MSVC is sole run-of-record; Linux x64 GCC/Clang and macOS arm64 AppleClang are development platforms. Preserve the platform batch-gate exception exactly, not as general permission to bypass gates. Existing D08 option mappings are unresolved; do not invent them.

## 3. Architecture and framework

Git tree, Spec Kit, ledger and scientific registers feed a native C++20 inventory/extraction/validation layer. A canonical structured model with stable IDs, provenance and dependencies feeds read-only MyST staging. Sphinx and Sphinx-Needs render the eleven volumes, HTML and PDF. Human editorial work is separate from deterministic extraction.

- [Sphinx](https://www.sphinx-doc.org/): navigation, cross-references, HTML and LaTeX/PDF.
- [MyST](https://myst-parser.readthedocs.io/): Markdown authoring, directives, equations and citations.
- [Sphinx-Needs](https://sphinx-needs.readthedocs.io/): structured requirements and relationships.
- [arc42](https://arc42.org/): architecture structure.
- [Diátaxis](https://diataxis.fr/): tutorials, how-to, reference and explanation.
- [ADRs](https://adr.github.io/): decision context, alternatives, rationale, consequences and supersession.
- Optional Doxygen/Breathe evaluation for API reference, not replacement of Sphinx.

Python is confined to the isolated rendering environment and existing authorized research uses; obtain the narrow governance exception for Sphinx before implementation. No new general-purpose Python tooling. Reuse C++/CMake architecture, keep core Qt-free and normal builds independent of documentation dependencies.

## 4. Eleven volumes

| Volume | Canonical scope |
|---|---|
| 01 Project Overview and Governance | Mission, capabilities and limits, principles, constitution view, authority, owner decisions, roadmap, releases, license, documentation governance |
| 02 User Manual | Installation, setup, studio, piano roll, multitrack editing, AI/offline composition, projects, revisions, import/export, playback, troubleshooting, privacy; label implemented/experimental/planned/unavailable |
| 03 Composer and Music Theory Handbook | Harmony, rhythm, counterpoint, voice leading, form, arrangement, orchestration, motifs, dynamics, generators, strategies, cookbook and examples; metrics are computational estimates |
| 04 System Architecture | arc42: goals, constraints, context, strategy, building blocks, runtime, deployment, crosscutting concepts, decisions, quality, risks/debt, glossary; verify against code |
| 05 Technical Reference | MGL, MIDI, CLI, MCP, API, schemas, configuration, generators, metrics, persistence, providers, errors and compatibility |
| 06 Requirements and Specifications | Spec Kit features, requirements, plans, tasks, acceptance, dependencies, amendments, evidence and status |
| 07 Engineering and Contributor Handbook | C++20, CMake, native platforms, testing, gates, ledger, contributor workflows and stable engineering guidance |
| 08 AI and Agent Operations | Roles, provider integration, security, autonomy, canonical prompts and steering |
| 09 Verification and Quality Assurance | CTest, gates, independent oracles, frozen specs, regression, platform parity, security, release readiness; derive status from records |
| 10 Scientific Research and Methods | Questions, theory, prior art, 20 claims/80 reasons where authoritative, methods, experiments, statistics, results, counterarguments and limitations |
| 11 Evidence, Reproducibility and Archives | Original evidence, negative results, historical rounds, review waves, source audits, migration history, reproduction instructions |

Each volume has an introduction, contents, source revision, version, status, provenance and cross-references. One authoritative source per fact; do not create a competing constitution, ledger or manuscript. Preserve the MG-255 discovery guide. Curate scientific views without changing original records. Distinguish observed, design rationale, exploratory, proposed and untested; simulated reviews are not human peer review.

## 5. Proposed physical layout

After authorization, evaluate docs/index.md, docs/conf.py, docs/requirements-docs.lock, docs/volumes/01-governance through 11-evidence-archives, docs/registry/{documentation,preservation,migration,publication}.json and schemas, docs/_static, _templates and _extensions. Keep specs/, .specify/, .autonomy/ and protected docs/lab paths intact. Evaluate tools/documentation/ only if existing tools cannot host the functionality. Generate inventory, extracted model, staging, HTML, LaTeX and PDF under build/documentation/ (or approved isolated output). This layout is a proposal, not an instruction to move files.

Frozen research and gated specs remain in place; active plans stay until authorized migration; historical evidence is indexed; eligible prose may be consolidated; generated views remain tracked while callers require them; restricted material is excluded; obsolete unprotected notes may be archived only after dependency proof.

## 6. Preservation and migration contracts

Preservation registry fields: schema_version, record ID, original path, classification, baseline commit, Git blob ID, SHA-256, byte count, owner, allow_move/edit/delete flags, render policy. For frozen records all three flags are false; render_policy is read_only. Verify exact original path, Git blob bytes, SHA-256, existence and manifest relationships. Account for checkout CRLF conversion separately; never normalize source bytes to pass checks. Read-only staging can transform presentation but must link to original commit/path and distinguish derived text.

Protect registrations, decision rules, registered fixtures, frozen prompts, manifests, negative results, deviations, gated specs and review histories. Exclude protected holdout and backup before traversal: no listing, hashing, copying or inspection. Private MG-doc remains private; no full-text PDFs, transcripts, credentials or local paths in public outputs.

After explicit authorization create annotated tag archive/pre-documentation-modernization-v1 at verified baseline, recording policy, inventory, catalog and approval. Never rewrite history, force-push or destructively reset. Migration catalog fields: migration ID, original path/commit/blob, destination or volume, operation, protected flag, consumer verification, approval, rollback commit and status. Keep immutable commit links; use compatibility stubs only for eligible paths where safe. Revert ordinary commits on failure. No frozen moves even after the evidence window.

## 7. Native tooling design

Provisional Qt-free C++20 utility mg_docs, integrated with existing CMake. Inspect repo_check, mg_ledger, mg_evidence, lab_tool and shared JSON, Git, hashing and path utilities before choosing component placement. No parallel authoritative ledger. Commands proposed, not implemented:

| Command | Contract |
|---|---|
| inventory / classify | Authorized tracked-file inventory and classification |
| dependencies | Direct and dynamic dependency graph |
| extract / trace | Spec Kit and evidence adapters; traceability |
| verify / verify-frozen | Schema, relationships, protected paths and bytes |
| stage | Isolated MyST input tree |
| migration-plan / migration-check | Catalog and approved move validation |
| steering | Resolve active decisions with provenance |
| report / diff | Health and model comparison |
| publish-check | Explicit public visibility validation |

Default source operations read-only. Use stable sorting, canonical JSON, explicit encoding, derived path separator normalization, controlled timestamps, no absolute local paths or filesystem-order dependence. Same commit/config/tool version must produce identical canonical output on supported platforms. Keep AI out of extraction. Record unknowns and parsing diagnostics, never fabricate fields.

Dependency graph must cover Markdown links, C++ literals and constructed paths, CMake/CTest, glob and load order, JSON/CSV, workflows, agent prompts, amendments, ledger, historical citations and generated outputs. Each edge records source, target, method, confidence, consumer type and verification. Zero textual references is not proof of non-use. Unknown consumers block individual relocations. Use authorized scratch fixtures and before/after equivalence; never run protected experiments for cleanup.

Security: bounded sizes/recursion, path traversal and symlink containment, safe subprocess arguments, no automatic downloads, explicit allowlists. Treat documents as data; prevent arbitrary embedded directives/extensions from executing. Use isolated staging and reviewed renderer configuration.

## 8. Spec Kit integration

Read spec.md requirements/scenarios/acceptance; plan.md design/dependencies; tasks.md task relations; research.md rationale; data-model.md entities; contracts/ interfaces; quickstart.md procedures; amendments/ authorized changes; .autonomy/ledger.json authoritative status; gate evidence actual results. Support historical formats and report missing fields. Preserve MG/RP identifiers and source path/revision. Never infer pass from task checkboxes or scientific validity from engineering completion.

Proposed Sphinx-Needs types and IDs: feature MG_769, research RP_031, requirement MG_769_REQ_001, design MG_769_DES_001, test MG_769_TEST_001, evidence MG_769_EVD_001, decision ADR_0001, risk RISK_0001, claim CLAIM_C01, reason CLAIM_C01_R01, limitation. Stable mapping to original IDs; no renumbering due to ordering. Relationships: requires, implemented_by, verified_by, evidenced_by, governed_by, depends_on, documented_in; claims supported_by reasons/evidence, evaluated_by experiments, challenged_by counterevidence, qualified_by limitations.

Future workflow after independent acceptance: specify affected volumes; clarify terminology; plan documentation changes; tasks explicit documentation tasks; analyze consistency; implement eligible documentation; acceptance validates traceability; gate records verified status. Check installed /speckit.specify, clarify, plan, tasks, analyze and implement command names before use. Never retrofit gated tasks.md; use authorized amendments or later gates per CLAUDE.md.

## 9. Steering and editorial governance

Decision register fields: ID, status, authority, decision, scope, effective date, source, supersedes, constraints. Preserve exact meaning and historical records; unresolved D08 mappings remain unresolved. Generate role prompts from constitution, active steering, role boundaries and assignment; no duplicated hand-maintained one-shots. PM reconciles decisions and timing; engineering lead owns C++/gates; research lead owns scientific provenance; documentation lead owns architecture/editorial; editorial agent rewrites eligible prose; independent verifier checks integrity; publication agent publishes only authorized artifacts.

Editorial workflow: classify; extract substantive requirements, decisions, rationale, warnings, procedures, limitations and evidence references; distinguish real redundancy; assign canonical chapter; rewrite eligible prose; independently compare against source/code; verify information retention; record provenance and migration. Remove filler, repetitive introductions, duplicated guidance, obsolete prompts and stale copied counts only when substance remains. Never remove contrary evidence, failed experiments, security requirements, unresolved defects or qualifications for brevity. Do not target arbitrary deletion counts.

## 10. Publishing and independent CI

GitHub Pages: eleven-volume navigation, search, stable anchors, source links, version/status, structured traceability. Versioned PDFs from same sources, e.g. MidiGenesis-Vol01-Governance-vX.Y.Z.pdf through Vol11-Evidence-Archives; optional combined reference. Each identifies source commit, generation config and publication status. Explicit allowlist, especially volumes 08/11; verify license and privacy. Publication needs separate authorization.

Proposed .github/workflows/documentation-ci.yml jobs: inventory, preservation, extraction, traceability, links, schema, editorial, HTML, PDF, publication, reproducibility. Independent of current gates until separately authorized; mandatory for future documentation changes after activation. Optional CMake targets docs-inventory, docs-extract, docs-verify, docs-stage, docs-html, docs-pdf, docs-check, docs-all. Normal app builds require neither Sphinx nor LaTeX. Lock dependencies and renderer fonts; compare canonical model across Windows, Linux, macOS. If PDF bytes cannot be reproduced, define narrower tested content/metadata contract; do not claim byte identity. External link checks separate from deterministic offline builds.

## 11. Dependency sequence and activation

0. Read-only planning now: refresh snapshot, review inventory, design contracts and identify blockers. No source changes, feature activations, tags, experiments or gate changes.
1. After implementation authorization: preservation baseline, schemas, archive/rollback policy.
2. Native inventory, dependency and integrity engine; synthetic/dev fixtures.
3. Spec Kit and evidence adapters; deterministic canonical model.
4. Sphinx/MyST/Needs foundation, read-only staging, anchors and library index.
5. Eligible editorial modernization in controlled batches, independent comparison.
6. Physical migration only in explicitly approved post-evidence window, per-path authorization and rollback; frozen paths never move.
7. Independent verification, relevant existing engineering checks and authorized research equivalence.
8. Authorized publishing and future Spec Kit integration.

Do not interrupt Round 7, MG-769, evidence runs or active platform integration. No use of active build tokens or slots. Park blocked items; continue independent planning. No new MG/RP IDs until authorized.

## 12. Proposed 60-feature backlog

Temporary DM identifiers, not active ledger entries. Each future feature must specify objective, repository motivation, dependencies, affected components, implementation, tests, preservation, Spec Kit commands, acceptance, rollback, owner and activation prerequisites.

| ID | Work | Dependencies |
|---|---|---|
| DM-001 | Pin baseline | none |
| DM-002 | Reconcile decisions | 001 |
| DM-003 | Identify role ownership | 002 |
| DM-004 | Reconcile cleanup catalog | 001 |
| DM-005 | Protected boundaries | 003–004 |
| DM-006 | Documentation registry | 005 |
| DM-007 | Preservation schema | 005 |
| DM-008 | Migration catalog | 006–007 |
| DM-009 | Publication schema | 006 |
| DM-010 | Archive/rollback policy | 007–008 |
| DM-011 | Native target | 006 |
| DM-012 | Git-tree inventory | 011 |
| DM-013 | Classification | 012 |
| DM-014 | Protected-path validation | 007,012 |
| DM-015 | Exact-byte verification | 014 |
| DM-016 | Markdown links | 012 |
| DM-017 | Source references | 012 |
| DM-018 | Glob dependencies | 017 |
| DM-019 | Manifest dependencies | 012 |
| DM-020 | Unified graph | 016–019 |
| DM-021 | Spec discovery | 012 |
| DM-022 | Requirement extraction | 021 |
| DM-023 | Acceptance extraction | 021 |
| DM-024 | Plan/task extraction | 021 |
| DM-025 | Amendments | 024 |
| DM-026 | Ledger adapter | 021 |
| DM-027 | Gate adapter | 026 |
| DM-028 | Research adapter | 019 |
| DM-029 | Traceability graph | 022–028 |
| DM-030 | Deterministic serialization | 029 |
| DM-031 | Sphinx configuration | 030 |
| DM-032 | MyST conventions | 031 |
| DM-033 | Needs model | 029,031 |
| DM-034 | Read-only staging | 015,031 |
| DM-035 | Stable anchors | 033–034 |
| DM-036 | Library index | 035 |
| DM-037 | Governance volume | 036 |
| DM-038 | User manual | 036 |
| DM-039 | Composer handbook | 036 |
| DM-040 | Architecture volume | 036 |
| DM-041 | Technical reference | 036 |
| DM-042 | Requirements volume | 033,036 |
| DM-043 | Engineering handbook | 036 |
| DM-044 | Agent operations | 036 |
| DM-045 | Verification volume | 027,036 |
| DM-046 | Scientific volume | 028,036 |
| DM-047 | Evidence archive | 028,036 |
| DM-048 | Steering register | 037,044 |
| DM-049 | Role prompt composition | 048 |
| DM-050 | Editorial provenance checks | 037–049 |
| DM-051 | Migration planner | 020,050 |
| DM-052 | Migration validator | 051 |
| DM-053 | Rollback test | 052 |
| DM-054 | Approved migrations | 053,055, authorization |
| DM-055 | Independent CI | 030–036 |
| DM-056 | Publication security | 009,055 |
| DM-057 | HTML publishing | 056,060, authorization |
| DM-058 | PDF publishing | 056,060, authorization |
| DM-059 | Future Spec Kit workflow | 042,055, authorization |
| DM-060 | Independent final audit | 054–056,059; validate unpublished HTML/PDF candidates |

CI precedes physical migration. Final audit precedes public deployment. DM-001–010 may be designed now; implementation remains deferred.

## 13. Formal acceptance

| ID | Pass condition |
|---|---|
| AC-001 | Zero protected path changes |
| AC-002 | Zero protected byte changes |
| AC-003 | Registered identities unchanged |
| AC-004 | Zero holdout access/enumeration |
| AC-005 | No rewritten historical commits |
| AC-006 | Every migrated record cataloged |
| AC-007 | All authorized tracked documentation classified |
| AC-008 | No unresolved consumer for moved records |
| AC-009 | Every discovered feature represented or diagnosed |
| AC-010 | No duplicate canonical IDs |
| AC-011 | No unexplained dangling relationships |
| AC-012 | No invented verification status |
| AC-013 | Identical canonical extraction for identical inputs |
| AC-014 | Supported native toolchains pass |
| AC-015 | Relevant existing engineering gates remain valid |
| AC-016 | Authorized research equivalence checks pass |
| AC-017 | All eleven volumes available |
| AC-018 | Zero broken required links |
| AC-019 | Successful warning-controlled HTML build |
| AC-020 | All required PDF manuals generated |
| AC-021 | No material requirement or qualification lost |
| AC-022 | Approved decisions retain meaning |
| AC-023 | Negative and contrary evidence accessible |
| AC-024 | Zero unauthorized restricted disclosures |
| AC-025 | Publication rights verified |
| AC-026 | Tested reversible migration |
| AC-027 | Dedicated documentation CI passes |
| AC-028 | Published normative records link to sources |
| AC-029 | No unauthorized research/engineering interruption |
| AC-030 | Independent reviewer separate from implementer |

For each acceptance record capture command, exit code, log hash, environment, source revision and reviewer. Use planted failure fixtures for altered hashes, missing paths, duplicate IDs, dangling links, traversal and restricted output. A successful Sphinx build alone is not proof of integrity.

## 14. Risks and mitigations

Critical: silent scientific corruption (before/after integration equivalence), frozen modification (exact-byte/path checks), active interruption (isolation and deferred activation). High: hidden C++ consumers (static/dynamic audit), AI semantic loss (independent source comparison), competing ledgers (read-only adapters), restricted publication (allowlist), incorrect supersession (decision provenance), platform differences (cross-platform tests). Medium: renderer conflicts (locked isolated environment), build time (incremental caching), bureaucracy (minimal metadata and automated extraction).

## 15. Claude Desktop setup

Use highest-capability available model and maximum available reasoning for planning. Verify GitHub read access, authorized local checkout access, official framework documentation/web search, installed Spec Kit and existing native CMake environment. Respect PM/engineering/research boundaries. No active build tokens, agent slots, experiment execution or physical migration. Planning output outside active repository unless explicitly authorized. This document is the single authorized additive planning commit; no other files are to be modified on its authority.

## 16. Claude Desktop one-shot — copy from here to end

You are the MidiGenesis documentation architecture and modernization lead. Read this entire document at docs/lab/process/documentation-modernization.md in https://github.com/Coastrnaut/MidiGenesis. All fifteen DOCMOD decisions in section 1 are approved, with exact semantic mappings; do not reopen them. Your mission is to develop the complete repository-specific modernization implementation design, not to execute migration now.

First verify your integrations and read-only access. Refresh default branch and exact SHA; pin a consistent snapshot. Read CLAUDE.md, .specify/memory/constitution.md, docs/lab/clean.md, research-review.md, engineering/steer.md, engineering/autocreator.md, lab and paper READMEs, cleanup inventory/path map, current engineering and research rounds, current steering, C++ tooling, CMake, Spec Kit configuration/templates, CI, authorized ledger and evidence schemas. Reconcile owner amendments, C39, mg_ledger repath, earlier paper moves, runtime literature dependencies and prior equivalence results. Do not repeat completed cleanup or infer that unreferenced files are unused. Identify current statuses from authoritative records; report exact source revisions and unknowns.

Current authorization is READ-ONLY PLANNING. Do not edit, move, delete, rename, regenerate or normalize frozen records, gated specs, active plans, ledgers, registrations, manifests, decision rules, evidence, prompts or gates. Never access, enumerate, hash or copy protected holdout or backup; exclude before traversal. Do not inspect private PDFs for inventory or publish MG-doc. Do not run experiments, create tags, activate MG/RP features, acquire build tokens/slots, interrupt agents, alter platform integration or make modernization a prerequisite for MG-769. Preserve Round 7 engineering-before-freeze sequence. Park conflicts and continue independent planning.

Design the exact preservation and migration contracts in section 6, including baseline, original path/blob/SHA-256/bytes, ownership, operation permissions, read-only views, catalog and ordinary revert. Frozen paths and bytes remain unchanged forever. Design annotated archive tag but do not create it. No history rewrite or force push.

Design all eleven volumes in section 4 using Sphinx, MyST, Sphinx-Needs, arc42, ADRs and Diátaxis. Separate physical records from logical presentation. Map each eligible source to a canonical chapter, each immutable source to a read-only view or original link. Preserve constitution, MG-255 guide, scientific argument and negative results. Label observed, proposed, exploratory and untested accurately; simulated reviews are not human peer review. Never infer scientific validity from feature completion.

Design Qt-free C++20 mg_docs or equivalent existing-tool extension per section 7. Inspect repo_check, mg_ledger, mg_evidence, lab_tool and shared utilities; reuse rather than duplicate. Specify command contracts, schemas, deterministic serialization, safe path handling, bounded processing, offline behavior and isolated outputs. Support native Windows MSVC, Linux GCC/Clang and macOS AppleClang; Windows remains sole run-of-record. Isolate Sphinx Python rendering and identify required governance exception. Design dependency graph covering direct references, constructed paths, globs, load order, CMake/CTest, manifests, workflows, prompts, ledger and historical citations. Unknown consumers block relocation.

Design deterministic Spec Kit adapters and Sphinx-Needs model per section 8. Preserve original MG/RP IDs, provenance, amendments, requirement/test/evidence links and actual ledger status. Diagnose historical format gaps rather than fabricate. Verify installed Spec Kit command names; design future documentation acceptance tasks, never retrofit gated specs. Design canonical steering register and role prompts per section 9; preserve decision meaning, authority and unresolved D08 mappings.

Design autonomous editorial pipeline with independent semantic retention checks. Remove filler and redundant eligible prose only after preserving requirements, warnings, rationale, unresolved issues, scientific qualifications and evidence. No arbitrary deletion quota. Design public allowlist, versioned eleven-volume PDFs and GitHub Pages, stable anchors and search. No publication now. Design independent CI, optional CMake targets, locked rendering environment, cross-platform extraction equivalence and PDF reproducibility contract.

Expand every DM-001 through DM-060 into a detailed feature specification with objective, repository motivation, dependencies, affected components, implementation, tests, preservation, actual Spec Kit instructions, acceptance, rollback, role owner and activation prerequisites. Follow the dependency sequence, with CI before moves and audit before publication. Design additional features only if needed, using temporary DM IDs. Define concrete evidence for all thirty acceptance criteria and independent negative tests. Identify earliest safe execution windows and blockers. No new gates or active IDs now.

Deliver a comprehensive pinned planning review and detailed implementation backlog outside the active repository or in the session response. Distinguish verified current state from proposals; record missing information and decisions made. Do not commit further files unless separately authorized. Do not ask the owner to repeat approved decisions. For a real blocker, park only that item.

Future execution remains locked until explicit owner authorization and a safe evidence window. When authorized, refresh HEAD and governance, establish preservation baseline, implement in dependency order on isolated work, use scoped ordinary commits and independent verification, retain frozen records indefinitely, and request merge/publication authorization under existing governance. Never treat this one-shot as permission to execute physical migration or interfere with ongoing work.

Begin the read-only planning review now.
