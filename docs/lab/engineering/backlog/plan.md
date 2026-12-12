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
