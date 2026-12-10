# Round 8 fold register

Scope additions placed into existing Round 8 entries before their specify step. The plan entries in
`../round8-plan.md` are not edited mid-stream; the fold text is applied to them in the next amendment window.
Each feature's specify step cites the row here and the named source. Research owns the values in its sources:
agents copy cases verbatim, and corrections arrive only as dated research correction notes applied as specify
amendments (the pinned source files are never edited).

Sources (all on `origin/research/paper`):
- H10 = `docs/lab/research-review-audit/rev10-round8-handoff.md`
- S6 = `docs/lab/research-review-audit/s6-golden-cases.md` at a3e01b71a
- P06 = `docs/lab/research-review-audit/mg1106-port-rules-goldens.md` at 3c4062bd6
- R12 = `docs/lab/research-review-audit/rev12-construct-checks.md`
- R15 = `docs/lab/research-review-audit/rev15-fixture-scan.md` at c2ad026f7
- FB = `docs/lab/paper/findings-backlog.md` at c26ed7ecb

Owner decisions cited below were given in the PM session on 2026-12-09 and relayed verbatim by the PM.

| Fold | Into | Source | Acceptance (summary; full text in the source) | Decision |
|---|---|---|---|---|
| S-1 note-tuple layer: tuple, scaling to 480 PPQ, region rule, unclosed-note flag (today tests/oracles/fileformat/smf.cpp:182-183 throws) | MG-1037 (product compare MG-1038) | H10 §2 | planted cases of H10 §2; unclosed note ends at end of track with a flag | placements approved (PM, ~19:30) |
| S-6 SMF byte fixtures G09, G10 (384 PPQ), G14, G17 | MG-1037 | S6 | cases verbatim | as above |
| Track identity: the note tuple keys on the track-name meta text; the track index is a recorded field, never part of the key; a missing or duplicate name sets `track_id_ambiguous` and the index breaks the tie with the flag kept | MG-1037, MG-1102 | research ruling (PM relay ~20:00) | planted missing-name and duplicate-name cases | research ruling |
| S-2 + S-7 O2/O3 lock and edit-cost oracle, G01-G21, 26-row mutation log; provisional rulings (program change on a locked track is a violation; invalid output P = 0/\|L\|, E = E_max; empty lock set P = 0/0) | MG-1102 (new) | H10 §3, §8; S6 | S6 cases verbatim | "Add MG-1102 and 1103 (Recommended)" |
| S-10 controls N1-N4, P1-P3 (N1, N3 first; P1 after MG-1059) | MG-1103 (new) | H10 §11 | H10 §11 | as above |
| S-3 P, D_lock, E and round trip in kit verify | MG-1045 | H10 §4 | H10 §4 | placements approved |
| S-5 exact McNemar named in the spec | MG-1047 | H10 §6 | H10 §6 | as above |
| S-4 key part (metadata trap, modal ambiguity) | MG-1049 | H10 §5 | H10 §5 | as above |
| S-4 range, density, program, bar-count checks (chord-at-bar dropped) | MG-1050 | H10 §5 | H10 §5 | S-12 "No, not checked (Recommended)" (option B) |
| S-8 fidelity fields (lock-table hash, request-template hash, endpoint host) and checker; xref MG-1078 | MG-1044 | H10 §9 | H10 §9 | placements approved |
| FB-011 seeded interleaved per-brief arm order (bench mode records and enforces it) | MG-1043 | FB FB-011 | recorded order = master-seed permutation | placement table approved (~20:00) |
| FB-011 planted swap fails the fidelity checker | MG-1044 | FB FB-011 | planted swap fails | as above |
| FB-015 index.csv sha256 re-check command | MG-1044 | FB FB-015 | FB-015 | as above |
| FB-014 evidence record hashes all 46 release-folder files and records the Qt version string | MG-1012 | FB FB-014 | FB-014 | as above |
| FB-016 second-host reproduction of the study build (compared via MG-1012's manifest) | MG-1097 | FB FB-016 | FB-016 | as above |
| FB-017 no C-library transcendental call in src/generators outside the portable module | MG-1094 | FB FB-017 | census clean; goldens unchanged or re-pinned with a version bump | as above |
| FB-034 note that the qt-docs stubs are synthetic | MG-1094 | FB FB-034 | note present | as above |
| W3C notice for tests/fixtures/musicxml/xsd-4.0/xml.xsd in its SOURCE.md (xsd byte-unchanged) | MG-1094 | R15 | notice present, xsd unchanged | placement given (~19:10) |
| FB-019 runner within 2x of the old runner; research.r7_runner_slim passes under -j 24 first attempt, no RUN_SERIAL | MG-1009 | FB FB-019 | FB-019 | placement table approved |
| FB-025 metrics whose input is lost through SMF become not_estimable (no default 0.5) | MG-1105 | FB FB-025 | FB-025 | as above |
| REV-12 item 3, weight-profile composite on SMF: unknown units reported, no silent renormalisation | MG-1105 (new) | R12 | R12 | "Add all three (Recommended)" |
| D1 D2 D3 D4 D7 D8 D9 doc-vs-code decisions (clarify step, research reviews; D2 informs MG-1107) | MG-1105 | P06 | goldens record both values | mapping sent (~19:50) |
| REV-12 item 1, key verdict reads `defined` (empty song + C major target gives undefined); modal tonic checked | MG-1054 (+ MG-1049 oracle case) | R12 | R12 | approved |
| FB-029 third-poor key estimate reported as undefined/ambiguous at low margin | MG-1054 (+ MG-1049) | FB FB-029 | FB-029 | placement table approved |
| D5 D6 key verdict on undefined input; key-tie rule | MG-1054 (+ MG-1049) | P06 | P06 | mapping sent |
| REV-12 item 4, E41 accent_alignment cell (gap > 17.8) and progressive_trance zero-weight syncopation refused | MG-1058 | R12 | R12 | approved |
| REV-12 item 2, distinct composite names, old CLI name refused with a pointer, planted gaming case; lands only at X06 | MG-1104 (new) | R12 | repeated note must not outscore a varied melody | "Add all three (Recommended)" |
| Independent port of the composite members under R1-R7, 73 goldens + 73 planted rows | MG-1106 (new) | P06 | tolerances exact / 1e-9 / 1e-7 | as above |
| FB-024 one melody-line rule across metric families | MG-1107 (new) | FB FB-024 | FB-024 | "Add both (Recommended)" |
| FB-028 viaMgl keeps the declared mode; starts after X06 | MG-1108 (new) | FB FB-028 | cli.r6_lab_arm_minor_mode | as above |

Not placed in Round 8: FB-030 (later round); FB-032 held until E65's result. RC1-visible metric value changes land
only at X06, with a version bump where goldens change.

## Golden pins (fixed specify inputs for G11)

Agents verify each file's sha256 (committed LF bytes, read with `git show origin/research/paper:<path>`) before use
and refuse a mismatch.

| File (docs/lab/research-review-audit/) | sha256 | Commit |
|---|---|---|
| s6-golden-cases.md | 9fad50fa81aa470d30534d5d94f85d395de802cd299e9d40206251d6fb65ff6c | 41942816c |
| mg1106-port-rules-goldens.md | 05bfa312270a296dc88a4346e2ab620cd011ffb73fd0c5e4f699e5805b1b492d | 3c4062bd6 |
| mg1106-amendment-001.md (rulings F1, A1-A5; 6/8 case CT68: 11/12 expected, a tick-in-bar lookup gives 8/12) | 55cca955079bcbbaca42404dc5c0ee7e7bb1c3dc3bbd6218e1364d521ea4f08e | 4e2b21aff |

Rulings in goldens-second-pass.md (2150399d7): a locked track with a changed program contributes no tuples to O
(S-6 G12b); G22 is base B0, an empty lock set and output B0. The second pass agreed on all 66 sampled cases.

## MG-1044 protocol clauses (declared context)

Specify input for MG-1044, valid for either O13 design: `docs/lab/research-review-audit/s9-s11-protocol-clauses.md` at 297361a3a (sha256 a65e156ed4f0e3f373364ca4b69ee4ded1dc7eeb36087e407b88abc4702b8d7c), clauses S9-12a and S9-12b and
the mechanism table S9-5. New mechanisms M7 (declared context, locked; native C and paid D) and M8 (offline unlocked
whole-song; native A); native B maps to M5 as E0. Pre-dispatch record fields on every arm: `route`,
`context_sha256`, `regen_scope_sha256`; brief manifest adds `declared_context_sha256`, `scope_sha256`,
`whole_song_scope_sha256`. Failure codes route_mismatch, context_mismatch, context_empty, context_given,
pair_differs, scope_not_whole; one passing and one failing planted record per mechanism.

## Documentation count scope (owner decision)

Owner, PM session 2026-12-09, verbatim: "Also count tool READMEs". The docs target is a hard cap of 39 counted
documents; it replaces the plan's "12-14 total". Counted: docs/, root and legal files, and the 43 test, script and
example READMEs, which are folded into ONE engineering testing volume (target about 32 engineering documents; research
keeps 17). Excluded: specs/ (to 0 on main per plan), test fixtures and tool config (.claude, .specify). Research's
count: `docs/lab/research-review-audit/doc-count-40.md` at 77123960a (sha256 69886796945b78a3a66689bb04f1c7c38e116e0409c09d27c973f58ae3315824). Applies to MG-1053 (count check: 39 passes, 40 fails, README scope included),
MG-1099 and MG-1100 (F43); the plan entries take this text in the next amendment window.

## 400 USD study staging (owner decision)

Owner, PM session 2026-12-09, verbatim: "i agree, as you recommneded". No study budget is committed now; the split is
decided after the A5 pilot. New id MG-1109 (scoped paid request builder: S, W and S-nolock request templates on a new
paid route; today the only paid route is the whole-song bench, comparative_benchmark.cpp:425/441), placed with
MG-1043/1044, lands at X06. Inputs on origin/research/paper: `docs/lab/research-review-audit/option3-400-proposal.md`
at f0037281d (sha256 a80a147074ba418b32e46d98c935c6f2d6c5d71302f7f87532783fba481b06e7) and
`docs/lab/research-review-audit/design-gap-routes.md` at d00a009aa (sha256
b62a66b92256ea846e549105f13abbe62f8ceaf684194b22f264b3df7e3b0fdc). Held with no ids until A5 shows the need: the
arm-D planner path and the independent continuity oracle.

| Fold | Into | Source |
|---|---|---|
| Eight-arm seeded order (extends FB-011) | MG-1043 | option3-400-proposal.md |
| First-request hash (with M7/M8 above) | MG-1044 | option3-400-proposal.md, design-gap-routes.md |
| Native arm A | MG-1062 | option3-400-proposal.md |

## MG-1109 specify input (design-gap-routes.md §6)

`docs/lab/research-review-audit/design-gap-routes.md` at d00a009aa (sha256 b62a66b92256ea846e549105f13abbe62f8ceaf684194b22f264b3df7e3b0fdc), section 6, the same pin as the staging section, for
MG-1109. W is a mode (scope `whole`) of the new builder, not the RC1 bench route; the bench route stays unchanged
(acceptance: comparative_benchmark's paid route is byte-unchanged in behaviour, so RC1 records and reproduction are
untouched). S records `scope_stripped_request_sha256`; W's first-request hash must equal it (failure code
request_differs), checked in MG-1044. About 16.5 h: MG-1109 is split at its specify step under cycle-time rule 7 and the
layout is reported to the PM. Arm D stays held with no id until A5. Research owns the P06 text.

