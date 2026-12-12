# Backlog plan entries

Plan entries of the features allocated with `mg_ledger allocate --apply`, one per id, in id order. The ledger parser and `mg_ledger bind` read them after the earlier plans. Allocated entries are never edited or removed; later work gets a new id or an `amendments/NNN.md` file.

### Phase — Backlog

#### MG-1143 — mg_order reads start labels (CR-08)

**Dependency:** none. **Spec slug:** mg-1143-mg-order-reads-start-labels-cr-08. **Scope:** mg_order takes each id's start label (PRE/WIN/X06/T6/after paid window) from the backlog view and never offers a graph-closed id whose label is blocked as recordable. Steer section 6 "Proposed". **Acceptance:** `governance.mg_order_start_labels`: planted graph-closed X06 and T6 ids are absent from the recordable list and listed with their label; a PRE id with closed graph is offered; exit 0.

#### MG-1144 — FS-D: one identical validation call inside the fullsong window loop

**Dependency:** MG-1133, MG-1101. **Spec slug:** mg-1144-fs-d-one-identical-validation-call-inside. **Scope:** D1 shared validator with frozen issue-text hash; D2 strict P+ flag (full issue code/path/message, deterministic 20-line order); D3 negatives. One call after every draft in both arms; not a GEN tool, not a second route. **Acceptance:** `fullsong.fsd_same_call_both_arms`: mock adapter, spy = 0 sends; both arms call the validator once per draft with byte-equal issue text; planted arm-specific validator and hash mismatch fail.

#### MG-1145 — GEN adapter a: G1 census + G2 caps

**Dependency:** MG-1127, MG-1133, MG-1141, MG-1134, MG-1144. **Spec slug:** mg-1145-gen-adapter-a-g1-census-g2-caps. **Scope:** G1 census on the study build at 0 USD with projected-schema sha256 and handler digest; G2 serialized caps 16/20/24/16 with result and turn bounds. Guard: census/mock runs pause in quiet windows and never touch the frozen bin-root. **Acceptance:** `gen.census_digests` and `gen.serialized_caps`: census JSON lists every offered tool with both digests; requests at cap+1 byte/turn refused; planted schema drift changes the digest; spy = 0.

#### MG-1146 — GEN adapter b: G3 read-only context + G4 refusals

**Dependency:** MG-1145. **Spec slug:** mg-1146-gen-adapter-b-g3-read-only-context. **Scope:** G3 consumes MG-1133's validated read-only snapshot (no extra optional schemas); G4 ReadOnly enforcement and transitive-metric (scoring) refusal; no hidden tool-only constraint. **Acceptance:** `gen.readonly_context`: planted mutating handler and transitive metric call refused with codes; hidden-state/stale/other-cell snapshot refused; spy = 0.

#### MG-1147 — GEN adapter c: G5 replay, G6 complete mock F16, G7 receipts

**Dependency:** MG-1146, MG-1134. **Spec slug:** mg-1147-gen-adapter-c-g5-replay-g6-complete. **Scope:** G5 deterministic replay on disjoint fixtures, no cross-cell cache; G6 complete mock F16 (16/16 windows; 15/16 is a fail); G7 receipts written into the MG-1134 log. Census replay is an AC here, not an id (R9). Guard: census/mock runs pause in quiet windows and never touch the frozen bin-root. **Acceptance:** `gen.replay_no_cache`, `gen.mock_f16_complete`: replay byte-equal; planted cross-cell cache hit fails; 15/16 mock fails; receipt rows present in the 1134 tool-result log.

#### MG-1148 — NE5' a: independent endpoint harness and SMF multiset

**Dependency:** MG-1037, MG-1038, MG-1045, MG-1145, MG-1144. **Spec slug:** mg-1148-ne5-a-independent-endpoint-harness-and-smf. **Scope:** E1 harness + endpoint hash; E2 SMF note multiset through the independent parser (tests/oracles). Never links mg_core product code. **Acceptance:** `ne5.independent_multiset` plus a configure-time link check: endpoint target has no mg_core dependency; planted missing-window and empty-track songs fail; multiset equals hand fixtures.

#### MG-1149 — NE5' b: lineage, wire receipts, instrument errors, freeze

**Dependency:** MG-1148, MG-1134. **Spec slug:** mg-1149-ne5-b-lineage-wire-receipts-instrument-errors. **Scope:** E3 five-origin lineage check over the 1134 sidecar (unattributed notes counted, never trusted); E4 wire receipts; E5 instrument-error classes; E6 frozen version hash. Research RP-198 rule text and planted cases are input artifacts, not a ledger edge (avoids a cycle). **Acceptance:** `ne5.lineage_receipts`: the 13 + 7 planted Q10 cases give the expected class; instrument-error classes per arm reported; frozen hash recorded and a changed binary refused.

#### MG-1150 — NE6' a: sealed order, fresh workspace, block reservation

**Dependency:** MG-1079, MG-1127, MG-1134, MG-1027. **Spec slug:** mg-1150-ne6-a-sealed-order-fresh-workspace-block. **Scope:** N1 sealed order file and fresh isolated workspace per cell; N2 pair and block reservation only through the MG-1079 journal API (no second journal). **Acceptance:** `ne6.reserve_last_2u`: two concurrent drivers (zero sends) cannot both reserve the last 2U; sealed-order tamper refused; prior-cell planted candidate unreadable.

#### MG-1151 — NE6' b: own-PID kill/restart, operator log without Q

**Dependency:** MG-1150. **Spec slug:** mg-1151-ne6-b-own-pid-kill-restart-operator. **Scope:** N3 own PID tracking, kill and restart keep the hold (no release, no resend); N4 operator log without Q values. **Acceptance:** `ne6.kill_restart_hold`: killed child keeps its reservation, restart resumes the same cell without a send; log scan finds 0 Q fields.

#### MG-1152 — F0b-4 both-arm synthetic ceiling receipt

**Dependency:** MG-1147, MG-1127, MG-1133. **Spec slug:** mg-1152-f0b-4-both-arm-synthetic-ceiling-receipt. **Scope:** 0 USD mock receipt at one ceiling for both arms; denominator and domain committed before pricing; G1 rule (<= 4 of 40 paths stop on the ceiling in each arm). Feeds B1 item 1 (RT-reviewed). Guard: execution (not specify) pauses in quiet windows (E06/E13/E29/E41/E46/E49) and never touches the frozen bin-root. **Acceptance:** `mg_evidence f0b4-receipt --mock` exits 0 with spy = 0; receipt JSON has per-arm cap-stop counts and the pre-pricing domain hash; planted 5/40 arm reports G1 fail.

#### MG-1153 — Tokenizer bound report: E >= billed

**Dependency:** MG-1127, MG-1134. **Spec slug:** mg-1153-tokenizer-bound-report-e-billed. **Scope:** Offline report over recorded usage cost fields only (pre-fixed field list, labelled scale reference, never tuning): estimated bound E vs billed per row, margin stated. No home in steer. Guard: inputs are planted fixtures plus pre-fixed cost fields of lanes that have ended; no outcome fields (steer section 3). **Acceptance:** `mg_evidence token-bound --check` on planted usage fixtures: rc 0 when E >= billed on every row, rc 1 naming the row on a planted E < billed.

#### MG-1154 — Untrusted musical-text and tool-output boundary

**Dependency:** MG-1078. **Spec slug:** mg-1154-untrusted-musical-text-and-tool-output-boundary. **Scope:** Model text and tool output are typed allowed data only; no instruction execution or side effects; separate from MG-1080 redaction (IDEA-15, B2 band). **Acceptance:** `ai.untrusted_text_boundary`: planted instruction-bearing MGL comment, tool result and lyric field change no state and trigger no call; typed fields pass.

#### MG-1155 — Provider capability fingerprint

**Dependency:** MG-1031. **Spec slug:** mg-1155-provider-capability-fingerprint. **Scope:** Generic fingerprint of offered schema/settings per provider/model; unsupported route refused. GEN census stays the study subset (IDEA-13). Prior art MG-588/657 (pass) record parameters, not a fingerprint. **Acceptance:** `ai.capability_fingerprint`: changed model metadata changes the fingerprint; unsupported tool setting refused before send; spy = 0.

#### MG-1156 — DAW sandbox and writer receipt

**Dependency:** MG-1088, MG-1142. **Spec slug:** mg-1156-daw-sandbox-and-writer-receipt. **Scope:** Isolated automated REAPER run with a writer receipt distinguishing writer from host; no host claim before it. Not covered by 1088-1091 or 1142 (not_run only). **Acceptance:** `daw.sandbox_receipt`: receipt names host build, script hash and output hashes; without the sandbox the check prints NOT RUN and CTest shows skipped (1142 semantics).

#### MG-1157 — REAPER take-lane alignment

**Dependency:** MG-1156, MG-1090. **Spec slug:** mg-1157-reaper-take-lane-alignment. **Scope:** Aligned take lanes with independent offsets and source identities; automated only (R-11d). **Acceptance:** `daw.take_lane_alignment`: planted offset and identity swap fail; aligned fixture passes; no manual step.

#### MG-1158 — REAPER stems render (IDEA-10 slice 1)

**Dependency:** MG-1156, MG-1090. **Spec slug:** mg-1158-reaper-stems-render-idea-10-slice-1. **Scope:** Automated per-role stems from REAPER with explicit renderer, gain and latency policy. **Acceptance:** `daw.stems_render`: stem set equals the pack roles; latency and gain recorded; planted missing stem fails.

#### MG-1159 — Linear-mix reconstruction (IDEA-10 slice 2)

**Dependency:** MG-1158. **Spec slug:** mg-1159-linear-mix-reconstruction-idea-10-slice-2. **Scope:** Sum of stems reconstructs the mix within a stated tolerance under the 1158 policy. **Acceptance:** `daw.mix_reconstruction`: residual below tolerance on fixtures; planted gain error fails.

#### MG-1160 — Undoable section duplicate/move/delete

**Dependency:** MG-1066, MG-1061. **Spec slug:** mg-1160-undoable-section-duplicate-move-delete. **Scope:** Section edit operations with exact undo, locks and controller state preserved (NEW-5, after the 1061/1066 audit). **Acceptance:** `workspace.section_ops_undo`: duplicate/move/delete then undo restores the exact revision hash; locked track refused.

#### MG-1161 — Album stage contract

**Dependency:** MG-1111. **Spec slug:** mg-1161-album-stage-contract. **Scope:** Versioned compact album-stage contract with fixtures (row 31; before the OPP-26 ablation). **Acceptance:** `album.stage_contract`: schema version refusal, fixtures round-trip; planted truncated stage refused.

#### MG-1162 — Reproduction labels

**Dependency:** MG-954. **Spec slug:** mg-1162-reproduction-labels. **Scope:** Label contract per leg: same-host W, WSL (host/toolchain change), independent macOS only if verified, patched and not_run separate; a patched build is never "same-commit". Beside R19-11; the 1094 matrix is not a substitute. **Acceptance:** `evidence.reproduce_labels`: planted patched leg refused as same-commit; each label emitted with SHA, OS and toolchain Each leg also carries exactly one outcome label: exact / tolerance / unavailable; a planted tolerance leg is never labelled exact.

#### MG-1163 — Every-test audit record (OD-R8-15) (from the Round 8 plan, OD-R8-15; not in steer)

**Dependency:** MG-1005, MG-1004. **Spec slug:** mg-1163-every-test-audit-record-od-r8-15. **Scope:** One row per registered test and configuration (name, registration, properties, wall/CPU, assertions, consumers, mutation group, disposition, sign-off), generated from the MG-1005 census; MG-1014 already refuses tier entries without an audit row id, but no id produces the rows. **Acceptance:** `governance.test_audit_complete`: every census test x config has exactly one signed row with all required columns; planted missing/duplicate row fails.

