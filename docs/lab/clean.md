# MidiGenesis Lab — public-facing documentation cleanup proposal

**Date:** 2026-12-07 (US Eastern)  
**Status:** proposal for owner, research lead, engineering lead and project manager; no file movement, deletion, branch rewrite or activation authorized.  
**Inventory pin:** [c3ae86fcd77edf3b217a4a82e354c2ad7462ca0a](https://github.com/Coastrnaut/MidiGenesis/tree/c3ae86fcd77edf3b217a4a82e354c2ad7462ca0a/docs/lab).  
**Companion:** [research-review.md](research-review.md).

## 1. Goal and governing principle

Make the public repository immediately intelligible to a visitor, researcher, external referee or contributor without destroying the detailed engineering and research record. The lab is valuable precisely because its negative results, preregistration history, failed experiments, source audit and tooling are preserved. The problem is navigation, redundant views, and competing entry points, not the mere existence of evidence. The public face should have a small number of curated entry points, while machine-readable data, archived plans and full review histories remain discoverable by direct paths.

Do not tidy away inconvenient findings. Do not move active paths, regenerate a frozen registration, delete audit data, conceal AI-assisted review, or change evidence hashes for appearance. Respect the latest owner-approved Round 7 engineering-before-freeze sequence, role boundaries, C++/CMake tooling consolidation, protected holdout rules and existing engineering ledgers. This plan does not add a release gate or postpone MG-769. The proposed physical reorganization is deferred until a safe post-evidence window and separate authorization. Additive indexes can be considered earlier by the lead if they do not conflict with a running gate.

## 2. What is actually in the lab

Recursive Git tree at the pinned commit, 2,654 tracked files and 48,761,186 bytes (48.76 decimal MB; not compressed Git storage). Some files are binary samples. These counts describe the pinned tree, not a complete reference/caller audit or judgment of necessity.

| Area | Files | Approx. MB | Purpose and disposition |
|---|---:|---:|---|
| paper/ | 548 | 26.39 | Research publication, source/evidence registers, histories, scripts; curate front door, preserve canonical inputs |
| engineering/ | 1,776 | 13.79 | Active AutoCreator, per-round evidence, historical plans, research and other engineering records; keep authoritative paths |
| round6/ | 56 | 3.52 | Frozen study design, prompts, migration map, tools and fixtures; protected from cleanup |
| eng-support/ | 45 | 1.74 | Research-to-engineering handoff, verification and audits; distinguish active findings vs historical |
| reference/ | 67 | 1.43 | User/developer and generated interface references, some pointing to external docs; index and remove duplicate ownership only after caller audit |
| mg621-sentence/ | 5 | 0.32 | Measured research case and data; preserve |
| process/ | 7 | 0.31 | Existing cleanup and C++ migration maps; reuse rather than invent parallel processes |
| cycles/ | 32 | 0.21 | Generator discovery inputs/results/reviews; tested, preserve |
| songs/ | 19 | 0.21 | Original MGL/MIDI fixtures and tools; provenance and test inputs |
| ep-pilot/ | 11 | 0.16 | Pilot compositions, fixtures, report |
| songs2/ | 20 | 0.14 | Further compositions, fixtures and scripts |
| agents/ | 8 | 0.09 | Current role prompts, steering, readiness; internal process, not a new public claim |
| research-review.md | 1 | 0.09 | Independent advisory review; maintain a clear status label |
| round7/ | 5 | 0.03 | Next-round study/migration planning; current direction, not completed evidence |
| Remaining folders/root files | 54 | 0.34 | Cookbook, design, owner workflow, examples, plans and other documents; inventory individually before moving |

The first three directory families account for about 89.6% of bytes. Paper and engineering alone account for 2,324 files (87.6%). Focus first on navigation to these areas. Do not assume the 1,134 small engineering/research files or 355 paper/lit files are useless because they are numerous; they contain machine-readable history or source-level evidence.

### 2.1 Paper substructure

| Existing area | Files | Approx. MB | Reader-facing treatment |
|---|---:|---:|---|
| lit/ | 355 | 15.02 | Internal working research and historical reviews, retained for audit; link via one evidence index |
| review2/ | 31 | 1.89 | Second simulated referee wave and fact checks; link through review history |
| audit/ | 44 | 1.48 | Reread and verification records, manifest and per-claim dossiers; keep exact paths |
| peer-review/ | 25 | 0.51 | Simulated review record and grade history; label correctly |
| argument-nodes/ | 20 | 0.06 | Claim-specific warrants, qualifiers, experiments; expose via claim index |
| exp/ | 18 | 0.24 | Historical experiment programs/results; retain for reruns |
| v2/ | 16 | 0.34 | Frozen decision rules, worksheets, results placeholders, migration rules; active and protected |
| tools/ | 7 | 0.14 | Source retrieval, integration, citation health and audit tools; preserve for reproducibility |
| Root of paper/ | 32 | about 6.72 | Manuscript, registers, outline, history and indexes; curate navigation |

Large root documents include sources.json (1,748,483 bytes), evidence-register.json (1,287,214), assertionoutline.md (521,437), search-log.jsonl (517,311), counterarguments.md (414,144), sources.csv (357,980), SOURCES.md (283,720), manuscript.md (249,246). These are not equivalent duplicates: JSON, CSV, bibliography and human-readable views may have different consumers and semantics. Determine their actual generators, hashes and callers before deciding which views can become generated-on-demand. Do not delete the primary source register or assertion outline.

## 3. Public-facing information architecture

### 3.1 Lab root: one compelling landing page, not a relocation

The current docs/lab/README.md is a substantive generator-discovery-lab guide (MG-255), including commands and CTest behavior. Preserve it; the README is not empty or obsolete. A future additive opening navigation section can retain the original material verbatim and point to the current discovery-lab section. Do not silently rewrite that document into a generic index and lose the MG-255 protocol. Proposed landing navigation:

| Visitor question | Canonical destination |
|---|---|
| What is MidiGenesis research trying to establish? | paper/README.md (proposed reader guide), manuscript.md |
| What is proven, and what remains untested? | manuscript results/limitations, paper claim index, research-review.md |
| How do I reproduce the computational evidence? | paper artifact manifest and reproduction guide, round6 registration/evidence record when released |
| What experiments and evaluations have been done? | discovery lab, cycles, paper/experiments.md, round6, engineering round records |
| How does the software work? | reference/README.md, design/orchestration, canonical docs outside lab |
| How is development organized? | engineering index, agents/README.md, process/ |
| Where are the example songs and guides? | engine-cookbook, songwriter-guide, songs/songs2/ep-pilot |
| Where is the private PDF library? | Paper source-access note with citation URLs; no public archive content or credentials |

Keep README short at the top (roughly one screen of navigation) with current paper status, no-human-study scope and clear separation of research evidence from feature plans. Put any fuller existing technical guide below, or only relocate through the dependency procedure in section 7. Mark clean.md as proposed maintenance, not a public research finding.

### 3.2 Paper front door (proposed paper/README.md)

A visitor should see a small set of six logical entry points, even though underlying files stay intact:

1. **Read the paper:** manuscript.md, with precise status (preprint/draft, evidence-build SHA, no claim of acceptance or external peer review).
2. **Understand the argument:** assertionoutline.md, argument-map.md, compact generated C01–C20 index pointing to individual argument nodes. No need to open 80 individual reasons to understand the headline thesis.
3. **Inspect results:** experiments.md, preregistration.json, deviations.md, artifact-manifest.json and linked final evidence release. Distinguish recorded replay, controlled mechanisms, descriptive checks, exploratory provider observations and open comparisons.
4. **Find scholarly sources:** a concise source access/verification guide linking SOURCES.md, bibliography.bib, source/evidence register and matrix. Public DOI/arXiv/official links; private MG-doc remains private. No copied full-text corpus.
5. **Reproduce:** one current recipe with pinned environment, documented commands, expected artifact identities, lawful inputs and known limitations. Historical reproduction recipes stay linked as dated history. Link the actual existing reproduction plans/rules without suggesting unrun tracks passed.
6. **Review and limitations:** research-review.md, final-audit, review2/ and peer-review/ through one review-history index. The project reviews are simulated AI-assisted review passes, not independent human peer review. Preserve unanswered/reframed objections, negative results and grades as recorded.

Show three status categories at a glance: observed, design rationale, proposed/deferred. Avoid a dashboard with dozens of redundant grade metrics. The frozen rubric is a research tool, not a public certification label. A completed feature ledger does not establish scientific validity.

### 3.3 Proposed logical tree, with current paths retained

The following is navigation, not instructions to move folders. A future physical organization can be evaluated after the evidence is finalized.

```text
docs/lab/
  README.md                         # curated navigation + existing discovery guide
  research-review.md                # external-style advisory assessment; actual status
  clean.md                          # maintenance proposal
  paper/
    README.md                       # new reader guide
    manuscript.md                  # canonical paper
    assertionoutline.md             # canonical full argument
    argument-map.md / argument-nodes/
    experiments.md / preregistration.json / deviations.md
    bibliography.bib / SOURCES.md / sources.json
    evidence-register.json / claim-evidence-matrix.csv
    artifact-manifest.json
    exp/ / tools/ / audit/           # executable and verification evidence
    lit/ / review2/ / peer-review/  # evidence history, indexed not duplicated
    v2/                            # active rules and outputs, immutable inputs
  round6/                           # active registered protocol and transition
  round7/                           # engineering/research proposals and migration
  engineering/                      # engineering source of truth + archive
  eng-support/                      # verified research-to-engineering handoffs
  reference/                        # canonical references index
  agents/                           # internal collaboration prompts/steering
  process/                          # process and cleanup history
  cycles/ / promoted.json           # tested discovery data
  design/ / catalog/                # architecture and catalog records
  cookbook/ / params/ / p1/ / songs/ / songs2/ / ep-pilot/
  mg621-sentence/ / prompt-kit/ / owner/
  pdf/.gitignore                    # local private cache guard, never public PDFs
```

The existing lab README and reference README contain working links, and lab fixtures are referenced by scripts, CTests and paper manifests. Navigation improvements should be compatible with their current positions. In particular, never move the frozen experiment registration, fixture paths, source hash files or v2 rules because a diagram suggests a cleaner hierarchy.

## 4. Paper cleanup recommendations by file type

### 4.1 Preserve canonical records

- manuscript.md: one authoritative current draft, pinned per published evidence version. Prepare a venue-specific concise paper only as a reproducibly derived export or explicitly distinguished manuscript, not a competing source of truth.
- assertionoutline.md: generated full outline from the research integration tool; keep all twenty claims and eighty reasons. Introduce a compact index generated from the same data rather than a manually maintained alternate outline.
- argument-map.md and argument-nodes/: keep role of warrant/qualifier distinct from the generated evidence list. No repeated source paragraphs in overview.
- evidence-register.json and sources.json: retain independently versioned schemas and semantics. If they overlap, document which is authoritative for each field. Do not merge schemas casually; downstream tools may require separate registers.
- bibliography.bib, claim-evidence-matrix.csv, SOURCES.md and sources.csv: document generator commands, pinned inputs, expected outputs, and whether each is tracked canonical, required reproducible derived artifact, or optional generated view. Prefer one concise human-readable source index with stable anchors.
- preregistration.json, artifact-manifest.json, deviations.md, experiments.md, v2/decision-rules.md, v2/deviation-log.md and associated freeze records: immutable where registered. Retain all exact versions needed to verify past work.
- review history, source-level audit, counterarguments, redteam-register: preserve whether accepted, narrowed, contrary, unreviewed or unresolved. A single review-history README can guide readers without hiding earlier objections.

### 4.2 Candidate archival and generated-view work (after approval)

Investigate lit/candidates/scout-* and intermediate review-round files, obsolete duplicate reports, historical worksheets, old citation-health snapshots and search exports. They are candidates for a navigational archive, not deletion. The existing integrate.py, reread_audit.py, citation_health.py, build_sources.py and other tools may glob these paths. Some old reviews determine current counts by load order, not merely by content. Do not remove older reviews before proving the same integration result and preserving the audit trail.

Possible approach: add a versioned inventory of all records with role, owner, input/output status, scope, source SHA, dependencies, retention and visibility. Use file tags or a generated index to classify active/historical/generated/private-local without physical relocation. When a report is immutable historical evidence, link its commit and original path from the archive index. Only after a later approved change can identical redundant artifacts move to an archive path or become reproducible on demand.

Do not use history rewrite, force-push, submodule conversion, Git LFS conversion or replacement of historic commit identities as a cosmetic cleanup. Do not move a file to a private repo merely to hide contradictory findings. Moving sensitive or copyrighted material out of a currently public repository does not erase historic disclosure; if a real disclosure is found, report it and handle it through a separate authorized remediation plan.

### 4.3 Reduce manuscript overcrowding

The current manuscript has a long technical body and extensive appendices. A reader guide should surface the six fixed narrative claims and the bounded experimental contribution. A venue-specific main paper can be more concise with a separate technical supplement (methods, all 20 claims, negative results, source traceability). Preserve the authoritative original and the complete record. Do not rewrite the abstract or remove qualifications just to make the paper shorter. Include a clear “not tested” table (matched live-agent comparison, human listening, general superiority, external reproduction until observed). Preserve the existing no-human-study scope and AI assistance disclosure as required by venue policies; do not confuse repository Git attribution conventions with scholarly disclosure.

### 4.4 Evidence review visibility

Keep the critical research-review.md at lab root as requested, linked from paper/README.md. Label it advisory with the actual full-text audit coverage, not as a published peer review. The ongoing review should maintain a compact summary with dated appendices, source coverage and status. Never overwrite unresolved issues or append duplicated one-shots indefinitely. Keep one current research-session one-shot at the end, with dated historical prompts accessible if needed.

## 5. Whole-lab cleanup

### 5.1 Engineering (1,776 files)

Engineering/rounds holds active, historical and generated records; engineering/research has 1,134 files. Preserve the active engineering/autocreator.md path, exact ledger/report relationships and existing engineering/rounds/archive plans. Add a current-vs-historical index identifying the active round and actual verified status from the ledger, not a manually edited competing dashboard. The three largest historic AutoCreator plans are not expendable just because they are large. Existing CLAUDE.md calls them by path. Engineering owns report regeneration, ledger integrity and its own cleanup gates. A generated engineering summary could replace repetitive *navigation*, not the ledger or evidence.

### 5.2 Round 6 and Round 7

Round6/prompts.md is large (1.29 MB) because it contains generated feature prompts; its generation tools, hashes, frozen entry text, ledger proposals, power rechecks and path map are scientific/governance dependencies. Keep them unchanged for the current evidence window. If improved navigation is needed, create a small round index with links/entry IDs, not a different prompt set. Round7 contains current study and migration plans; preserve dates and owner amendments. Do not treat them as already completed research. Separate future comparative study proposals from current pre-freeze engineering scope.

### 5.3 Eng-support and design

eng-support contains red-team verification, bug audit, theory definitions and tools, and large derived JSON/data files. Classify each item as open finding, verification artifact, resolved historical issue or generated analysis. Link active handoff and exact disposition; retain the underlying record. Design/orchestration and catalog files may describe product behavior; compare against canonical reference docs and code before proposing consolidation. A reference document should have a single owner and a date/source SHA where generated.

### 5.4 Reference and product-facing documentation

reference/README.md already directs readers to docs/guides, docs/mgl, docs/samples and other canonical locations. Check for duplicate guides and stale links; avoid creating a second canonical public product manual in lab. For each duplicated reference record: identify actual generator/owner, content equality vs drift, external links and CTest dependencies. Prefer short pointers or generated views only after compatibility checks. Preserve CLI/MCP/schema documentation required by automated checks. Avoid moving files back out of lab against the owner direction to keep non-product/non-build work there.

### 5.5 Historical experiments and examples

cycles/, promoted.json, cookbook/, params/, p1/, mg621-sentence/, songs/, songs2/ and ep-pilot/ contain experimental material and exact fixtures. The current lab README says lab_tool check . reruns each committed brief, compares report JSON/Markdown byte-for-byte and regenerates promoted presets. The paper's preregistration explicitly names song/EP fixture globs. Keep their paths and binary artifacts, including failed cycles, unless an authorized post-freeze migration reproduces both old and new behavior and preserves old run references. A single examples/experiment index could group their reader-facing presentation now without changing physical paths.

### 5.6 Agents, process, owner and prompt kit

agents/ contains operational resume prompts, steering and readiness; process/ already contains cleanup inventories, scripts consolidation and C++ renames. Add navigation that distinguishes public scientific record from working agent instructions. Reuse process/cleanup-2026-12 and scripts-consolidation-plan.md rather than inventing competing cleanup tracks. Keep owner-facing validation/listening-loop historical documents clearly separate from the computational-only paper; no new human study or claims of human approval. Prompt-kit should indicate whether a document is exploratory, shipped or historical. Do not treat a prompt as evidence of efficacy.

### 5.7 PDFs, privacy, licenses

docs/lab/pdf contains a .gitignore, not the source archive. MG-doc is private and includes copyrighted material; do not mirror it into public MidiGenesis, upload extracted full texts, or include credentials/private paths in public-facing docs. Public research artifacts should use concise attributed findings, canonical citation identifiers and lawful open-source/derived data; unknown license does not grant redistribution. Review generated files and histories for secrets, provider responses, personal information and proprietary/copyrighted material before publication. Keep the local protected holdout and backup completely untouched: no listing, hashing, copying, deleting, or moving. Do not place them in a public or private archival migration.

## 6. Classification and source-of-truth policy

Introduce a lightweight inventory (for example Markdown table or CSV generated from the Git tree, chosen by lead) with the following fields: path, role/owner, document class, canonical inputs, generator, consumers, status, retention, visibility, and protected hash or original commit. The manifest itself is documentation, not another authoritative feature ledger. Use existing inventories where possible.

| Class | Default handling |
|---|---|
| Active normative | Keep path, owner and required schema; no deletion |
| Frozen scientific input | Preserve exact bytes, hash, path and historical commit; no cosmetic edits |
| Run/evidence output | Preserve original; derived presentation may be added separately |
| Generated view | Document producer and reproduction command; retain while referenced |
| Historical decision/review | Keep dated snapshot and provenance; index, do not erase |
| Public explanatory | Concise, canonical link, status and scope; avoid redundant copies |
| Private-local/restricted | Ignore and protect; no public redistribution |
| Candidate redundant | Require exact comparison, caller proof, owner decision and rollback before removal |

Recommended documentation conventions: start with purpose, owner, status, source/commit if applicable, and next navigation link; use stable anchors and relative paths; distinguish tested, observed, design, planned, and unknown. Every date-sensitive status should be derived from its source or labeled as of a specific commit. Avoid requiring every historical Markdown file to be rewritten to comply with this convention.

## 7. Safe migration procedure (only after approval)

### Phase 0 — Inventory and dependency graph

Pin main/research heads; record exact file paths, Git blob SHAs and byte counts. Resolve the authoritative owners. Use repository-wide fixed-string search for each candidate path and basename, including CLAUDE.md, .specify, specs, CMake, CTest, scripts, src/include, Python/C++ tools, generated JSON/CSV, CI, docs and links. Search dynamic path construction, directory globs, manifest hashes and schema readers; direct grep alone misses dynamic dependencies. Do not search or inspect protected holdout directories. Inspect existing cleanup inventory and current engineering migration map. Include external citations and published commit links where known. Mark unknown consumers as blockers to moving, not proof of absence.

### Phase 1 — Additive reader navigation

Propose only short reader guides, navigation links and status summaries: paper/README.md, a top section in lab/README.md preserving MG-255 content, and perhaps an engineering index if the actual existing index does not already serve. Avoid extra manual dashboards. Use scoped documentation-only commits, lead-approved timing, and validate links/anchors. No changes to current canonical paths, scripts, frozen content, results or ledger. If active work risks overlap, defer without blocking research.

### Phase 2 — Compare and rationalize generated views

For each generated document identify generator and input SHA, reproduce in an isolated scratch checkout, compare exact expected content, and identify every consumer. Propose retaining one canonical input and documented output policy. Verify that source integration reproduces all current counted/contrary links and 20 claims/80 reasons before/after any later approved restructuring. Preserve historical inputs and hashes. Do not modify the active integration code solely for tidiness.

### Phase 3 — Optional physical archive migration

Only after the evidence window closes or owner explicitly authorizes a scientifically safe alternative, propose per-path old -> new mapping, stable legacy links or redirect stubs where safe, test plan and rollback. Use small ordinary Git commits on an isolated branch; do not rewrite history. Preserve exact content hashes for evidence. Update references only for approved moves; keep archived historical references to original immutable commits. If any frozen input path changes, consult the existing governance and reproduction requirements; prefer retaining it indefinitely. No path changes for a registered experiment in progress.

### Phase 4 — Verify before merge

Engineering lead owns build/test/governance gates and merge. Use the current supported CMake/CTest and repository tools (do not resurrect retired scripts or invent new build tools); check actual documented target names/presets. Research lead independently verifies source registry, counts, argument integration, manuscript references, artifact manifest and all freeze/equivalence checks using allowed inputs. Test GitHub-relative links and anchors, schema loading, dynamic glob resolution, documented CLI examples and generated-file reproducibility. Compare evidence identities against the baseline; no new treatment or holdout runs merely for cleanup. PM confirms owner-approved scope, role ownership, path map, no hidden blocker and safe merge window. Use non-force fast-forward/normal merge as appropriate. Roll back via an ordinary revert if regression occurs; no destruction of historical evidence.

## 8. Prioritized proposed work register

This is a proposed cleanup backlog, not an engineering/research ledger or activation of new feature IDs.

| ID | Priority | Proposed work | Acceptance |
|---|---|---|---|
| CLEAN-01 | First | Add concise paper reader guide | All six paths resolve; draft and review status accurate; no frozen edits |
| CLEAN-02 | First | Add lab landing navigation preserving MG-255 | Existing guide, commands and discovery results retained; one front door |
| CLEAN-03 | First | Source/evidence ownership and visibility map | Canonical input/output fields and private restrictions explicit |
| CLEAN-04 | First | Review-history index and negative-result discoverability | All prior waves, unresolved findings and limitations reachable |
| CLEAN-05 | First | Engineering and round navigation | Active plans clearly distinguished from archives; no manual competing ledger |
| CLEAN-06 | High | Paper path/dependency audit | Actual glob/caller references and protected hashes, no guesswork |
| CLEAN-07 | High | Lab-wide path/dependency inventory | All areas classified, current code migration and existing cleanup maps reconciled |
| CLEAN-08 | High | Generated-source/view duplication review | Before/after equivalence proven in scratch; no deletion without approval |
| CLEAN-09 | High | Public artifact license/privacy review | No restricted source PDFs, tokens, private transcripts or holdout; lawful derived records |
| CLEAN-10 | Later | Concise publication manuscript + supplement proposal | Full argument and all limitations preserved, venue suitability documented |
| CLEAN-11 | Later | Historical records index / optional archive moves | Original commit/path/hashes and callers preserved, authorized post-freeze |
| CLEAN-12 | Later | Regression/governance/link checks | Current tests, stable refs, identical evidence semantics and rollback verified |

## 9. Suggested measurable success criteria

These are navigation and maintenance goals, not new paper or freeze requirements.

- A first-time visitor can locate the paper, limitations, evidence, source bibliography, reproduction recipe and review history directly from one reader guide.
- The paper root has a small number of *presented* reader-facing links; underlying files and registered paths need not be reduced.
- Every active normative/frozen document and generated view has an identified owner and source-of-truth policy.
- Zero accidental modification of frozen hashes, original negative results, source-level verdict history or experiment paths.
- Zero unapproved private PDF, raw transcript, credentials or protected holdout exposure.
- All new navigation links valid; no competing manual status ledger.
- A reproducible path map and tested rollback exist for any later physical move; if a dependency is uncertain, retain the file in place.

File count alone is a poor goal. A 548-file research record that is navigable and independently verifiable is preferable to a superficially clean ten-file paper with missing provenance. Do not promise a particular deletion count or size reduction before dependency audit.

## 10. Role coordination and scope

Research lead owns paper navigation, literature metadata, review status and source provenance. Engineering lead owns actual C++/CMake tooling, build/test consumers, active ledger and safe merge windows. PM reconciles owner decisions and prioritizes non-disruptive work. No one should treat this document as approval to merge or alter another role's active work. The current evidence-build migration and registered runs take priority over cosmetic cleanup.

The current change adds this proposal and updates the requested critical review only. It does not change the lab README, paper files, frozen registrations, source code, active ledgers, or any existing artifact path. No full path-level dependency scan or build/test execution has been performed for this proposal. The counts are verified from the Git tree; suggested classifications are provisional judgments requiring role-owner review. This is deliberately the safest first step.

## 11. Optional one-shot for the current research session — planning only

```text
Read docs/lab/clean.md and docs/lab/research-review.md from origin/main. The owner requests recommendations for a clean, public-facing lab and paper folder without overcrowding. Continue the existing research session; do not restart, pause engineering, move/delete files, edit frozen protocols or open the protected holdout. Treat clean.md as an advisory proposal, not authorization to execute a cleanup round.

Reconcile live paths with the existing process/cleanup-2026-12, scripts-consolidation-plan, C++ migration map and owner-approved Round 7 engineering-before-freeze plan. Prepare a dependency-aware, minimal public navigation proposal: concise paper README, lab landing section that preserves the MG-255 discovery-lab guide, links to canonical paper, assertion outline, experiments, evidence/source register, artifact reproduction and review history. Clearly label simulated agent reviews, drafts, design hypotheses and measured results. Keep all contrary evidence and current research-review findings visible. Private MG-doc remains private; no copied PDFs or extracted full text in public artifacts.

Propose source-of-truth and retention classifications for every paper/lab area and a path/caller inventory before any physical archive move. Use existing tooling and role boundaries; no new MG/RP IDs, ledger writes, migrations or builds without authorization. No cleanup should disrupt evidence freeze, active gates or ongoing literature audit. Send PM/engineering a concise proposal with current SHAs, protected paths, link validation and safe timing. Keep any implementation proposal separate from the independently verified source audit. Ask the owner only for actual decisions needed to execute later changes; do not re-ask existing decisions.
```

## 12. Execution record (research lead, 2026-12-07, baseline main 453d19d2e)

Done, as additive changes only (no file moved, deleted or rewritten; no frozen file touched):

- **CLEAN-01** reader guide: [paper/README.md](paper/README.md). It has six entry points, current status, the measured, design, planned and not-tested split, the review history and the authoritative-versus-derived table, checked against the docstrings of `tools/integrate.py` and `tools/build_sources.py`.
- **CLEAN-02** lab landing: a navigation section added at the top of [README.md](README.md). The MG-255 discovery-lab guide below it is unchanged, byte for byte.
- **CLEAN-03 and CLEAN-04**: covered by the paper guide's authoritative-versus-derived table and its review-history table. Every review wave stays reachable as written.
- **CLEAN-06 and CLEAN-07** inventory: [process/cleanup-2026-12/lab-inventory.csv](process/cleanup-2026-12/lab-inventory.csv). It holds all 2,655 tracked files with bytes, git blob, last commit, class, owner, the count of code and document files that name each path, examples and identical copies. The counts come from a token index of every tracked text file. Paths built at run time (directory globs, load order) are not seen, so a count of 0 means "not named", not "unused".
- **CLEAN-09** quick public-artifact check: no tracked PDF under docs/lab, and no API key, access token or private-key pattern found by a pattern search. This is not a full licence review.

Findings that change the plan:

- **No duplicated documents.** The only byte-identical files are 22 groups of small per-feature stubs in `engineering/research/register/feature-map/` (one record per MG id, identical because the content is generic) and three empty search results in `paper/lit/candidates/scout-contra/`. The empty results are a negative-result record. Neither group is redundant.
- **1,255 files are named nowhere, but they are not unused.** 1,140 are engineering per-feature records; the rest are discovery cycles (read by `lab_tool check`), song MIDI fixtures, `paper/lit/candidates/` searches and the two simulated review waves, which the paper tools load by directory and in load order. Removing them would change counts or break checks.

Deferred, with the reason and the earliest safe time:

| Item | Reason | Earliest |
|---|---|---|
| Physical archive of `paper/lit/`, `review2/`, `peer-review/`, `audit/` | `integrate.py`, `build_sources.py` and `reread_audit.py` load these folders by glob and in load order; counts would change; the paper is pinned | after the Round 6 evidence pack and Paper v2, with a before/after integration diff (CLEAN-08, CLEAN-11) |
| Any change under `round6/` | frozen registration and generator; entry hashes | never for the frozen files; navigation only |
| `paper/v2/` reorganisation | pre-run notes and rules are fixed before results | after Paper v2 |
| `engineering/` (1,776 files) | engineering-owned; ledger, report and gate dependencies; Round 7 work is active | proposal sent to engineering for a window after the freeze |
| Generated views (`sources.csv`, `SOURCES.md`, `assertionoutline.md`, the matrix) made generated-on-demand | named by documents and checks; reproduction must be shown first | after Paper v2 |
| Loose root files (`engineering-plan.md`, `mcp-trial.md`, `production-strategy.md`, `ai-songwriting-agenda.md`, `literature-llm-composition.md`, `pipeline-map.md`) grouped into a folder | each is named by 6 to 66 other files | post-freeze move with a path map, if the owner wants it |
| Concise venue manuscript and supplement (CLEAN-10) | Paper v2 results not yet in | after Paper v2 |
| Full licence and privacy review of derived records (CLEAN-09) | needs per-source licence data | with the next source-register update |

### 12.1 Before the freeze (owner decision relayed by the PM, 2026-12-07: "have research and engineering do their cleanups before the freeze")

- **Archive moves replaced by archiving in place (lead decision, reversible).** Measured with `git grep` at 1a080fa16:
  - `paper/lit/` is named by 360 gated `specs/` files, by `.autonomy`, by frozen `round6/` documents and by engineering C++ that reads it at run time (`tools/repo_check/checks/style_band_sources.cpp`, which loads `lit/C13.json`, `C15.json` and `C16.json`). It is also the authoritative record folder, not an archive.
  - `review2/` and `peer-review/` are cited by the pinned `manuscript.md` and by 1 and 6 gated specs.
  - `audit/` is cited by 14 gated specs.
  - Each loose root note is cited by 1-43 gated or frozen files.

  Moving any of them would leave references in records that may not be edited. So each folder now has a status README (historical, what superseded it, why it stays), and `README.md` has a status table for the root notes. No file was moved (43eada558).
- **Generated views (CLEAN-08): they reproduce.** `tools/integrate.py` and `tools/build_sources.py --offline` were rerun on a scratch copy of `docs/lab/paper` at 43eada558. All 13 derived files match the committed ones except for three expected differences:
  - line endings: the tools write CRLF on Windows, and git stores LF;
  - the `generated` date in `sources.json`;
  - the cache-folder path in the source views, which came from the scratch location.

  `build_sources.py` reported 0 network requests. The views stay tracked, because documents and checks name them, and they can be rebuilt from the records at any time.
- **Licence and privacy (CLEAN-09): no fixes needed.** Scan at 45e8b3f1d over `paper/lit`, `audit`, `review2`, `peer-review`, `evidence-register.json` and `sources.json`:
  - quotation fields: 453, at most 14 words each (median 10);
  - `context` and `full_text` fields: the reviewers' own paraphrases and locators (at most 71 words);
  - no tracked PDF, `.txt` extract or other full-text file under `docs/lab` (`docs/lab/pdf` holds only its `.gitignore`);
  - no personal email address, local user path or credential (the one `@` match is a DOI-style file name);
  - sources carry DOI, arXiv or official URLs; 360 of the register's sources record a licence.
- Not taken before the freeze:
  - `round6/`, which is frozen;
  - a `paper/v2/` reorganisation, because it holds the pre-run rows and the paid-supplement registration;
  - the concise manuscript, which needs Round 6 results;
  - `engineering/`, which engineering is cleaning up itself.

### 12.2 Paper folder moves (owner decision 2026-12-07, branch research/paper-moves)

- Owner, relayed by the PM: "move the folder and edit the sealed records", then "dont touch the experiment regrestration".
- Owner, in the research session: `paper/v2/decision-rules.md` "Leave unedited"; root notes "Keep them in place".
- Moved with `git mv`, history kept:
  - `paper/lit` → `paper/evidence/literature`
  - `paper/peer-review` → `paper/archive/review-wave1`
  - `paper/review2` → `paper/archive/review-wave2`
  - `paper/audit` → `paper/archive/reread-audit`

  The full map and the files left naming an old path are in [process/cleanup-2026-12/path-map.md](process/cleanup-2026-12/path-map.md). Sections 12 and 12.1 above keep the old names as a dated record.
- References were rewritten as clean prefix pairs, in every research-owned file. This covers the research specs `specs/rp-*`, which no frozen check covers, the research ledger, the paper tools (including four tools that built paths from folder names), and the Round 6 generator sources and outputs. The outputs got path-only edits; the entry hashes are unchanged and `validate_round6.py` reports 0 errors.
- Engineering-owned files change in the same merge, through chore C39's `mg_ledger repath`. No registration file cites or hashes these folders, so nothing registered changed.
- Before and after: `integrate.py` and `build_sources.py --offline` were rerun on the moved tree. The 13 views differ from the pre-move views in 4 lines, all explained by the path mapping, and the source register still has 697 works. A first run caught 4 tools that build paths from folder names (`os.path.join("lit", ...)`): `build_sources.py` had found 17 works instead of 697. They were fixed before this result.