## Red-team items for the paid routes (option3-400-redteam.md)

| Fold | Into | Source |
|---|---|---|
| MG-1109 dependencies: MG-1044, MG-1080 and MG-1081; MG-1059 is not a predecessor. The plan entry takes this in the next amendment window | MG-1109 | option3-400-redteam.md (research/paper) |
| Cap, shares and end date configurable per study (today hard-coded 1000 / 500 / 400 / Dec 12). Planted tests: a request over the configured cap is refused; a request after the configured end date is refused | MG-1079 | as above |

Dedicated study keys with console spend limits are an owner choice at study time (no engineering item). About 21 h of
paid-route engineering follows X06.

## Funding rule T4 (research aa9786350; check `docs/lab/research-review-audit/t4-refusal-code-check.md` at f7dbb4411, sha256 1cd2b93898ce136569ca4c0719b47f72394afc1c741a79b342f1cd89a3f65721, section 4)

| Fold | Into | Source |
|---|---|---|
| The attempt record gets a TYPED `refusal_code` field, separate from the free-text `reason`, holding the workspace code verbatim (`ws.service.locked`, from src/cli/studio_plan.cpp:283 and the service at service.cpp:555/:586), never the MCP rename `mcp.compile.locked` (authoring_tools.cpp:156). Checker failures `refusal_code_missing` (a refused S, S-nolock or D attempt with no code) and `field_missing`. Four planted mock-only records, zero paid calls | MG-1044 | t4-refusal-code-check.md section 4 |
| The scoped request builder writes `refusal_code` from the plan-path result | MG-1109 | as above |

