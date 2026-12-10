# R8F43 Final documentation content and count/link acceptance: planning note (static, no ids yet)

Lead brief 2026-12-09. Plan handle: round8-master-plan.md §R8F43, line 612 (phase 7; entry F41 engineering
stabilization, 02, 03; documentation and independent editorial QA). The content list is at line 1159. Its count and
link checker is R8F44 (AC01-AC06, lines 983-988). Owner direction 2026-12-09: fewer than 40 docs in total, deleted
rather than archived.

## Scope and acceptance references

- Plain Markdown only, roughly 12-14 files, at most 39 across the union of the docs tree and ordinary prose anywhere.
  No archive and no Sphinx. No active specs on the merge candidate. Only real tool config is exempt.
- Exit: the exact list is counted; a planted 40th file and disguised prose both fail; source references and commands
  are verified; no doc is read by a native path; RC1 material stays internal; F41 readiness is final.
- AC01 First song: README and the user guide give an offline MIDI/export task that works; a stale command is caught.
- AC02 Composer: recipe and scope examples reproduce real MIDI; an unverified quality label is rejected.
- AC03 Reference: CLI, MGL and MCP examples are checked against the real executable or schema; an invented command
  fails.
- AC04 Engineering: a contributor follows the build/test instructions; docs are not machine input; a stale path or
  flag is caught.
- AC05 Research: the paper and outline stay internal; the new paper's rationale is separate; nothing is published
  without authorization.
- AC06 Consolidation: old navigation and steering duplicates are mapped and then pruned, leaving single canonical
  instructions and history references. Missing critical content blocks the prune.
- F44 checks: AC01 39 passes and 40 fails, with no docs-tree vs root loophole; AC02 prose moved into a data folder
  still counts; AC03 only approved tool config is exempt; AC04 links; AC05 spec absence; AC06 native independence.

## Today's count (tracked files on this branch, cut from main e0315191c; out/ is untracked and out/r6-holdout was never walked)

| Where | Markdown files | Notes |
|---|---|---|
| specs/ | 9,959 | Spec Kit folders of every MG/RP feature; F43 requires none active on the merge candidate |
| docs/lab/ | 936 | engineering 602 (round3 296, round6 174, round7 54, round4 21, round5 9, archive 6, others), paper 123, reference 65 (mostly generated catalogs), eng-support 28, research-review-audit 22, design 19, prompt-kit 9, process 9, agents 9, round6 8, round7 8, cycles 8, 12 root notes, small folders |
| docs/ outside lab | 18 | README, architecture/README, cli/README + provider-state, guides (7), licenses/THIRD_PARTY_NOTICES, mcp (2), mgl (3), samples/README |
| repository root | 3 | README.md, CONTRIBUTING.md, CLAUDE.md |
| tests/ | 137 | mostly fixtures and planted inputs (fixtures/r6 28, evidence/freeze 14, evidence/runner 11, governance/r7 8, ...), a few READMEs |
| .claude/skills | 21 | Spec Kit skills (11) and the R6 experiment skills (10) |
| .specify | 6 | constitution and Spec Kit templates |
| scripts/, examples/ | 3 | README files |
| **Total** | **11,083** | 1,124 outside specs/ |

Other prose under docs/lab: 1,831 non-Markdown tracked files (JSON, CSV, MGL, MIDI, SVG and so on), plus two .txt
records in round6 (bin-root-release-manifest.txt, qt-listing.txt). docs/lab/pdf has no tracked files.

## Dependencies that block a plain delete

1. **Registration paths** (tools/ledger/repath.cpp:21-28 kRegistrationFixed and :32-33 kRegistrationWords; never edit
   them, even path-only):
   - docs/lab/round6/experiments-r6.md, whose E-entries are hashed in scripts/experiments/frozen.json `entries`;
   - docs/lab/engineering/rounds/round6/claim-table-rules.md (sha256 in frozen.json `claim_table_rules`);
   - docs/lab/paper/v2/deviation-log.md and docs/lab/paper/deviations.md;
   - scripts/experiments/frozen.json and multiplicity_registry.json;
   - every tracked `*frozen.json` and the paths it names: docs/lab/engineering/rounds/round6/contracts/
     order-profiles.frozen.json -> order-profiles.md, seam-metrics.frozen.json -> seam-metrics.md, plus the test
     fixtures' frozen.json files.

   These stay byte-identical and in place until the X06 closeout. Deleting them afterwards needs the owner's decision,
   because the runs of record and the MG-769 freeze cite them. History is kept by commit SHA.
