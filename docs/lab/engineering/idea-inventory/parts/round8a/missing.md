# Round 8 part A: missing and partly done ideas

Scope: files 1-25 of docs/lab/engineering/rounds/round8/ (sorted), read at 58868b246. Full rows are in ideas.tsv.
"Partly done" for an MG id means its spec folder has some tasks still open at 58868b246; the gap is the open tasks.
Ids with a spec but no ticked task, or no spec yet, are "ledgered" and are not listed here.

## 1. Ledger, authority and process records

- IDEA-0202 (partly done): constitution 2.4.0 for Round 8 wording, spec paths and four-digit ids is not written; still 2.3.0 and needs owner words.
- IDEA-0203 (partly done): the "rebuild context from Git, not chat memory" runbook rule is not in CLAUDE.md.
- IDEA-0204 (missing): the ledger validator checks ancestry against HEAD, so a branch can pass against itself.
- IDEA-0205 (missing): no plan_record yet, so the ledger still needs the archived plan files on disk.
- IDEA-0206 (missing): no per-feature "final-gated-unavailable" note for the 131 Round 1 features.
- IDEA-0209 (missing): no decision yet on the 37 process-tooling tests at X06.
- IDEA-0144 MG-1143 (partly done): mg_order start labels, one task open.
- IDEA-0164 MG-1163 (partly done): every-test audit record, two tasks open.

## 2. Gate, evidence records and test tiers

- IDEA-0242 (missing): EBR-007, a fresh evidence build record for the post-experiment build, still blocks a clean gate.
- IDEA-0245 (partly done): the extended tier exists, but the required runs (X06 candidate, 400 study hash, RP-222, rc.2) are still to come.
- IDEA-0246 (partly done): the plan says finish partly built features before Wave 5; 26 Round 8 ids still have open tasks.
- IDEA-0244 (missing): 54 default "keep" disposition rows from integration have not been reviewed by their owners.
- IDEA-0199 MG-1198, IDEA-0200 MG-1199 (partly done): RUN_SERIAL part b and the temp-leak check have open tasks.
- IDEA-0211, IDEA-0212, IDEA-0213 (missing / partly done): census inputs (core show-only json, Linux and macOS artifacts, exact gate test times) are not exported.

## 3. Test naming and test-side simplification

- IDEA-0208 (partly done): the 89 evidence-tool tests still carry governance.* names (MG-1087 ticked, MG-1165 to do the renames).
- IDEA-0220 (missing): about 159 local test file I/O copies and 16 ad-hoc _popen calls have no Round 8 id.
- IDEA-0084 MG-1083 (partly done): Family D Python tests to C++, one task open.

## 4. Code structure and shared utilities

- IDEA-0221 (missing): studio_shell.cpp and mainwindow.cpp (about 2,200 lines each), service.cpp and parser.cpp are not split; MG-1167 only reports.
- IDEA-0243 (missing): MG-1054 added an arrange<->analysis include cycle that is only recorded, not fixed.
- IDEA-0218 (missing): about 22 copied {code,message} error structs remain (deferred by F08 Q5).
- IDEA-0219 (partly done): repo_check still has two JSON parsers (py::Value and ux_json.h).
- IDEA-0027 MG-1026 (partly done): one place for SHA-256, CRC-32 and FNV, one task open.
- IDEA-0222 (partly done): the src/CMakeLists.txt module comment still leaves out ai.
- IDEA-0223 (missing): src/mgl/plan_rewrite.cpp still rewrites MGL with 20 regex calls.
- IDEA-0210 (missing): the VS generator is 5x slower than Ninja at configure; not measured or fixed.
- IDEA-0214 (missing): no opt-in coverage build.

## 5. Resources and generated outputs out of docs/

- IDEA-0215 (missing): docs/licenses has not moved to resources/licenses.
- IDEA-0216 (missing): grammar output still names docs/mgl/README.md.
- IDEA-0217 (missing): the metric check still requires a docs/lab/paper citation.
- IDEA-0113..0117 MG-1112..1116 (partly done): F43-A..D2 (generated outputs, reader migration, README fold, rules and citation sources) each have many open tasks.
- IDEA-0193 MG-1192 (partly done): CMake, presets and CI without rounds, four tasks open.

## 6. Musical features and export

- IDEA-0224 (missing): no import policy for a missing note-off (midi.open_note_closed).
- IDEA-0226 (missing): no "no program changes" export option.
- IDEA-0225 (missing): the two producer pack writers are not merged.
- IDEA-0230 (missing): Studio does not show the widened regeneration scope or strategy substitutions.
- IDEA-0231 (partly done): no Sequence motif relation.
- IDEA-0232 (partly done): octave folds in the generator path are still silent.
- IDEA-0233 (missing): the rhythm guide accepts only GM 35/36 kicks.
- IDEA-0234 (partly done): recipes exist, but there is no generate --recipe, strategies --status or compose_draft recipe field.
- IDEA-0235 (missing): no Track engineVersion (deferred until a version-2 strategy needs it).
- IDEA-0236 (missing): no "try another seed" action for duplicate takes.
- IDEA-0228 (missing): the old numeric adherence score is still there, waiting on a consumer map.
- IDEA-0057 MG-1056, IDEA-0060 MG-1059 (partly done): hook checks and scoped regeneration each have one task open.

## 7. Evaluation kit, paid-run and provider safety

- IDEA-0043, 0046, 0047 MG-1042/1045/1046 (partly done): kit definitions, paired checks and blind packet, and the dev corpus and promotion record each have one task open.
- IDEA-0110 MG-1109 (partly done): the scoped paid request builder has 14 tasks open.
- IDEA-0141 MG-1140 (partly done): the listening packet per b5 Rev 3 has two tasks open.
- IDEA-0147 MG-1146, IDEA-0151/0152 MG-1150/1151 (partly done): GEN adapter b and the NE6' order and restart have open tasks.
- IDEA-0155 MG-1154, IDEA-0156 MG-1155, IDEA-0163 MG-1162 (partly done): untrusted-text boundary, provider fingerprint and reproduction labels have open tasks.

## 8. DAW qualification and UI evidence

- IDEA-0091 MG-1090 (partly done): the scripted DAW edit and reimport compare has four tasks open.
- IDEA-0239 (partly done): there are no tracked DAW comparison summaries, so clean clones report NOT RUN.
- IDEA-0237 (missing): the safe "Open in REAPER" mode needs owner approval first.
- IDEA-0240 (missing): no decision on keeping both the classic window and the Studio 2.0 shell.
- IDEA-0241 (missing): no assistive-technology run is recorded; report "not run".