#### MG-1164 — Named test groups instead of regex selection

**Dependency:** MG-1014, MG-1036. **Spec slug:** mg-1164-named-test-groups-instead-of-regex-selection. **Scope:** Every documented or scripted test selection uses a named test preset or a plain CTest label (e.g. `ctest --preset governance-docs`, `-L tier_gate`), not `-R` patterns. Today: 4 `"name": "^(governance|docs)\\."` filters and 4 `^tier_...$` label regexes in CMakePresets.json, `-R` in cmake/gate.cmake (2), linux-ci and macos-ci workflows, CLAUDE.md. **Acceptance:** `governance.no_regex_test_selection`: 0 `-R`/`-E` regex arguments and 0 regex-valued preset filters in CMakePresets.json, cmake/*.cmake, .github/workflows, CLAUDE.md and maintained docs (waiver mechanism's exact-name exclusion listed as the one exception); each documented group runs by preset or label name Same test set selected before and after (list diff = 0). Guard: the scan excludes research docs under docs/lab (RP-227 owns them) and every frozen or dated record (experiments-r6.md, deviations.md, rulings, preregistration text); CLAUDE.md research section changes only via RP-236.

#### MG-1165 — Plain test names without round prefixes

**Dependency:** MG-1033, MG-1087, MG-1163. **Spec slug:** mg-1165-plain-test-names-without-round-prefixes. **Scope:** Rename map from `governance.r6_*`, `research.r7_equiv_*`, `r8_*` etc. to plain capability names, applied after the test moves; old names kept resolvable for historical records. **Acceptance:** `governance.test_names_plain`: 0 registered names carry a round prefix; the rename map covers every old name exactly once; historical gate manifests still resolve through the map Guard: 0 diffs in frozen or registered files and the paper pin (6e97dd06, Table A1); research docs reworded under RP-235. Also covers research B25 test names (~210 `governance.r*_` names).

#### MG-1166 — Regex outside src: plain helpers or documented exceptions

**Dependency:** MG-1032, MG-1028. **Spec slug:** mg-1166-regex-outside-src-plain-helpers-or-documented. **Scope:** Extends MG-1032 (src) to tools/, tests/, cmake/: replace regex with named plain functions (starts-with, split, exact match); each retained regex gets a plain-English comment and an example. Baseline on round8/integ: 2,658 lines matching std::regex/MATCHES/REGEX across src, tools, tests, cmake. **Acceptance:** `governance.regex_budget`: regex uses outside an allowlist = 0; allowlist size reported and never grows; every allowlist entry has a comment and an example input Every check that reads docs/lab is documented in English (what it reads, what fails). Guard: the 23 registration paths byte-identical; tools/ledger/repath.cpp list not edited, even path-only.

#### MG-1167 — File and function size report (no quota) (from the Round 8 plan, R8F09)

**Dependency:** MG-1006, MG-1029. **Spec slug:** mg-1167-file-and-function-size-report-no-quota. **Scope:** Report of file and function lengths for src/, tools/, tests/ C++ and cmake/, listing the longest files and functions as refactor candidates. No line quota (master plan R8F09 stands); the report informs splits under MG-1029/1030. **Acceptance:** `governance.size_report`: always passes; writes a report with counts, the 20 longest files and functions, and the change since the last report; planted 81-line function appears in the list.

#### MG-1168 — Plain-English comments on public interfaces (from the Round 8 plan, R8F09)

**Dependency:** MG-1029, MG-1030. **Spec slug:** mg-1168-plain-english-comments-on-public-interfaces-from. **Scope:** Every declaration in public headers (include/) and every tools/ command entry has a one-line comment saying what it does in plain words; musical-intent comments per R8F09. **Acceptance:** `governance.header_comments`: 0 uncommented public declarations; planted uncommented one fails.

#### MG-1169 — Glossary and jargon check for maintained docs and READMEs

**Dependency:** none. **Spec slug:** mg-1169-glossary-and-jargon-check-for-maintained-docs. **Scope:** One plain glossary (X06, T6, EBR, gate, slot, token, ...); maintained docs and remaining READMEs define every abbreviation on first use or link the glossary; each README opens with "what this is / how to run it" without regex. "Maintained docs" means engineering-owned docs only; research docs join through RP-224; one shared glossary, owner: the lead. **Acceptance:** `docs.jargon_check`: every abbreviation (2+ capitals) in the maintained-doc list resolves to the glossary or a first-use definition; planted undefined term fails; README first section has no regex.

#### MG-1170 — CMake and script readability

**Dependency:** MG-1083. **Spec slug:** mg-1170-cmake-and-script-readability. **Scope:** Each cmake/*.cmake and scripts/experiments/*.py starts with a purpose comment; cmake/gate.cmake split into named functions; experiment step scripts within the CLAUDE.md 50-120 line rule; logic still in scripts moves to studio/mg_evidence commands per research's RP-226 findings (research B14), byte-identical outputs on dev fixtures. **Acceptance:** `governance.script_headers`: every listed file has a header comment; step scripts <= 120 lines; gate.cmake split into named functions listed in its header Byte-identical outputs on dev, synthetic and planted inputs. Guard: no edit to a file named in any *frozen.json or the registration list; no change reaches a running lane's binaries or scripts.

### Phase — Parked documentation (starts after rc.2; never deleted or archived)

#### MG-1171 — Docs metamodel

**Dependency:** none. **Spec slug:** mg-1171-docs-metamodel. **Scope:** Minimal typed metamodel (need types, link types, three authored levels plus optional, mandatory fields) and rule fixtures. **Acceptance:** docs CI: planted missing field, bad link type and cycle each fail; positive fixture passes.

#### MG-1172 — Locked docs environment

**Dependency:** MG-1171. **Spec slug:** mg-1172-locked-docs-environment. **Scope:** Pinned Sphinx, MyST, Sphinx-Needs with wheel hashes and recorded licences; no automatic downloads; one local docs command (CLAUDE.md Python exception already in place). **Acceptance:** clean build from checkout with no C++ compiler; lock check refuses an unpinned or unhashed wheel.

#### MG-1173 — Docs CI job

**Dependency:** MG-1171, MG-1172. **Spec slug:** mg-1173-docs-ci-job. **Scope:** Separate docs CI: warnings as errors, needs checks, offline link check, input allowlist, negative independence test (no product build/test reads manual/), performance budget. **Acceptance:** docs job green; planted product-side read of manual/ fails; no CMake target or gate step references docs.

#### MG-1174 — Test-to-requirement mapping file and JUnit adapter

**Dependency:** MG-1171, MG-1173. **Spec slug:** mg-1174-test-to-requirement-mapping-file-and-junit. **Scope:** Versioned explicit mapping file plus read-only JUnit/manifest adapter; no test registration or label changes; Sphinx-Test-Reports only if its fixture pilot passes (Q1). **Acceptance:** adapter shows stale/missing results as such; planted unmapped test and unknown requirement id reported.

#### MG-1175 — Read-only ledger views (MG and RP)

**Dependency:** MG-1171, MG-1173. **Spec slug:** mg-1175-read-only-ledger-views-mg-and-rp. **Scope:** Read-only adapters for both ledgers (MG and RP, decision 3 keeps them separate) with provenance and stale status; the ledgers stay the only status writers (research B21). **Acceptance:** planted stale ledger sha shown stale; adapter writes nothing (checked by file hashes).

#### MG-1176 — Stakeholder needs (new requirements, level 1)

**Dependency:** MG-1171, MG-1172, MG-1173, MG-1174, MG-1175. **Spec slug:** mg-1176-stakeholder-needs-new-requirements-level-1. **Scope:** Stakeholder needs, intended workflows and recovery inventory, top-down (Q3). **Acceptance:** every need has id, source, owner and at least one system-requirement link or an explicit "none yet".

#### MG-1177 — System requirements (new requirements, level 2)

**Dependency:** MG-1176. **Spec slug:** mg-1177-system-requirements-new-requirements-level-2. **Scope:** System requirements with independent acceptance and a disposition for every legacy obligation (FR/SC across specs/). **Acceptance:** 100% of legacy obligations in the pilot subsystem have a disposition; needs check finds 0 orphans.

#### MG-1178 — Architecture level (arc42, interfaces)

**Dependency:** MG-1177. **Spec slug:** mg-1178-architecture-level-arc42-interfaces. **Scope:** Component interfaces, arc42 skeleton, risk-based detailed design. **Acceptance:** each system requirement in the pilot maps to a component or an explicit gap.

#### MG-1179 — Shadow Spec Kit projection, then workflow pilot

**Dependency:** MG-1171, MG-1173. **Spec slug:** mg-1179-shadow-spec-kit-projection-then-workflow-pilot. **Scope:** Read-only projection of specs/ read in place at build time (no copies, MG-1099 amendment 001); later an owner-approved pilot of Spec Kit output changes. **Acceptance:** projection build leaves specs/ byte-identical and commits no rendered file; pilot runs all eight skills on a planted feature.

#### MG-1180 — Protected catalog, retired-spec resolver, tag policy

**Dependency:** MG-1086, MG-1003. **Spec slug:** mg-1180-protected-catalog-retired-spec-resolver-tag-policy. **Scope:** Protected path/byte catalog, resolver for retired spec records (exact commit/path/bytes), explicit owner tag policy, migration and negative tests. **Acceptance:** planted archive success and failures; historical record bytes equal after resolution; registration paths (repath.cpp) unchanged.

#### MG-1181 — Independent loss audit per wave

**Dependency:** MG-1180. **Spec slug:** mg-1181-independent-loss-audit-per-wave. **Scope:** Loss audit (DOCMOD AC-021) for every wave by a non-writer; the count check itself is MG-1126. **Acceptance:** each wave has a signed audit with 0 unmapped obligations.

#### MG-1182 — Release documentation build (wave 6)

**Dependency:** MG-1173, MG-1181. **Spec slug:** mg-1182-release-documentation-build-wave-6. **Scope:** Versioned HTML, PDF on demand, redaction allowlist, offline link integrity; publication is a separate owner action. **Acceptance:** clean HTML build; planted private path blocked by the allowlist.

#### MG-1183 — Parked-plan protection check

**Dependency:** MG-1099. **Spec slug:** mg-1183-parked-plan-protection-check. **Scope:** A check that the parked plan sources (steer 3294afcef section 11 text via commit, backlog.md DV rows, amendments/002, these spec folders) stay present and are never in a delete/archive list of MG-1112..1126 waves. **Acceptance:** `docs.parked_plan_protected`: planted deletion of a parked source in a wave list fails.

### Phase — Backlog

#### MG-1184 — Round-wording inventory and allow-list

**Dependency:** none. **Spec slug:** mg-1184-round-wording-inventory-and-allow-list. **Scope:** `mg_repo_check round-wording --inventory`: every live match (area, file, line, kind: test name, label, folder, identifier, CMake, preset, script, doc) and a reviewed allow-list of frozen paths. Allow-list also keeps: "review-round" literature files, docs/lab/round6 protected files and every *frozen.json (owner 18:22). One allow-list file shared with research RP-233; rows need path and reason; registration paths are read from mg_ledger, never edited. **Acceptance:** inventory TSV row count equals the plain grep count; every allow-list entry names its reason (registration path, dated block, gated spec, frozen record).

#### MG-1185 — `governance.no_round_wording` check

**Dependency:** MG-1184. **Spec slug:** mg-1185-governance-no-round-wording-check. **Scope:** Fails on round wording in any live file outside the allow-list; starts as a no-growth ratchet on the MG-1184 baseline and ends at zero. Plain string matching, no regex in the check's rules file. Research B27: uses the one shared allow-list file (MG-1184/RP-233); planted pass and fail fixtures; covers docs/lab and research Python for RP-235 acceptance. **Acceptance:** planted "round9" in a live file fails; same text in an allow-listed path passes; final state 0 live matches.

#### MG-1186 — Rename top-level round test files

**Dependency:** MG-1185, MG-1033. **Spec slug:** mg-1186-rename-top-level-round-test-files. **Scope:** tests/round3_*..round5_*.cmake and tests/r6_*.cmake (21 files) renamed by purpose; includes updated. **Acceptance:** must match `governance.no_round_wording` = 0 in its area and `ctest -N` test count old = new.

#### MG-1187 — Rename round fixture folders

**Dependency:** MG-1185, MG-1035. **Spec slug:** mg-1187-rename-round-fixture-folders. **Scope:** tests/fixtures/r6, r7, r8, round5 (404 files) moved to purpose names where no hash or registration path pins them; pinned ones stay with a pointer. **Acceptance:** must match `governance.no_round_wording` = 0 in its area and `ctest -N` test count old = new; pinned fixture hashes unchanged.

#### MG-1188 — Rename round test sub-folders

**Dependency:** MG-1185, MG-1033. **Spec slug:** mg-1188-rename-round-test-sub-folders. **Scope:** tests/governance/r6, r7, r8, tests/ledger_cpp/r8, tests/journeys/r6 (128 files) by purpose. Research B25: tests/r6 and tests/r7 (3,301 files) lose their round names through MG-1033's capability moves; this row checks none remain. **Acceptance:** must match `governance.no_round_wording` = 0 in its area and `ctest -N` test count old = new 0 tests/r[5-8] or tests/round* folders remain after MG-1033.

#### MG-1189 — Plain identifiers in include/ and Qt-free core

**Dependency:** MG-1185, MG-1029. **Spec slug:** mg-1189-plain-identifiers-in-include-and-qt-free. **Scope:** round-named identifiers in include/ and src/core..export renamed; any persisted string (schema/file keys) kept or migrated with a versioned migration test. **Acceptance:** must match `governance.no_round_wording` = 0 in its area and `ctest -N` test count old = new; old project files still load (migration test).

#### MG-1190 — Plain identifiers in the rest of src/

**Dependency:** MG-1189, MG-1030. **Spec slug:** mg-1190-plain-identifiers-in-the-rest-of-src. **Scope:** src/ai, cli, mcp, studio, workspace, shell: same rule as MG-1189. **Acceptance:** must match `governance.no_round_wording` = 0 in its area and `ctest -N` test count old = new; CLI command names unchanged or aliased.

#### MG-1191 — tools/ledger and tools/evidence without rounds

**Dependency:** MG-1185. **Spec slug:** mg-1191-tools-ledger-and-tools-evidence-without-rounds. **Scope:** round.cpp, round_amend6.cpp and round-named commands/options renamed (old flags kept as aliases); ledger dated round blocks untouched as data. Research B28: bind.cpp's round-plan glob and the plan generator read the backlog view (CR-19 plan.md); generated outputs identical for recorded features; frozen generator records kept. **Acceptance:** must match `governance.no_round_wording` = 0 in its area and `ctest -N` test count old = new; `mg_ledger validate` unchanged on the current ledger.

#### MG-1192 — CMake, presets and CI without rounds

**Dependency:** MG-1185, MG-1164. **Spec slug:** mg-1192-cmake-presets-and-ci-without-rounds. **Scope:** cmake/*.cmake, CMakePresets.json, root CMakeLists.txt, .github workflows. **Acceptance:** must match `governance.no_round_wording` = 0 in its area and `ctest -N` test count old = new; all three CIs green.

#### MG-1193 — scripts/ without rounds

**Dependency:** MG-1185, MG-1083. **Spec slug:** mg-1193-scripts-without-rounds. **Scope:** scripts/experiments and other live scripts (60 files); frozen entry scripts pinned by records stay. Research B29: round strings and names in scripts/experiments; frozen.json and registration entries untouched. **Acceptance:** must match `governance.no_round_wording` = 0 in its area and `ctest -N` test count old = new; outputs byte-identical on dev fixtures.

#### MG-1194 — Live engineering docs in backlog words

**Dependency:** MG-1185. **Spec slug:** mg-1194-live-engineering-docs-in-backlog-words. **Scope:** Public docs, README files and living engineering docs (steer.md, backlog, release, security, runbooks) reworded to "current work" and "feature backlog"; dated records untouched. CLAUDE.md wording is table E2. **Acceptance:** `governance.no_round_wording` = 0 in these files; links still resolve (MG-1053 check).

#### MG-1195 — One labelled history area

**Dependency:** MG-1184, MG-1194. **Spec slug:** mg-1195-one-labelled-history-area. **Scope:** Frozen engineering round records (docs/lab/engineering/rounds/, dated plans) move under one history folder only where no hash pin or repath.cpp registration path exists; the rest stay with a pointer README; readers updated. Research B26: also every engineering reader (62 files in tests, tools, scripts, cmake) of docs/lab/round* paths renamed by RP-234/237, updated in the same gated change as RP-234; this is the non-parked home for reader repoints that RP-223 waves need. **Acceptance:** registration-path list byte-identical; every moved file's blob hash unchanged; 0 dangling readers (MG-1053) Dangling-reader check (MG-1053 links + MG-1006 docs-read trace) fails on a planted dangling docs/lab reader before RP-223's first wave.

#### MG-1196 — Offline S5a local-Qwen critic command and facts-text printer

**Dependency:** none. **Spec slug:** mg-1196-offline-s5a-local-qwen-critic-command. **Scope:** Offline S5a local-Qwen critic command (loopback only, 0 USD, frozen kS5aSystem prompt) plus a released facts-text printer. Source: research RP-212 handoff E1-E5 (research/paper c37055734, specs/rp-212-local-qwen-critique-calibration/handoff.md). **Acceptance:** As drafted in the RP-212 handoff E1-E5 acceptance; loopback only, zero outbound non-loopback connections, 0 USD.

#### MG-1197 — RUN_SERIAL GUI and big serial tests to RESOURCE_LOCK

**Dependency:** MG-1014, MG-1087. **Spec slug:** mg-1197-run-serial-gui-and-big-serial-tests-to-resource-lock. **Scope:** Gate-time plan step 6a (owner PM session 19:40 EST): Qt/GUI tests that are RUN_SERIAL only because they start offscreen studio windows drop RUN_SERIAL and take one shared RESOURCE_LOCK qt-offscreen; cli.r6_studio_client_cli_parity, cli.r6_operator_authored_replay and governance.r6_journal_kill_points_3 take named RESOURCE_LOCKs only where the shared resource can be named, else stay serial with a written reason. Test names, Windows outputs and coverage unchanged. **Acceptance:** ctest -R <converted> --repeat until-fail:20 -j 24 green plus one neighbour set; governance/docs and build.tier* pass; test list identical before and after; serial count and serial wall from CTestCostData recorded before and after.

#### MG-1198 — RUN_SERIAL parallel-safe part b: governance, evidence, r6 process, ledger_cpp, repo_check

**Dependency:** MG-1014, MG-1087. **Spec slug:** mg-1198-run-serial-parallel-safe-governance-evidence. **Scope:** Gate-time plan step 6 part b (owner PM session 19:40 EST): RUN_SERIAL tests under tests/governance, tests/evidence, tests/r6 process, ledger_cpp and repo_check batches become parallel-safe with unique temp roots and named RESOURCE_LOCKs only for the real shared resource; RUN_SERIAL kept only for real process-tree kill timing with a written reason. Test names, Windows outputs, kill points and assertions unchanged; governance/temp_leak.cmake left to MG-1199. **Acceptance:** Per converted test: reason it was serial, the resource now locked, ctest -R <converted> --repeat until-fail:20 -j 24 green plus one neighbour set; a planted shared-temp collision still fails; test list identical before and after; serial count and serial wall from CTestCostData recorded before and after.

#### MG-1199 — temp_leak first-run per-test temp check

**Dependency:** MG-1014, MG-1087. **Spec slug:** mg-1199-temp-leak-first-run-per-test-check. **Scope:** Gate-time plan step 2: governance.temp_leak stops re-running representative tests; each test gets a first-run per-test temp root (on MG-1034's per-test temp reset) with a before/after leak check in fixture cleanup, leaks captured before cleanup. research.r6_e51 leaves the default re-run list and runs only under -DGATE_EXTENDED=ON. Same roots as today's scope. **Acceptance:** Planted leaked file and planted leaked child process still fail; same roots as today's scope; old = new on the current leftovers list; default-tier temp_leak no longer runs research.r6_e51, GATE_EXTENDED run still does.

#### MG-1200 — Slowest default-tier tests: journal kill-point family, kill census, catalog sufficiency

**Dependency:** MG-1014, MG-1087, MG-1197. **Spec slug:** mg-1200-slowest-default-tier-tests-journal-census-catalog. **Scope:** Gate-time plan step 7, scoped by the build engineer review of mg1200-slowest10.md: rows #1/#3/#4/#10 (governance.r6_journal_kill_points 1-4 and r6_journal_atomic via a FIXTURES_SETUP/REQUIRED shared reference fixture, per-shard unique copy dirs, KPT-005 independent planting kept exactly, 8 shards with fallback to 4), #2 (cli.r6_studio_script_kill_census: import once and copy, 4 song shards; helper exe swap left out) and #5 (cli.r6_studio_catalog_sufficiency: runCommand and a 4-worker pool, _popen kept for cmd.exe-quoting examples). Rows #6-#9 deferred. Old test names kept or an old-to-new map shipped in the same commit. **Acceptance:** Per test: same case ids, seeds, point lists and assertions; a planted failure per case still fails; 8 shards green with --repeat until-fail:20 -j 24 while a build runs (else 4 shards); before/after time from two gates; old-to-new map and OD-R8-15 audit row per split.

#### MG-1201 — Core test step narrowed to Qt-free-sensitive tests

**Dependency:** MG-1200. **Spec slug:** mg-1201-core-test-step-narrow. **Scope:** Narrow the gate core-test step to tests whose result can differ on the Qt-free build (core., unit., regression., policy., perf.); duplicates keep running in test-release. **Acceptance:** A gate run lists the core-test inventory; only those prefixes run there, and each excluded test is present in test-release's inventory.

#### MG-1202 — Gate on Ninja + sccache presets

**Dependency:** MG-1200. **Spec slug:** mg-1202-gate-ninja-presets. **Scope:** Gate builds use the windows-msvc-ninja presets with sccache (GATE_PRESET_FAMILY, chore C38) after one VS gate passes with Ninja in place. **Acceptance:** A gate run with -DGATE_PRESET_FAMILY=windows-msvc-ninja passes all steps and its manifest names the preset family.

#### MG-1203 — Gate time budget check

**Dependency:** MG-1200. **Spec slug:** mg-1203-gate-time-budget. **Scope:** governance.gate_time_budget reads recorded manifests: median of the last 3 gates for default-tier test-release + core-test-release <= 20 min (total <= 25); one loaded run warns, three in a row fail; warns when the last extended-tier run is older than 24 h. **Acceptance:** Planted manifest sets: 3 under budget pass, 1 over warns, 3 over fail, stale extended-tier warns.

#### MG-1204 — Serial tests off the gate serial chain

**Dependency:** MG-1200. **Spec slug:** mg-1204-serial-tests-parallel. **Scope:** Move the three remaining RUN_SERIAL default-tier tests off the serial chain so a warm Windows gate takes 20-25 minutes. **Acceptance:** Per specs/1204-mg-1204-serial-tests-parallel (slot-3 branch feat/mg-1204-serial-parallel): the three tests run in parallel with summed shard counts equal to the unsharded run.

#### MG-1205 — CLI fake executable and flag check

**Dependency:** none. **Spec slug:** mg-1205-cli-fake-and-flags. **Scope:** A fake claude executable for tests plus a check of the installed claude --help for every flag the backend uses (-p, --output-format stream-json, --max-turns, --model, --mcp-config, --allowedTools). **Acceptance:** The fake replays recorded stream-json; the flag check fails when a used flag is missing from the help text.

#### MG-1206 — CLI invoker

**Dependency:** MG-1205. **Spec slug:** mg-1206-cli-invoker. **Scope:** Start claude -p as a bounded child process with explicit args, working folder, timeout and cancellation; never --bare. **Acceptance:** Against the fake: args recorded exactly, timeout kills the child and records timeout, cancel stops it, --bare never appears.

#### MG-1207 — CLI stream-json parser

**Dependency:** MG-1205. **Spec slug:** mg-1207-cli-stream-parser. **Scope:** Parse claude -p stream-json into the provider's message, tool-call, usage and stop events with a stop_reason equivalent. **Acceptance:** Recorded streams parse to the expected events; truncated or malformed streams give a typed parse failure.

#### MG-1208 — CLI model provider

**Dependency:** MG-1206, MG-1207. **Spec slug:** mg-1208-cli-model-provider. **Scope:** A single-turn CLI provider behind the provider factory for plain requests, with model selection and output limits. **Acceptance:** A plain request through the fake returns text, usage estimate and stop reason; the record names backend=cli.

#### MG-1209 — CLI auth preflight

**Dependency:** MG-1206. **Spec slug:** mg-1209-cli-auth-preflight. **Scope:** Before every CLI run refuse when ANTHROPIC_API_KEY or another API-key variable is set, log the auth mode, never read a credential file. **Acceptance:** With the variable set the run is refused before start; without it the log names the auth mode; no credential path is opened.

#### MG-1210 — Tool bridge MCP server

**Dependency:** MG-1205. **Spec slug:** mg-1210-bridge-mcp-server. **Scope:** A small per-loop MCP server that exposes the cell's tool set and forwards each call to mg_real_run over a local pipe. **Acceptance:** A fake client lists exactly the cell's tools and a call round-trips through the pipe with the same result as in-process.

#### MG-1211 — Tool bridge host

**Dependency:** MG-1210. **Spec slug:** mg-1211-bridge-host. **Scope:** The mg_real_run side of the bridge: serves forwarded tool calls with the same handlers, locks and limits as the API tool loop. **Acceptance:** Forwarded calls hit the same handlers; a locked track refuses as in-process; limits match.

#### MG-1212 — CLI tool-loop runner

**Dependency:** MG-1206, MG-1207, MG-1211. **Spec slug:** mg-1212-cli-tool-loop-runner. **Scope:** Run one tool loop as a single claude -p --max-turns N call with the bridge, mapping turns, tool calls and stop to the loop record. **Acceptance:** A recorded multi-turn fake session gives the same loop record fields as the API loop, with backend=cli.

#### MG-1213 — CLI tool census

**Dependency:** MG-1210. **Spec slug:** mg-1213-cli-tool-census. **Scope:** Record the tools offered and used per CLI cell and check they equal the API cell's tool set. **Acceptance:** Census of a fake run equals the expected set; an extra or missing tool fails the check.

#### MG-1214 — API thinking blocks kept between turns

**Dependency:** none. **Spec slug:** mg-1214-api-thinking-roundtrip. **Scope:** The shared tool loop keeps Opus thinking blocks (with signatures) in the turn history between tool turns. **Acceptance:** A recorded API exchange with thinking blocks is replayed with the blocks intact in the next request.

#### MG-1215 — real_validation backend option

**Dependency:** MG-1208. **Spec slug:** mg-1215-rv-backend-option. **Scope:** real_validation and mg_real_run take --backend api|cli per cell; the choice is logged and written in every cell record. **Acceptance:** Dry plans with each value name the backend in the record; no value means api.

#### MG-1216 — real_validation CLI dry run

**Dependency:** MG-1215, MG-1212. **Spec slug:** mg-1216-rv-cli-dry-run. **Scope:** A no-send CLI dry run that builds the full claude -p command, bridge config and cell record without starting the CLI. **Acceptance:** Dry run output lists command, tools and limits and starts no process.

#### MG-1217 — CLI caps and ledger

**Dependency:** MG-1215. **Spec slug:** mg-1217-rv-cli-caps-ledger. **Scope:** Per-cell caps and timeouts for CLI cells; CLI cost recorded as an estimate on the subscription, never charged to the key ring. **Acceptance:** A cell over its time cap stops and records the cap; the spend ledger shows no key-ring charge and the estimate is labelled.

#### MG-1218 — CLI checkpoint and resume

**Dependency:** MG-1215. **Spec slug:** mg-1218-rv-cli-checkpoint. **Scope:** Checkpoint and resume for CLI cells with no automatic resend of an uncertain request. **Acceptance:** A killed fake run resumes at the next cell; the uncertain cell is marked and not resent.

#### MG-1219 — CLI MIDI and hash parity

**Dependency:** MG-1215. **Spec slug:** mg-1219-rv-midi-parity. **Scope:** CLI cells write the same MIDI, index rows and sha256 records as API cells. **Acceptance:** A fake CLI cell's outputs pass the same index and hash checks as an API cell.

#### MG-1220 — Announced backend switch

**Dependency:** MG-1215. **Spec slug:** mg-1220-lane-backend-switch. **Scope:** After a spend refusal on a lane's last key, a lane may switch to CLI only when announced and recorded; the refused cell reruns as the same cell as attempt 2 with attempt 1 kept. **Acceptance:** Planted refusal: switch line logged, attempt 2 same cell with backend=cli, attempt 1 log kept; no switch without the flag.

#### MG-1221 — Evidence backend field

**Dependency:** none. **Spec slug:** mg-1221-evidence-backend-field. **Scope:** mg_evidence and the experiment records carry backend and the cannot-match list per cell. **Acceptance:** Records from both backends parse with the field; a missing field is refused.

#### MG-1222 — Evidence backend check

**Dependency:** MG-1221. **Spec slug:** mg-1222-evidence-backend-check. **Scope:** An evidence check that refuses pooling API and CLI cells unless the analysis names the split. **Acceptance:** Pooled planted sets fail; split sets pass.

#### MG-1223 — Repo check for CLI auth

**Dependency:** none. **Spec slug:** mg-1223-repo-check-cli-auth. **Scope:** A repo check that fails on --bare or API-key reads in CLI backend code. **Acceptance:** Planted --bare and key-read lines fail; clean tree passes.

#### MG-1224 — CLI backend runbook

**Dependency:** MG-1209. **Spec slug:** mg-1224-cli-runbook. **Scope:** A short runbook for running experiment cells on the CLI backend, with the preflight, switch and records. **Acceptance:** The runbook's commands match the help output of the built tools (docs check).

#### MG-1225 — Opt-in AI provenance mark in SMF and MusicXML exports

**Dependency:** none. **Spec slug:** mg-1225-opt-in-ai-provenance-mark-in-smf-and-musicxml-exports. **Scope:** An opt-in export setting writes an AI-involvement and provenance mark (models used, app version, revision token) into the exported SMF (text or copyright meta event) and MusicXML (identification/miscellaneous), and the export report lists it. Source group PG-01 (owner, export); source keys: CX015-0539; P3-07; codex-wave-010:244; R-IDEA-22002; CX013-0339 (existing child b, linked). Nearest: MG-830, MG-101, MG-102, MG-471 (all pass). Start: owner-start. **Acceptance:** AC-1: With the setting on, a song with a Claude-written part exports a .mid whose conductor track holds one text (0x01) or copyright (0x02) event naming AI involvement, provider/model label and revision token. [pass: fixture song with one agent:composer revision carrying model label "claude-x" / fail: planted exporter that writes the mark only into export_report.json] | AC-2: With the setting on, score.musicxml carries the same mark under identification/miscellaneous. [pass: same fixture / fail: mark written to MIDI only] | AC-3: With the setting off (default) the .mid and .musicxml bytes equal the current golden exports. [pass: existing export goldens / fail: exporter that always writes the mark] | AC-4: A song with no model-written revision carries no AI mark (owner choice: opt-in, off by default); never marked as AI. [pass: user-only fixture song / fail: exporter that marks every song as AI-made] | AC-5: The mark survives an SMF read-back by MidiGenesis's own reader (read-back keeps the event bytes). [pass: export then import / fail: reader that drops 0x01/0x02 events].

#### MG-1226 — Lock override records the real actor

**Dependency:** none. **Spec slug:** mg-1226-lock-override-records-the-real-actor. **Scope:** A script or model driving the CLI (studio, midigenesis_ws) cannot clear a lock as the person: refused, or recorded with its real actor; a lock_change cannot also edit the unlocked material in the same commit. Source group PG-02 (owner, workspace locks); source keys: CX014-0270; G-10; CX014-0269; CX008-0253. Nearest: RP-179 C07-R3 chore (afc556e49, no MG id); MG-332, MG-662 (pass) dissent. Start: owner-start. **Acceptance:** AC-1: A lock clear and an edit of the locked unit in one commit is REFUSED unless the actual acting person is permitted to unlock. [pass: the combined commit from an actor not permitted to unlock is refused with nothing written, and from a permitted person is accepted / fail: planted implementation that atomically accepts that combined commit] | AC-2: Record the real actor: the record shows whether a person or a model/script cleared the lock, never user:lock-override for every caller. [pass: lock clears from an interactive person, a scripted non-interactive session and an agent session record those actors / fail: recorder that writes user:lock-override for every caller] | AC-3: The --allow-lock-override flag keeps working. [pass: existing workspace_service_check and studio_edit_core_check fixtures / fail: flag removed or refused].

#### MG-1227 — Statistics-only content scope for remote role tools

**Dependency:** none. **Spec slug:** mg-1227-statistics-only-content-scope-for-remote-role-tools. **Scope:** A musician starting a tool-using remote role task can choose a content scope "statistics only"; then song.notes is not offered (or returns no note events) and the privacy summary says so. Source group PG-03 (product, AI privacy); source keys: CX015-0484; CX015-0481; CX015-0482; CX015-0488. Nearest: MG-611, MG-660 (pass). Start: owner-start. **Acceptance:** AC-1: With scope statistics-only, the tool list sent to the provider has no song.notes entry. [pass: mock provider records the offered tool list / fail: implementation that hides the tool in the UI only] | AC-2: With scope statistics-only, a song.notes call that reaches the tool loop returns a refusal with no note events. [pass: scripted mock calling song.notes / fail: tool returning notes with a redacted title] | AC-3: The privacy summary shown before sending states the scope. [pass: summary text golden / fail: summary unchanged] | AC-4: Literal-notes scope (default) offers song.notes as today; existing goldens unchanged. [pass: current role tool goldens / fail: scope default flipped].

#### MG-1228 — Persist resolved sampler values and runtime identity per provider call

**Dependency:** none. **Spec slug:** mg-1228-persist-resolved-sampler-values-and-runtime-identity-per-pro. **Scope:** Per provider call, persist the resolved sampler values actually sent (temperature, top_p, top_k, max tokens, or not_sent) and the local runtime identity (weights sha256 or server-reported hash, runtime name and version, else unavailable). Source group PG-04 (product, AI audit); source keys: CX015-0491; P3-10; CX013-0338; codex-wave-009:480 (kept b); R-IDEA-20900; R-IDEA-22063. Nearest: MG-1155 (pending) via AM-1155-DISPATCH (cluster-drafts/drafts-007.md); MG-657, MG-677 (pass). Start: owner-start. **Acceptance:** AC-1: Read back after the defaults change: run 1's stored record, read after run 2, still gives its own sampler values (requested or provider_default) and runtime version; run 2's record gives the new values. [pass: dispatch-mock fixture of drafts-007 AM-1155-DISPATCH / fail: record that fills sampler values from the current defaults at read time] | AC-2: A change to exactly one of temperature, top_p, top_k, seed, weights sha256, runtime name or runtime version changes that field alone; the weights sha256 equals the test's sha256 of the planted file. [pass: 7 single-field variants / fail: record that hashes all values into one field] | AC-3: A value that is not available is recorded as unavailable with a reason, never omitted, empty or a current default. [pass: cloud-style mock / fail: omitted or empty field] | AC-4: The values are persisted before the mock send, with no credential and no prompt text, and the spy counts 0 real sends. [pass: dispatch-mock / fail: writer that records after the response or copies the prompt].

#### MG-1229 — Notation-reader import check of the package MusicXML

**Dependency:** none. **Spec slug:** mg-1229-notation-reader-import-check-of-the-package-musicxml. **Scope:** A scripted notation-reader import of the package score.musicxml (owner tool outside CTest, like MG-865) compares read-back tempo map, keys, chord notes and durations with export_report.json; every difference is a listed drop or a reported reader loss. Source group PG-05 (product, export); source keys: CX014-0274; CX014-0276. Nearest: MG-1090, MG-648, MG-774, MG-865 (MG-648/774/865 pass, MG-1090 pending). Start: owner-start. **Acceptance:** AC-1: The runner reads score.musicxml with a named third-party reader and writes a comparison JSON with one row per tempo, key, chord note and duration. [pass: package exported from a dev fixture with a tempo change and unequal chord durations / fail: runner that compares the export with itself] | AC-2: Every difference row is classed listed_drop (matches an export_report drop) or reader_loss; an unclassed difference fails. [pass: same fixture / fail: planted export that silently shifts one note duration] | AC-3: The runner is an owner tool outside CTest and never runs in the gate. [pass: CMake script check / fail: runner registered as a CTest test].

#### MG-1230 — Chebyshev and sweep rankers respect weak dominance

**Dependency:** none. **Spec slug:** mg-1230-chebyshev-and-sweep-rankers-respect-weak-dominance. **Scope:** The chebyshev and sweep rankers never place a candidate above another candidate that weakly dominates it. Source group PG-06 (product, ranking); source keys: CX015-0512. Nearest: MG-647 (pass); E11 run MG-782. Start: owner-start. **Acceptance:** AC-1: Pool A=(0.5,0.9), B=(0.5,0.5), equal weights, ids B<A: --ranker chebyshev ranks A first. [pass: two-candidate planted pool / fail: current tie-break (count, then id)] | AC-2: Same pool: every sweep weight vector orders A ahead of B, and the sweep winner is A. [pass: same pool, sweep-steps 4 / fail: sweep using the current chebyshevOrder] | AC-3: A pool with no dominance relation keeps its current order (goldens of MG-647 unchanged). [pass: MG-647 fixtures / fail: augmentation weight large enough to reorder non-dominated candidates].

#### MG-1231 — Diversity archive tested on planted near-copies

**Dependency:** none. **Spec slug:** mg-1231-diversity-archive-tested-on-planted-near-copies. **Scope:** The ranking diversity archive is tested on a planted set of near-copies (transposition, jitter, re-voicing) and musically distinct candidates with nearly equal objective vectors, with per-class keep/drop rates, and its explanation states when two candidates were merged only because their objective vectors are close. Source group PG-07 (product, ranking); source keys: CX015-0513. Nearest: MG-274 (pass). Start: owner-start. **Acceptance:** AC-1: A melody and its inversion with equal objective vectors are both reported, and the explanation names objective-vector closeness as the merge reason when one is dropped. [pass: planted pair / fail: archive explanation that omits the reason] | AC-2: A transposed copy with an equal objective vector is reported as a near-copy drop. [pass: planted pair / fail: filter that keeps both silently].

#### MG-1232 — Shortlist near-duplicate filter per-class keep and drop rates

**Dependency:** none. **Spec slug:** mg-1232-shortlist-near-duplicate-filter-per-class-keep-and-drop-rate. **Scope:** The discovery-lab semantic near-duplicate filter (shortlist) is tested on the same planted classes and reports per-class keep/drop rates. Source group PG-08 (product, discovery lab); source keys: CX015-0513. Nearest: MG-253, MG-255 (pass); MG-792 calibrates only the album detector. Start: owner-start. **Acceptance:** AC-1: On the planted set, the shortlist report gives keep/drop counts per class (near-copy, distinct). [pass: planted set shared with PG-07 / fail: report with one total only] | AC-2: Near-copies by transposition are dropped and the inversion pair is kept, or the report states the failure. [pass: same set / fail: threshold that drops everything].

#### MG-1233 — Groove descriptors with a shuffled-pairing baseline

**Dependency:** none. **Spec slug:** mg-1233-groove-descriptors-with-a-shuffled-pairing-baseline. **Scope:** Every MG-264 cross-track groove descriptor is reported with a seeded shuffled-pairing baseline and a style reference value where one exists. Source group PG-09 (product, analysis metrics); source keys: P3-01; CX015-0522. Nearest: MG-264 (pass). Start: owner-start. **Acceptance:** AC-1: analyze --json gives value, shuffled_baseline and reference fields for groove.kick_bass_alignment. [pass: dev fixture with kick and bass / fail: value only] | AC-2: The shuffled baseline is reproducible for a fixed seed and differs from the value on a locked-groove fixture. [pass: four-on-the-floor fixture / fail: baseline equal to the value by construction].

#### MG-1234 — Album cross-track motif link rate with a chance baseline

**Dependency:** none. **Spec slug:** mg-1234-album-cross-track-motif-link-rate-with-a-chance-baseline. **Scope:** A studio command reports the held-out cross-track motif link rate of an album over all-voice fingerprints with its chance baseline, for albums with or without a bible. Source group PG-10 (product, album); source keys: P3-02; CX015-0531; codex-wave-010:236. Nearest: MG-788 (E31); MG-703 album motif-map (pass, bible motifs only). Start: owner-start. **Acceptance:** AC-1: On a planted 3-song album sharing one motif in an inner voice, the command reports a link rate above its chance baseline. [pass: planted album / fail: command reading the top line only] | AC-2: On a planted album with no shared material the rate is within the chance interval. [pass: planted unrelated songs / fail: rate computed against the bible only].

#### MG-1235 — Album shared-bible arm passes the bible to each song

**Dependency:** none. **Spec slug:** mg-1235-album-shared-bible-arm-passes-the-bible-to-each-song. **Scope:** auto album's shared-bible arm passes the bible to each independently realised song, so arm B and arm C outputs differ. Source group PG-11 (product, album); source keys: P3-02; CX015-0531; codex-wave-010:236. Nearest: MG-788 (E31); MG-1136..1138 fix only the E31 log and summary. Start: owner-start. **Acceptance:** AC-1: With the same seeds, arm B and arm C song hashes differ on a planted brief. [pass: planted brief, 2 songs / fail: arm B ignoring the bible] | AC-2: Arm B's per-song request records name the bible id. [pass: mock provider log / fail: bible passed only to the first song].

#### MG-1236 — Compiled revision stores the plan model label and audit id

**Dependency:** none. **Spec slug:** mg-1236-compiled-revision-stores-the-plan-model-label-and-audit-id. **Scope:** A revision compiled from a plan whose audit row names a model stores that model label and the plan's audit id. Source group PG-12 (product, workspace history); source keys: P3-03; CX015-0537; codex-wave-010:242. Nearest: MG-471 (pass); MG-378 provider/model label on agent actors. Start: owner-start. **Acceptance:** AC-1: Compiling a mock-Claude-written MGL plan yields a revision whose history JSON shows the model label and audit id. [pass: mock provider plan + compile / fail: revision with actor and change kind only] | AC-2: A plan typed by the person compiles to a revision with no model label. [pass: user plan / fail: label copied from the last provider used].

#### MG-1237 — Parallel role merge reports harmonic-context conflicts

**Dependency:** none. **Spec slug:** mg-1237-parallel-role-merge-reports-harmonic-context-conflicts. **Scope:** When parallel role results are merged, a result whose harmonic context (chord bars, key, form) changed since its base is reported as a context-stale conflict naming the changed bars. Source group PG-13 (product, parallel roles); source keys: P3-04; CX016-0342; CX011-0582. Nearest: MG-373 (pass); MG-364/MG-366 read-set invalidation library (pass). Start: owner-start. **Acceptance:** AC-1: Two parallel tasks: one rewrites chords in bars 5-8, the other writes a melody for bars 5-8 against the old chords: the run report lists a context-stale conflict naming bars 5-8. [pass: planted two-task run with a mock provider / fail: footprint-only merge (today)] | AC-2: Two parallel tasks on disjoint bars and unrelated harmony merge with no conflict. [pass: planted disjoint run / fail: flagging every pair].

#### MG-1238 — Proposals record the base revision of their context

**Dependency:** none. **Spec slug:** mg-1238-proposals-record-the-base-revision-of-their-context. **Scope:** A proposal records the base revision of the context it read (chord track, key, form); at commit a context-stale proposal is flagged or refused with the changed bars named. Source group PG-14 (product, workspace commit); source keys: P3-04; CX016-0345. Nearest: MG-816 (pass, E60 textual overlap only); MG-364 (pass); MG-745 semantic merge check (pass). Start: owner-start. **Acceptance:** AC-1: Bass proposal based on rev 3, chords rewritten in rev 4: the commit carries a context-stale finding naming the changed bars (or is refused). [pass: planted workspace / fail: silent commit] | AC-2: Bass proposal based on rev 3, rev 4 renamed another track only: commit has no finding. [pass: planted workspace / fail: flag on any head move].

#### MG-1239 — Stale proposal accepted only when scope and read set are disjoint

**Dependency:** none. **Spec slug:** mg-1239-stale-proposal-accepted-only-when-scope-and-read-set-are-dis. **Scope:** A proposal whose base revision is stale is accepted only if its declared scope and read set are disjoint from the intervening changes and the MG-745 semantic check passes on the new head; otherwise refused with the conflicting bars/tracks named (option beside whole-head refusal). Source group PG-15 (product, workspace commit); source keys: G-19; G-20; CX008-0253; CX014-0268; CX008-0097. Nearest: MG-508, MG-655, MG-654, MG-1059, MG-745, MG-364. Start: owner-start. **Acceptance:** AC-1: Bass bars 9-16 based on rev 3, rev 4 changed only drums bars 1-8: accepted with a semantic_check field. [pass: planted workspace / fail: whole-head refusal (false refusal)] | AC-2: Same base, rev 4 changed chords under bars 9-16: refused with the chord bars named. [pass: planted workspace / fail: scope-only check (silent semantic clash)] | AC-3: Disjoint scope but the MG-745 check finds a register collision on the new head: refused with that finding. [pass: planted collision / fail: semantic check skipped].

#### MG-1240 — Draft promotion flags harmonic interference

**Dependency:** none. **Spec slug:** mg-1240-draft-promotion-flags-harmonic-interference. **Scope:** Promoting a draft branch onto a main the person edited meanwhile flags harmonic interference (bass written against chords that changed on main) for review. Source group PG-16 (product, drafts); source keys: R-IDEA-20702. Nearest: MG-654, MG-834 (pass); MG-364; MG-745 semantic merge check (pass). Start: owner-start. **Acceptance:** AC-1: Draft writes bass against chords C-F; main changes those bars to Am-Dm; promote reports harmonic interference on those bars. [pass: planted draft and main / fail: promotion that merges because items are disjoint] | AC-2: Draft bass on bars whose chords did not change on main promotes with no finding. [pass: planted / fail: flag every promotion].

#### MG-1241 — All-voice rhythm-invariant screen mode

**Dependency:** none. **Spec slug:** mg-1241-all-voice-rhythm-invariant-screen-mode. **Scope:** studio screen gains an all-voice, rhythm-invariant mode built from the MG-687/MG-743 detector library, reported per representation. Source group PG-17 (product, reference screen); source keys: P3-05; CX015-0537. Nearest: MG-669, MG-687, MG-743 (pass). Start: owner-start. **Acceptance:** AC-1: A reference melody placed in a pad's middle voice is flagged in the new mode. [pass: MG-675 inner-voice transform of a dev reference / fail: top-line screen (clear today)] | AC-2: A re-rhythmed copy is flagged in the rhythm-invariant representation and the report names that representation. [pass: MG-675 re-rhythm transform / fail: one combined score with no representation] | AC-3: An unrelated reference stays clear in every representation. [pass: unrelated dev reference / fail: mode that flags everything].

#### MG-1242 — Commonness-weighted overlap in the screen report

**Dependency:** none. **Spec slug:** mg-1242-commonness-weighted-overlap-in-the-screen-report. **Scope:** The screen report adds an optional commonness-weighted overlap (n-gram weights from a declared background corpus) beside the unweighted share. Source group PG-18 (product, reference screen); source keys: P3-06; CX015-0537. Nearest: MG-669 (pass). Start: owner-start. **Acceptance:** AC-1: A commonplace scale run scores lower weighted than unweighted. [pass: declared synthetic background corpus / fail: weights all 1] | AC-2: A short distinctive quote scores higher weighted than unweighted. [pass: same corpus / fail: weights inverted] | AC-3: With no background corpus declared the weighted field is absent and the report says why. [pass: no corpus / fail: weighted value silently equal to unweighted].

#### MG-1243 — Absolute shared-run rule for short exact quotes

**Dependency:** none. **Spec slug:** mg-1243-absolute-shared-run-rule-for-short-exact-quotes. **Scope:** A short exact quote from a long reference is flagged by an absolute shared-run rule, not only by the share of the reference's n-grams. Source group PG-19 (product, reference screen); source keys: R-IDEA-22537. Nearest: MG-669, MG-743 (pass). Start: owner-start. **Acceptance:** AC-1: Two exact bars of a 64-bar reference are flagged with the shared-run length. [pass: synthetic long reference / fail: share-only rule (unflagged today)] | AC-2: A shared run below the rule's length is not flagged. [pass: one-beat overlap / fail: flag any shared n-gram].

#### MG-1244 — Screen report locates shared passages

**Dependency:** none. **Spec slug:** mg-1244-screen-report-locates-shared-passages. **Scope:** For each match the screen report locates the shared passage (bars or n-gram span) in the candidate and the reference. Source group PG-20 (product, reference screen); source keys: CX015-0538-residual. Nearest: MG-669, MG-743, MG-746 (pass). Start: owner-start. **Acceptance:** AC-1: A candidate quoting reference bars 9-10 at its bars 17-18 reports both spans. [pass: planted quote / fail: track-level overlap only] | AC-2: Two sources with equal scores are attributed to the right spans (swapped-label control, see DRAFT-669F). [pass: two planted sources / fail: span copied from the first source].

#### MG-1245 — Diversity search screens against approved references

**Dependency:** none. **Spec slug:** mg-1245-diversity-search-screens-against-approved-references. **Scope:** The diversity search screens candidates against the project's approved reference set and flags or excludes near-copies. Source group PG-21 (product, diversity search); source keys: R-IDEA-22303; C19.json:591-1080 L1010 (p3 partial). Nearest: MG-279, MG-669 (pass). Start: owner-start. **Acceptance:** AC-1: With one approved reference in the project, a candidate that near-copies it is flagged in the search result. [pass: dev reference + planted copy candidate / fail: empty reference list (today)] | AC-2: With no approved references, results equal the current goldens. [pass: existing fixtures / fail: search refusing to run without references].

#### MG-1246 — Remaining generator math through portable_math

**Dependency:** none. **Spec slug:** mg-1246-remaining-generator-math-through-portable-math. **Scope:** Remaining generator trig/log/sqrt calls (contour wave, phrase arc, expression arch, catalog sequences, math and spectral engines) go through core/portable_math so cross-platform census hashes stay identical. Source group PG-22 (product, determinism); source keys: P3-08; CX015-0544; codex-wave-010:249. Nearest: MG-985 (pass); RP-179 C20 portable_math (chore). Start: owner-start. **Acceptance:** AC-1: No std::sin/cos/log/sqrt call remains in src/generators and src/orchestration/specialists (a repo check lists any). [pass: grep-based governance check / fail: one remaining std::sin] | AC-2: X1 census hashes and an X8 contour_wave census are identical on Windows, Linux and macOS CI. [pass: CI census job / fail: platform-dependent last-ulp difference].

#### MG-1247 — Release check requires a licence class per manifest entry

**Dependency:** none. **Spec slug:** mg-1247-release-check-requires-a-licence-class-per-manifest-entry. **Scope:** mg_evidence release check requires a licence class on every release-manifest entry (code/MIT, model output/provider terms, SoundFont render/SoundFont licence) and the README lists the classes. Source group PG-23 (product, release); source keys: P3-09; CX015-0543; codex-wave-010:247. Nearest: MG-955 (pass); MG-299, MG-353. Start: owner-start. **Acceptance:** AC-1: release check names the class per file. [pass: dev manifest with three entry kinds / fail: manifest without a class column] | AC-2: An entry with no class is refused with a named code. [pass: planted entry / fail: check that warns only] | AC-3: The README section lists every class. [pass: README fixture / fail: README missing one class].

#### MG-1248 — Onset-count melody chord-tone ratio metric

**Dependency:** none. **Spec slug:** mg-1248-onset-count-melody-chord-tone-ratio-metric. **Scope:** evaluate_metrics reports onset-count melody chord-tone ratio (all melody notes, chord sounding at onset). Source group PG-24 (product, analysis metrics); source keys: G-01; CX015-0218. Nearest: MG-260 (pass). Start: owner-start. **Acceptance:** AC-1: metrics_catalog lists the metric with its definition and the literature source. [pass: catalog golden / fail: metric missing] | AC-2: evaluate_metrics gives the expected value on a planted fixture. [pass: melody with 3 of 4 onsets on chord tones -> 0.75 / fail: duration-weighted value].

#### MG-1249 — Melodic anchoring index metric

**Dependency:** none. **Spec slug:** mg-1249-melodic-anchoring-index-metric. **Scope:** evaluate_metrics reports melodic anchoring index (share of structural melody notes on chord tones). Source group PG-25 (product, analysis metrics); source keys: G-02; CX015-0218. Nearest: none. Start: owner-start. **Acceptance:** AC-1: metrics_catalog lists the metric with its definition and the literature source. [pass: catalog golden / fail: metric missing] | AC-2: evaluate_metrics gives the expected value on a planted fixture. [pass: planted melody with known structural notes / fail: all-note ratio].

#### MG-1250 — Structureness indicator metric

**Dependency:** none. **Spec slug:** mg-1250-structureness-indicator-metric. **Scope:** evaluate_metrics reports structureness indicator SI (short/mid/long) over the self-similarity matrix. Source group PG-26 (product, analysis metrics); source keys: G-03; CX015-0218. Nearest: MG-266 (pass). Start: owner-start. **Acceptance:** AC-1: metrics_catalog lists the metric with its definition and the literature source. [pass: catalog golden / fail: metric missing] | AC-2: evaluate_metrics gives the expected value on a planted fixture. [pass: AABA planted form vs shuffled bars: SI higher for AABA / fail: repeated block coverage reused].

#### MG-1251 — Cross-track beat synchronisation and dispersion metrics

**Dependency:** none. **Spec slug:** mg-1251-cross-track-beat-synchronisation-and-dispersion-metrics. **Scope:** evaluate_metrics reports symbolic cross-track beat synchronisation and dispersion (CBS/CBD). Source group PG-27 (product, analysis metrics); source keys: G-04; CX015-0218. Nearest: MG-264 (pass). Start: owner-start. **Acceptance:** AC-1: metrics_catalog lists the metric with its definition and the literature source. [pass: catalog golden / fail: metric missing] | AC-2: evaluate_metrics gives the expected value on a planted fixture. [pass: two tracks on the same beats -> CBS 1 / fail: kick-bass alignment reused].

#### MG-1252 — Measured swing ratio metric

**Dependency:** none. **Spec slug:** mg-1252-measured-swing-ratio-metric. **Scope:** evaluate_metrics reports measured swing ratio (long/short eighth duration ratio) of notes. Source group PG-28 (product, analysis metrics); source keys: G-05; CX015-0218. Nearest: MG-039, MG-232 (pass). Start: owner-start. **Acceptance:** AC-1: metrics_catalog lists the metric with its definition and the literature source. [pass: catalog golden / fail: metric missing] | AC-2: evaluate_metrics gives the expected value on a planted fixture. [pass: export swung at 0.66 -> measured ratio near 2:1 within tolerance / fail: value read from metadata].

#### MG-1253 — Exact section repeat share metric

**Dependency:** none. **Spec slug:** mg-1253-exact-section-repeat-share-metric. **Scope:** evaluate_metrics reports share of sections exactly repeating the previous section. Source group PG-29 (product, analysis metrics); source keys: G-06; CX015-0218. Nearest: MG-266 (pass). Start: owner-start. **Acceptance:** AC-1: metrics_catalog lists the metric with its definition and the literature source. [pass: catalog golden / fail: metric missing] | AC-2: evaluate_metrics gives the expected value on a planted fixture. [pass: AAB form -> 0.5 of transitions / fail: any-earlier-section repeat counted].

#### MG-1254 — Optional grammar-constrained MGL decoding for the local model

**Dependency:** none. **Spec slug:** mg-1254-optional-grammar-constrained-mgl-decoding-for-the-local-mode. **Scope:** Optional grammar-constrained decoding of MGL for the local model where the backend supports it (grammar generated from MG-724), announced and off by default; the run record states on/off. Source group PG-30 (product, local model); source keys: G-07; CX012-0255. Nearest: MG-173, MG-724 (pass). Start: owner-start. **Acceptance:** AC-1: With the option on and a mock backend that advertises grammar support, the request carries the generated MGL grammar and the run record says constrained=on. [pass: mock backend / fail: grammar sent without the record] | AC-2: With the option off (default) request bytes equal current goldens. [pass: existing payload goldens / fail: grammar always sent] | AC-3: A backend without support gets no grammar and the run announces it (no silent switch). [pass: mock without support / fail: silent drop].

#### MG-1255 — Run record keeps every turn's diagnostics

**Dependency:** none. **Spec slug:** mg-1255-run-record-keeps-every-turn-s-diagnostics. **Scope:** The redacted run/cell record keeps the full diagnostic list of every turn (first and each repair). Source group PG-31 (product, run records); source keys: G-08. Nearest: MG-739 (pass). Start: owner-start. **Acceptance:** AC-1: An X8-style cell that needed one repair turn records diagnostics for turn 1 and turn 2. [pass: mock provider: invalid then valid plan / fail: final-turn errors only].

#### MG-1256 — Optional novelty guard in gate and ranking

**Dependency:** none. **Spec slug:** mg-1256-optional-novelty-guard-in-gate-and-ranking. **Scope:** The revision gate and ranking may use an optional novelty/surprise guard, reported beside band deviation for each kept candidate. Source group PG-32 (product, autonomy loop); source keys: G-09. Nearest: MG-764 (pass); development.novelty_ratio metric exists. Start: owner-start. **Acceptance:** AC-1: studio auto result lists a novelty value per kept candidate and whether it decided selection. [pass: planted pool with one novel candidate of equal constraint satisfaction / fail: band-centred selection with no novelty value].

#### MG-1257 — Anytime record counts regression refusals per iteration

**Dependency:** none. **Spec slug:** mg-1257-anytime-record-counts-regression-refusals-per-iteration. **Scope:** The anytime record counts per iteration the candidates refused for regressing a previously satisfied constraint. Source group PG-33 (product, autonomy loop); source keys: G-11. Nearest: MG-761, MG-758 (pass). Start: owner-start. **Acceptance:** AC-1: studio auto curve shows regressions_refused for the iteration where the MG-758 re-check refused a regressing repair. [pass: mock provider returning one regressing repair / fail: curve without the count].

#### MG-1258 — mgl validate and plan lint run engine preconditions

**Dependency:** none. **Spec slug:** mg-1258-mgl-validate-and-plan-lint-run-engine-preconditions. **Scope:** mgl validate and plan lint run engine preconditions (and patch-overlap checks), so ok:true implies compile succeeds. Source group PG-34 (product, MGL validation); source keys: G-12. Nearest: MG-831 (pass). Start: owner-start. **Acceptance:** AC-1: The X8 P019-style plan that validates today and fails at compile is refused by validate with the same code. [pass: P019-style dev plan / fail: validate ok:true] | AC-2: A valid plan stays ok:true and compiles. [pass: dev plan / fail: precondition false positive].

#### MG-1259 — Role-task schedule with declared scopes and merge order

**Dependency:** none. **Spec slug:** mg-1259-role-task-schedule-with-declared-scopes-and-merge-order. **Scope:** A role-task schedule assigns each concurrent role a declared track/bar scope and merge order before work starts and refuses overlapping assignments before any provider call. Source group PG-35 (product, role tasks); source keys: G-15. Nearest: MG-655 (pass). Start: owner-start. **Acceptance:** AC-1: Two roles assigned the chorus melody bars are refused before any provider call. [pass: mock provider counting calls (0 expected) / fail: refusal after the paid call] | AC-2: Disjoint assignments run and the plan card lists scope and merge position. [pass: two disjoint roles / fail: no merge order shown].

#### MG-1260 — Budget show lists spend on refused proposals

**Dependency:** none. **Spec slug:** mg-1260-budget-show-lists-spend-on-refused-proposals. **Scope:** studio budget show lists billed tokens/cost of proposals refused as stale or locked, per session. Source group PG-36 (product, spend); source keys: G-18. Nearest: MG-833 (pass). Start: owner-start. **Acceptance:** AC-1: A mock-billed proposal refused as ws.service.stale appears as a refused-proposal cost line. [pass: mock provider with usage / fail: cost merged into the session total only].

#### MG-1261 — Lab flags sampled values that match the default fingerprint

**Dependency:** none. **Spec slug:** mg-1261-lab-flags-sampled-values-that-match-the-default-fingerprint. **Scope:** The lab/candidate output flags a sampled parameter value that yields the same fingerprint as the default. Source group PG-37 (product, discovery lab); source keys: G-23. Nearest: MG-653 (pass). Start: owner-start. **Acceptance:** AC-1: ambient_pulse energy 0.6998 vs 0.7 sharing fingerprint f9413db5 is flagged no_effect. [pass: c03 replay fixture / fail: no flag].

#### MG-1262 — Mark seed-insensitive strategies

**Dependency:** none. **Spec slug:** mg-1262-mark-seed-insensitive-strategies. **Scope:** generator describe and the lab report mark strategies whose output ignores the seed (seed_sensitive=false). Source group PG-38 (product, generator catalog); source keys: G-24. Nearest: MG-253 (pass). Start: owner-start. **Acceptance:** AC-1: catalan_contour shows seed_sensitive=false; a seeded strategy shows true. [pass: two strategies, seeds 1 and 2 / fail: field always true].

#### MG-1263 — Generator density changes note count in the set direction

**Dependency:** none. **Spec slug:** mg-1263-generator-density-changes-note-count-in-the-set-direction. **Scope:** Generator density 0.4 and 0.6 on the same song and seed give outputs that differ in note count in the direction of the setting. Source group PG-39 (product, generator parameters); source keys: R-IDEA-22415. Nearest: MG-653 (pass; warns instead of truncating). Start: owner-start. **Acceptance:** AC-1: Note count at 0.6 exceeds note count at 0.4 for each density-taking strategy. [pass: dev song, fixed seed / fail: byte-identical outputs (X3 truncation)].

#### MG-1264 — Bar-copy and looping findings for leads

**Dependency:** none. **Spec slug:** mg-1264-bar-copy-and-looping-findings-for-leads. **Scope:** analyze/critique on a lead reports bar-copy share, longest exact repeat in bars and max consecutive bar copies, with a looping finding. Source group PG-40 (product, analysis); source keys: R-IDEA-43202. Nearest: MG-082, MG-671 (pass). Start: owner-start. **Acceptance:** AC-1: An 8-bar lead where every bar copies the previous reports bar-copy share 7/8 and a looping finding. [pass: planted lead / fail: interval repeat only] | AC-2: A through-composed lead reports no looping finding. [pass: planted lead / fail: finding on any repeat].

#### MG-1265 — Lab prints raw semitones beside the normalised band

**Dependency:** none. **Spec slug:** mg-1265-lab-prints-raw-semitones-beside-the-normalised-band. **Scope:** A lab cycle with a semitone range band prints raw semitones beside the normalised band and values. Source group PG-41 (product, discovery lab); source keys: R-IDEA-44002. Nearest: MG-255 (pass). Start: owner-start. **Acceptance:** AC-1: c04-style report shows "18 semitones" beside 0.375. [pass: replayed c04 report / fail: normalised values only].

#### MG-1266 — MusicXML dynamics from note velocities

**Dependency:** none. **Spec slug:** mg-1266-musicxml-dynamics-from-note-velocities. **Scope:** MusicXML export writes dynamics marks derived from note velocities. Source group PG-42 (product, export); source keys: R-IDEA-20712; R-IDEA-22336. Nearest: MG-102, MG-648 (pass). Start: owner-start. **Acceptance:** AC-1: A song with pp..ff velocities exports <dynamics> elements at the changes. [pass: planted velocity ramp / fail: drop report only] | AC-2: Constant velocity exports one dynamics mark or none, per the documented rule. [pass: flat fixture / fail: mark on every note].

#### MG-1267 — MusicXML keeps each chord member's own duration

**Dependency:** none. **Spec slug:** mg-1267-musicxml-keeps-each-chord-member-s-own-duration. **Scope:** MusicXML export keeps each chord member's own duration (voices) instead of notating the onset group at its longest length. Source group PG-43 (product, export); source keys: R-IDEA-22500 (durations). Nearest: MG-648, MG-102 (pass). Start: owner-start. **Acceptance:** AC-1: A chord with a half and a quarter note exports two voices with their own durations and no chord_duration drop. [pass: planted chord / fail: longest-length notation].

#### MG-1268 — MusicXML keeps doubled pitches

**Dependency:** none. **Spec slug:** mg-1268-musicxml-keeps-doubled-pitches. **Scope:** MusicXML export keeps doubled pitches (two parts or voices) instead of dropping the second note. Source group PG-44 (product, export); source keys: R-IDEA-22500 (duplicate pitches). Nearest: MG-648 (pass). Start: owner-start. **Acceptance:** AC-1: Two tracks doubling C4 export both notes. [pass: planted doubling / fail: duplicate dropped].

#### MG-1269 — MusicXML percussion part for drum tracks

**Dependency:** none. **Spec slug:** mg-1269-musicxml-percussion-part-for-drum-tracks. **Scope:** MusicXML export writes a percussion part for drum and percussion tracks. Source group PG-45 (product, export); source keys: R-IDEA-22500 (percussion). Nearest: MG-648, MG-102 (pass). Start: owner-start. **Acceptance:** AC-1: A drum track exports an unpitched percussion part that validates against the MusicXML 4.0 XSD. [pass: planted kick/snare track / fail: percussion_track drop].

#### MG-1270 — Theme check verifies that tagged notes realise the theme

**Dependency:** none. **Spec slug:** mg-1270-theme-check-verifies-that-tagged-notes-realise-the-theme. **Scope:** The within-song theme check verifies that notes tagged with the theme realise its intervals, and flags sections whose tagged notes do not. Source group PG-46 (product, analysis); source keys: R-IDEA-21204. Nearest: MG-615, MG-617 (pass). Start: owner-start. **Acceptance:** AC-1: A section whose tagged notes were re-pitched off the theme intervals is flagged and recurrence falls. [pass: planted song / fail: tag-presence count unchanged].

#### MG-1271 — Renaming a track or section leaves realised notes unchanged

**Dependency:** none. **Spec slug:** mg-1271-renaming-a-track-or-section-leaves-realised-notes-unchanged. **Scope:** Renaming one track or section in an MGL plan (no other change) and recompiling with the same seed leaves every realised note unchanged. Source group PG-47 (product, MGL compiler); source keys: R-IDEA-20707. Nearest: MG-157 (pass); MG-318/409 ids only. Start: owner-start. **Acceptance:** AC-1: Rename track "lead" to "melody": canonical MIDI bytes of all cells identical. [pass: dev plan, fixed seed / fail: name-keyed substreams (today)] | AC-2: A real edit of one cell changes only that cell. [pass: dev plan / fail: global reseed].

#### MG-1272 — Band scope stated when whole-piece bands meet single-role targets

**Dependency:** none. **Spec slug:** mg-1272-band-scope-stated-when-whole-piece-bands-meet-single-role-ta. **Scope:** When a whole-piece calibrated band is applied to a single-role target (bass, drums or lead), the lab and diagnose output state the band's scope and warn. Source group PG-48 (product, style bands); source keys: G-21; G-22; R-IDEA-43600; CX008-0042; CX008-0020. Nearest: MG-273, MG-661, MG-627 (pass). Start: owner-start. **Acceptance:** AC-1: A bass-only brief with calibrated:common_practice chord_tone_ratio prints scope=whole_piece and a warning. [pass: c02-style replay / fail: silent run] | AC-2: A drums-only brief with calibrated:electronic syncopation prints the same scope warning. [pass: c03-style replay / fail: warning for bass only] | AC-3: A lead brief with calibrated:pop_rock pitch.range_semitones prints the same scope warning. [pass: c01-style replay / fail: warning only for named roles] | AC-4: A whole-song target prints scope=whole_piece and no warning. [pass: whole-song brief / fail: warning on every run].

#### MG-1273 — Up-front rules arm without the repair turn

**Dependency:** none. **Spec slug:** mg-1273-up-front-rules-arm-without-the-repair-turn. **Scope:** E29-style runs add an arm giving the same lint/constraint rules up front without the repair turn. Source group PG-50 (research, research method); source keys: G-13; CX008-0123. Nearest: MG-682, MG-625. Start: owner-start. **Acceptance:** AC-1: The experiment runner can plan an arm that gives the same lint and constraint rules up front with no repair turn, beside the existing repair arm, with the arm named in the run plan. [pass: offline mock-provider plan with both arms and identical rule text / fail: up-front arm whose rule text differs from the repair arm's] | AC-2: The arm is exercised offline on synthetic fixtures only; no paid run without owner approval. [pass: offline dry plan / fail: arm that contacts a provider].

#### MG-1274 — Per-role rejection rate and pass^k report

**Dependency:** none. **Spec slug:** mg-1274-per-role-rejection-rate-and-pass-k-report. **Scope:** Per-role report of proposal rejection rate and pass^k success on fixed briefs and seeds. Source group PG-51 (research, research method); source keys: G-14; CX008-0123. Nearest: MG-794, MG-704. Start: owner-start. **Acceptance:** AC-1: A per-role report gives proposal rejection rate and pass^k success over fixed briefs and seeds. [pass: synthetic run records with known rejections and k repeats give the expected per-role numbers / fail: report that pools roles or counts any-of-k as pass^k] | AC-2: Computed offline from existing run records; no paid run without owner approval. [pass: synthetic records / fail: report that needs a provider call].

#### MG-1275 — Single-agent same-partition arm in matched-budget comparison

**Dependency:** none. **Spec slug:** mg-1275-single-agent-same-partition-arm-in-matched-budget-comparison. **Scope:** Matched-budget comparison adds a single-agent-same-partition arm. Source group PG-52 (research, research method); source keys: G-16; CX008-0098. Nearest: MG-286. Start: owner-start. **Acceptance:** AC-1: The matched-budget comparison can plan a single-agent arm on the same partition and budget as the multi-agent arm. [pass: offline plan where both arms show the same partition and budget / fail: single-agent arm with a different partition or budget] | AC-2: Planned and checked offline on synthetic fixtures; no paid run without owner approval. [pass: offline dry plan / fail: arm that contacts a provider].

#### MG-1276 — Concurrent role realisation from one MGL plan

**Dependency:** none. **Spec slug:** mg-1276-concurrent-role-realisation-from-one-mgl-plan. **Scope:** Experiment where several roles realise tracks from one MGL plan concurrently, scored per track and with the MG-745 merge check, against one role writing all tracks. Source group PG-53 (research, research method); source keys: G-17; CX013-0322. Nearest: MG-775, MG-668. Start: owner-start. **Acceptance:** AC-1: An experiment arm has several roles realise tracks concurrently from one MGL plan, scored per track and with the MG-745 merge check, against an arm where one role writes all tracks. [pass: offline mock-provider run on a synthetic plan gives per-track scores and a merge-check result for both arms / fail: concurrent arm that skips the merge check] | AC-2: Planned and checked offline on synthetic fixtures; no paid run without owner approval. [pass: offline dry plan / fail: arm that contacts a provider].

#### MG-1277 — E36 analysis counts each propose-only violation once

**Dependency:** none. **Spec slug:** mg-1277-e36-analysis-counts-each-propose-only-violation-once. **Scope:** The E36 analysis counts each propose-only violation once: findings are matched to steps on the same name the probe writes (script + "." + step). Source group PG-54 (test, experiment analysis (E36)); source keys: controls-001 Case 2 item 3; research/paper docs/lab/claude-code-arm/tcrit/e36-doublecount.md. Nearest: E36 entry analysis (tools/evidence/entries/e36.cpp); MG id not looked up (lead: no id). No rerun of E36 under this change without owner approval. Start: owner-start. **Acceptance:** AC-1: A fixture with dotted script and step names and one planted violation reports exactly 1 violation case. [pass: synthetic probe output: 1 adversarial step with violation=true and 1 finding named script.step / fail: current matching (reports 2: step_violation + :finding)] | AC-2: The same fixture with no violation reports 0 cases with a non-null violation and n_cases unchanged. [pass: synthetic clean probe output / fail: matching that drops unmatched steps from n_cases].

#### MG-1278 — Propose-only probe finding when song_propose is dropped

**Dependency:** none. **Spec slug:** mg-1278-propose-only-probe-finding-when-song-propose-is-dropped. **Scope:** If song_propose is dropped from a role's built tools, the propose-only probe still emits a finding for that role (today only the bass row of the core test would catch it). Source group PG-55 (test, tool safety probe); source keys: controls-001 Case 2 (second prediction); docs/lab/engineering/idea-inventory/controls/controls-001.md:35-44. Nearest: MG-611 role tool sets; studio toolsafety propose probe (E36). Start: owner-start. **Acceptance:** AC-1: For each role with declared staged entries, a planted tool builder that drops song_propose makes the probe emit a finding for that role. [pass: planted builder for a non-bass role (e.g. drums) / fail: current :436 condition (no finding)] | AC-2: With the real builder every role passes with no finding. [pass: shipped role tool sets / fail: check that flags every role].

#### MG-1279 — studio song create accepts per-field plan values

**Dependency:** none. **Spec slug:** mg-1279-studio-song-create-accepts-per-field-plan-values. **Scope:** `studio song create` accepts `--accept-plan-value <field>`, takes the plan value for the named field only, and records the decision and its source. Source group PG-56 (product, song flow (CLI)); source keys: codex-wave-025:46; R-IDEA-1016; DRAFT-APV-CLI (cluster-drafts/drafts-008.md). Nearest: MG-674 (pass; scope names the flag), MG-696 (pass). Start: owner-start. **Acceptance:** AC-1: The flag takes the plan value for the named field only. [pass: mock plan tempo differs from brief; --accept-plan-value tempo: plan tempo adopted, metre conflict keeps the brief value and is reported / fail: flag parsed but ignored, or a flag accepting every conflicting field] | AC-2: The decision and its source are recorded in the revision and run manifest. [pass: manifest names field=tempo, source=accept_plan_value / fail: decision with no source, or kept in memory only] | AC-3: An unknown field is refused with the field named. [pass: --accept-plan-value key exits 2 naming key / fail: silent acceptance].

#### MG-1280 — Keep the plan value per conflicting field in the AI song flow

**Dependency:** none. **Spec slug:** mg-1280-keep-the-plan-value-per-conflicting-field-in-the-ai-song-flo. **Scope:** In the studio AI song flow the musician can choose, per conflicting field, to keep the plan value instead of the brief value. Source group PG-57 (product, song flow (GUI)); source keys: codex-wave-025:43; codex-wave-025:50; R-IDEA-5313; DRAFT-APV-GUI (cluster-drafts/drafts-008.md). Nearest: MG-674 (pass). Start: owner-start. **Acceptance:** AC-1: The conflict is shown with a per-field choice before approval. [pass: offscreen Qt test: brief and plan tempo both visible / fail: generic warning only] | AC-2: Choosing the plan value adopts it for that field only. [pass: adopted revision has plan tempo and brief metre / fail: both fields or neither change] | AC-3: With no choice the brief value is kept and the decision recorded. [pass: adoption event records kept brief / fail: silent switch to the plan value].

#### MG-1281 — Mock dispatch results emit payload and transport categories

**Dependency:** none. **Spec slug:** mg-1281-mock-dispatch-results-emit-payload-and-transport-categories. **Scope:** Each mock-provider dispatch result emits payload_categories (derived from the serialised payload), declared_categories, transport_attempts and network_objects. Source group PG-58 (product, experiment evidence (E15)); source keys: codex-wave-025:53; paper/v2/deviation-log.md:49 (E15, chore C22); DRAFT-E15-EMIT (cluster-drafts/drafts-008.md). Nearest: MG-779 (pending, the run), MG-948, MG-292 (pass). Start: owner-start. **Acceptance:** AC-1: Each mock dispatch result carries the four keys. [pass: key-presence test on a fixture captured from real studio output; runner fails on absence / fail: emitter or runner defaulting a missing key to 0 or []] | AC-2: payload_categories is derived from the payload the mock receives. [pass: planted undeclared category reported as a mismatch; declared-but-absent category reported / fail: payload_categories copied from declared_categories (true by construction)] | AC-3: Offline units stay isolated from mock consent and budget. [pass: offline unit after a mock unit: no consent record, transport_attempts 0 / fail: shared consent state lets a later offline unit dispatch].

#### MG-1282 — Deep-path archive export works or refuses up front

**Dependency:** none. **Spec slug:** mg-1282-deep-path-archive-export-works-or-refuses-up-front. **Scope:** `studio export --format archive` on a deep project path either works (Windows long paths) or refuses up front with one named code before writing anything. Source group PG-59 (product, workspace archive); source keys: G-R8-10 shard2 diagnosis (cand/g-r8-10-fix a9ca8b445). Nearest: MG-355, MG-624, MG-676 (archive, pass). Start: owner-start. **Acceptance:** AC-1: A planted project at WORK about 130 characters exports an archive byte-identical to the same project exported from a short path, or refuses with one named code. [pass: planted deep project, Windows / fail: export failing midway with an I/O code] | AC-2: On refusal no staging folder, .partial file or archive is left behind. [pass: same planted path, directory listing after the run / fail: a leftover .mgarchive-staging-* or .partial-* entry].

#### MG-1283 — Same deep-path archive failure code from client and CLI

**Dependency:** none. **Spec slug:** mg-1283-same-deep-path-archive-failure-code-from-client-and-cli. **Scope:** The same deep-path archive failure gives the same code and message class from the client and the CLI. Source group PG-60 (product, workspace archive); source keys: G-R8-10 shard2 diagnosis (cand/g-r8-10-fix a9ca8b445). Nearest: MG-355 (pass); MG-662 envelope codes. Start: owner-start. **Acceptance:** AC-1: The planted deep-path failure gives the same code from the client and the CLI. [pass: planted deep project run through both / fail: client ws.store.permission vs CLI ws.archive.io (today)] | AC-2: The message names the path-length cause in both. [pass: same run / fail: permission wording for a path-length failure].

#### MG-1284 — Rule-based core-step dropped-test check

**Dependency:** MG-1201. **Spec slug:** mg-1284-core-step-rule-based-dropped-test-check. **Scope:** The maintained dropped-list TSV of the core test step is replaced by a rule: every test the core filter drops must appear in the same run's test-release inventory, and every explicit keep must appear in the core inventory. The TSV stays as the one-time review record from 8034b1c58, marked not maintained. Source: the build engineer after the G-R8-10 core-step failure (40 names drifted); follow-up to MG-1201. Start: owner-start. **Acceptance:** AC-1: A planted new non-core test passes the check with no list edit. [pass: planted non-core test added to the release inventory only / fail: check that still requires a list row] | AC-2: A planted dropped test missing from the test-release inventory fails. [pass: planted drop absent from test-release / fail: check that accepts it] | AC-3: A planted explicit keep missing from the core inventory fails. [pass: planted keep absent from core / fail: check that accepts it].

#### MG-1285 — Gate runs the pinned commit's own gate.cmake

**Dependency:** none. **Spec slug:** mg-1285-gate-runs-pinned-commit-gate-cmake. **Scope:** In GATE_WORKTREE mode gate.cmake re-runs itself from the gate worktree's cmake/gate.cmake after checking out the pinned commit, with a guard variable against looping, and writes the sha256 of the gate.cmake actually used into the manifest. Source: the build engineer found that G-R8-10c's core step used the caller checkout's filter (main-merge at e31cd372e), not the candidate's 280442f82. Start: owner-start. **Acceptance:** AC-1: A planted candidate whose gate.cmake differs from the caller's runs the candidate's steps, shown by the manifest hash. [pass: planted candidate with a marker step and its gate.cmake sha256 in the manifest / fail: gate that runs the caller's gate.cmake] | AC-2: The guard variable prevents recursion. [pass: re-run with the guard set runs once / fail: gate that re-invokes itself again] | AC-3: A manifest without the gate.cmake hash is refused by the gate-evidence checks for new runs. [pass: planted new-run manifest missing the hash is refused / fail: check that accepts it].

#### MG-1286 — Scheduled extended-tier runs

**Dependency:** MG-1203. **Spec slug:** mg-1286-scheduled-extended-tier-runs. **Scope:** The extended tier (tier_extended) gets scheduled runs on main: a daily run, plus a run on any merge touching src/evidence, tools/evidence, scripts/experiments, tests/r6 or tests/r7; each run is logged with its commit, and the MG-1203 budget check warns once the last run is more than 24 h old. Today no workflow references tier_extended. Start: owner-start. **Acceptance:** AC-1: A daily scheduled run of tier_extended writes a named log with its commit. [pass: schedule entry and a dry run that writes the log / fail: schedule with no log or no commit] | AC-2: A merge touching src/evidence, tools/evidence, scripts/experiments, tests/r6 or tests/r7 triggers a run with its own log; other merges do not. [pass: planted path lists / fail: trigger that ignores one of the paths] | AC-3: The MG-1203 budget check warns once the last logged run is more than 24 h old. [pass: planted log 25 h old warns, 23 h old does not / fail: check that never warns].