## 400 USD study amendment-window hand-off (research `docs/lab/research-review-audit/round8-amendments-study400.md` at f28633904, sha256 9e26955354882ee2fb83381ef9c5d4def67638a7fb5762874561d2e5a4e77170)

Folded now; the plan entries change at the amendment window.

| Fold | Into | Notes |
|---|---|---|
| Typed `refusal_code` (the workspace code verbatim, never the MCP rename), S9-7 and S9-13 folded in; checker codes `refusal_code_missing`, `field_missing`; a closed status set so T2 is never unknown; 9 mock tests, about 1.5 h | MG-1044 | supersedes nothing in the T4 rows above; adds the closed status set and the test count |
| Budget profile: a Qt-free profile (cap, shares, end date, opening balance, key labels, its own ledger), byte-identical to the frozen behaviour when absent (today hard-coded at real_validation.h:21-26 and key_ring.h:31-40, hard stop 2026-12-13T04:59Z, so the frozen design cannot run the 400 study after Dec 13); owner-only shares open only through a ledger entry quoting the owner; the profile sha256 on every dispatch line; 12 mock tests, about 5.5 h in two slices | MG-1079 | the one-off chore/reserve-share-midi branch (this window only, never merged, X06 decides) is not this design |
| Dependencies MG-1043, 1044, 1078, 1079, 1080, 1081 (not MG-1059); specify input re-pinned from d00a009aa (withdrawn "base kept" rule) to f7dbb4411; effort 4-6 h (research) vs about 16.5 h (this register) reconciled at specify with the rule-7 split; 13 mock tests | MG-1109 | |
| Arm D and the continuity oracle | held | no id until A5 |