2. **Recorded evidence**:
   - every ledger feature's `spec_path` points into specs/;
   - `.autonomy/evidence/**` logs and the MG-867/869 retired-checks tables point at specs/ and docs/lab paths;
   - the MG-769 freeze manifest docs/lab/engineering/rounds/round6/bin-root-release-manifest.txt (commit cddd8b152)
     is compared before each run window;
   - `mg_ledger evidence` and `owner-review --write` write docs/lab/engineering/reports/feature-evidence.md and
     docs/lab/engineering/rounds/round2/owner-review.md, and governance.owner_review fails when they are stale
     (tools/ledger/generated.cpp, premerge.cpp, reports_cli.cpp).

   Deleting specs/ and these reports needs F02 (reader/provenance seam), the F03 retirement of the checks that read
   them, and the owner's decision on the ledger after X06.
3. **Native reads of docs** (F44-AC06 "no docs read by native paths"):
   - 179 existing .md files and 151 data paths under docs/ are named in src/, tools/, tests/, cmake/ or scripts/
     (string grep, fixtures excluded). Most come from the F03 replace/retire doc checks; those disappear with F03.
   - Product build inputs under docs/: src/CMakeLists.txt:52 (round3/design/tokens.json), :70 (round3/design/icons/
     *.svg) and :106 (round4/ux/ia-catalogue.json).
   - Machine data: docs/cli/schema/*.json, docs/mgl/grammar/*, docs/mgl/mgl-1.schema.json, docs/metrics/*.json,
     docs/mcp/tool-registry.schema.json, docs/licenses/dependencies.json, docs/architecture/dependency-rules.json,
     docs/catalog/fixtures.json and docs/samples/*.
   - Generated catalogs read back by tests: docs/lab/reference/cli/command-catalog.md, parity-map.json and
     parity-report.md (src/cli/studio_catalog.cpp, cmake/regen_generated.cmake).

   All of these move to a resources path (for example `resources/`) under F02/F07 before F43, or become build
   outputs. The src/ comments that cite doc paths (src/mcp/main.cpp:3, :127; src/cli/studio_provider.cpp:1;
   src/mgl/directives.cpp:91) need their text updated, not a seam.
4. **Install**: cmake/MidiGenesisInstall.cmake installs README.md and docs/licenses/THIRD_PARTY_NOTICES.md (and the
   licence texts). Both stay.

## Proposed final set (14 counted files plus approved config)

| # | File | Content (line 1159) | Merged from (then deleted) |
|---|---|---|---|
| 1 | README.md | first song, install, offline default, links | README.md, docs/README.md, examples/README.md |
| 2 | CONTRIBUTING.md | contributor entry, pointer to the handbook | CONTRIBUTING.md |
| 3 | docs/user-guide.md | Compose, Listen, Explore, Shape, Export; offline and AI consent; real DAW steps; troubleshooting | docs/guides/quickstart, professional, troubleshooting, ai-composer, privacy-security (user part); docs/cli/provider-state.md (user part); docs/lab/eng-support DAW notes |
| 4 | docs/composer-guide.md | recipes, theory, engines, song/album strategy | docs/guides/engines.md; docs/lab/engine-cookbook, production-strategy, songwriter-guide, ai-songwriting-agenda; prompt-kit (user part) |
| 5 | docs/reference.md | MGL, CLI, MCP and file formats (prose only; schemas move to resources) | docs/mgl/README, grammar.md, grammar/versioning.md; docs/cli/README; docs/mcp/README, tool-catalog.md (generated part becomes a build output); docs/lab/reference/** prose |
| 6 | docs/engineering.md | architecture, build, test, platforms, experiment kit, release and packaging, security and threat model | docs/architecture/README; docs/guides/build.md; docs/lab/engineering/security/*, release/*, reports/performance.md; scripts/README, scripts/experiments/README; docs/lab/pipeline-map.md |
| 7 | docs/governance.md | the one canonical process: roles, ledger, gates, slots, owner decisions in force | CLAUDE.md process sections (owner), docs/lab/process/*, docs/lab/agents/*, steer.md, round plans' standing rules |
| 8 | docs/history.md | per-round summaries with commit SHAs and ledger id ranges, replacing every round folder | docs/lab/engineering/rounds/** (round2-8 plans, archive), cycles, final reports |
| 9 | docs/research/assertion-outline.md | the owner's claims/reasons/evidence outline | docs/lab/paper outline files |
| 10 | docs/research/paper.md | internal manuscript (RC1 exploratory, internal only) | docs/lab/paper/** (v2 text) |
| 11 | docs/research/study-protocol.md | the new peer-reviewed study on the 400 USD budget | docs/lab/research-review-audit/rev14 draft, round7/baseline-readiness-note |
| 12 | docs/research/evidence-register.md | sources, claims and limitations (the source register and research register in one) | docs/lab/engineering/research/*, literature notes, docs/lab/research-review.md |
| 13 | docs/licenses/THIRD_PARTY_NOTICES.md | legal notices (installed) | unchanged |
| 14 | docs/samples.md | the shipped sample songs and how to open them | docs/samples/README.md |

Approved config, not counted (F44-AC03, owner to confirm): .specify/** (constitution and templates), the Spec Kit
skills in .claude/skills/speckit-*, and CLAUDE.md if the owner treats it as agent config. Recommended default: count
CLAUDE.md, because it carries prose rules; that brings the total to 15. The R6 experiment skills (.claude/skills/r6-*)
become kit skills under F46 or are deleted after X06.

Not counted, but must be data (F44-AC02): test fixtures and planted inputs under tests/ that a test reads. Each needs
a reader named in the per-area list. Test READMEs (album_export, script/census, r6_archive and others) merge into
docs/engineering.md and are deleted.

## Keep, merge or delete map (by area)

| Area | Files | Action |
|---|---|---|
| specs/ | 9,959 | delete on the merge candidate after X06 (AC05 spec absence); ledger spec_path and evidence point to commit SHAs (F02); owner decision because CLAUDE.md says "Preserve historical specs/evidence" |
| docs/lab/engineering/rounds/round3..5, archive | 332 | delete; one history.md section per round |
| docs/lab/engineering/rounds/round6 | 174 | keep registration files byte-identical until X06 (see above); merge the standing rules into governance.md; delete the rest after X06 |
| docs/lab/engineering/rounds/round7, round8 | 58 | merge the durable parts (platform rules, equivalence method) into engineering.md; delete after Round 8 is absorbed (the plan prunes itself, line 612) |
| docs/lab/engineering/security, release, research, reports | about 15 | merge into engineering.md and evidence-register.md; generated reports go away with the ledger decision |
| docs/lab/paper | 123 | registration files stay until X06; manuscript and outline merge into research/*.md (internal); the rest is deleted |
| docs/lab/reference | 65 | generated catalogs become build outputs or resources; prose merges into reference.md |
| docs/lab/eng-support, design, prompt-kit, process, agents, cycles, round6, round7, research-review-audit, root notes, small folders | about 150 | merge the useful content into the 14 (AC06 map first), then delete |
| docs/ outside lab | 18 | merge into user-guide, reference, engineering and samples; keep THIRD_PARTY_NOTICES |
| tests/ Markdown | 137 | fixtures stay as data with a named reader; READMEs merge and are deleted |
| .claude, .specify | 27 | approved config (owner to confirm the list) |

## File ownership (proposed)

The 14 final files; deletions under docs/ and docs/lab/ (except the registration files until the owner's go);
test READMEs. Not owned: tools/ledger/repath.cpp and its registration list (never edited), resources moves (F02/F07),
the governance checks (F03), and the count/link checker (F44).

## Predecessors

F41 engineering stabilization (docs written last, on the qualified candidate); F02 (reader/provenance seam, spec
absence); F03 (doc checks retired or replaced first, otherwise deleting docs breaks CTest); F07 (resources out of
docs/); F44 (count, link and native-independence checks); X06 closeout and the owner's decisions on the registration
files, specs/ and the ledger.

## Independent oracle and test plan

- F44 count: the exact list of 14 (or 15) passes; a planted 40th fails; a guide renamed into a data folder still
  counts; a disguised prose file in .claude fails.
- Commands and examples: every command block in the README and guides runs against the candidate binaries
  (offline). An invented command and a stale flag both fail (AC01, AC03, AC04).
- Links: local anchors and cited commit SHAs resolve with no network fetch (F44-AC04).
- Native independence: a build and test trace on the candidate shows no read under docs/; a planted docs read fails
  (F44-AC06).
- Editorial QA: the AC06 map lists each deleted file, where its useful content went, or "dropped" with a reason.
  Critical content without a destination blocks the delete.

## Risks

- Deleting specs/ conflicts with CLAUDE.md "Preserve historical specs/evidence" and with ledger spec_path. It needs
  an owner amendment and F02 first.
- The registration and freeze files may not move or change until the owner releases them after X06; a premature
  delete breaks frozen-spec checks and the MG-769 record.
- About 70 mg_repo_check checks read docs. Deleting docs before F03 turns the gate red.
- Generated catalogs (command-catalog.md, tool-catalog.md, parity report) are both docs and test inputs. Split them
  into a build output plus a short prose section first.
- A 14-file set leaves little room for research. The paper may need more than one file; the cap of 39 allows it.

## Open questions (recommended default)

1. Is CLAUDE.md counted? Default: yes (prose rules), and the process content moves into docs/governance.md so
   CLAUDE.md shrinks to pointers.
2. specs/ after X06: delete, with history by commit SHA? Default: yes, after F02 and an owner amendment of the
   "preserve historical specs" rule.
3. Registration files after X06: delete, or keep byte-identical as data outside the count? Default: keep until the
   400 USD study supersedes RC1, then delete on the owner's go.
4. The R6 experiment skills: default to rewriting them as F46 kit skills; delete the R6 versions after X06.