## Study blockers FB-075, FB-076, FB-078 (research `docs/lab/paper/findings-backlog.md` at 88ef63c85, sha256 9ef4680528627cd850911ed38291fa065f3007374d5cf65d07b710ee0e3f57ed)

| Fold | Into | Notes |
|---|---|---|
| FB-076: the brief overlap-audit tool, a Qt-free `mg_evidence` command with research's goldens OA-1..OA-7 and the planted motif pairs; no 400-study brief is sealed without it | MG-1110 (new) | owner, PM session 2026-12-09, verbatim: "Add MG-1110 (Recommended)"; one extend on round8/integ, 110 -> 111 |
| FB-075: the export writes each MGL track name as the SMF track-name meta event (brief locks match tracks by name), and every engine note stays within its declared register (the RANGE checks rely on it); tests for both | MG-1059 / MG-1050 (at specify) | consistent with the track-identity rule above (key on the track-name meta text) |
| FB-078: a blind pair-count mode for T3 that prints only the discordant count and n_pairs, never a per-brief field; planted test that no per-brief field is printed | MG-1102 | falls back to the kit operations if MG-1102 is too full at specify; the PM is told |
| Holm fill uses the existing `studio stats adjust` (MG-902) | none | no change needed |

## Documentation cut decisions (research `docs/lab/research-review-audit/doc-cut-decision-packet.md` at 6154a8f17, sha256 d7666902da7cd9428bcbab3c7a9459ef65a04064804170fe8f8d039bdcb80e45)

Owner, PM session 2026-12-09, verbatim: "Accept all recommended". Planned total 34 documents under the cap of 39. Engineering parts
land after the runs and X06.

| Fold | Into | Owner of the change |
|---|---|---|
| Q1: move the E17 variant files unchanged into tests/fixtures/; fold their README into the one engineering testing volume | MG-1053 / MG-1099 / MG-1100 (the docs features; placed at specify) | engineering |
| Q7: repoint help.json's default away from p1/RESULTS.md and re-record help.json | MG-1053 / MG-1099 / MG-1100 (placed at specify) | engineering |
| Q6: the 400 USD study protocol is one frozen file, counted in the 34 | MG-1109 and the docs count check | engineering count, research text |
| Q2: experiments-r6.md stays permanently | none | research |
| Q3: keep 6 v2/ records, merge 14 | none | research |
| Q5: locator table in the paper README | none | research |

## governance.r6_evidence_build_record on Round 8 branches (PM ruling 2026-12-09)

Expected failure on round8/* branches until X06, cause "post-freeze build-input change on a Round 8 branch"; any other failure of the
test is a real failure; X06 cannot close with it failing.

| Fold | Into | Notes |
|---|---|---|
| Teach the check about post-freeze rounds (a Round 8 build-input change on a round8/* branch is accepted with its round recorded; a post-freeze build-input change on main without a new freeze record is still refused) or re-scope the evidence build record; planted tests for both cases; never merely disabled | MG-1000 (governance) | owner of the fix before X06 |

## MG-1110 scope additions (research `docs/lab/research-review-audit/r14-corpus-procedure.md` at effb7789e, sha256 afe2ff2df17c6d290a4eb1a39f0b8de8e7be96a512b5416de6a96e15f43c7afb)

| Fold | Into | Notes |
|---|---|---|
| Corpus input: reads MusicXML (OpenEWLD lead sheets), MIDI (Mutopia) or a plain note list; corpus and brief fingerprints come from ONE canonical token string | MG-1110 | otherwise the hashes never match |
| Keyed fingerprints: HMAC with a custodian-only key, never in the repo, read from outside the tree at run time; planted test that the key never appears in any output or log | MG-1110 | |
| No network: MG-1110 never downloads anything; research fetches the two owner-approved corpora | MG-1110 | |
