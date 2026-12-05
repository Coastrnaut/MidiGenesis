# Retired checks (MG-867, R6-291)

Owner decision 2026-12-04 ("Yes, retire them", Round 6 plan entry MG-867): the Round 3-5 migration audits and the R1/R2
frozen-history checks are retired, not ported. Each retired CTest registration was run once with its registered
command on the feature's base commit (main at the start of MG-867) before the scripts were deleted; the combined output
is stored under `.autonomy/evidence/MG-867/retired/` (home paths redacted to `%USERPROFILE%`) and the sha256 of its
LF text (a CRLF checkout compares equal after newline normalization) is recorded below. Verdict is the CTest judgement (exit code, or the PASS_REGULAR_EXPRESSION when the test has
one). Script blob is `git rev-parse <commit>:<script>`. The recorder is `.autonomy/evidence/MG-867/record_retired.py`.
CTest `governance.r6_retired_checks_recorded` (`mg_repo_check retired-checks`) keeps this table, the stored outputs and
the absence of the retired names in live files consistent.

The Round 6 migration audit, which imported helpers of the Round 3 and 4 audits and ran the Round 5 audit as a
validator, is ported to `mg_repo_check round6-migration` under the unchanged CTest name `governance.round6_migration`.
The final reconciliation report (`docs/lab/engineering/release/final-reconciliation.json` and `.md`) stays as its last
written record and is no longer regenerated.

| CTest name | script | verdict | exit | output sha256 | output | commit | script blob |
|---|---|---|---|---|---|---|---|
| benchmark.round1_audit | scripts/benchmark_audit.py | pass | 0 | 056c293d29a897941887274a7ac3694816964c8629abff499f03402cb786e81e | .autonomy/evidence/MG-867/retired/benchmark.round1_audit.log | 2ec72406d6040c7cd7301bfc69e026ab1dbc9117 | 69a355599526f22689b0507e07a1c77cf6114efa |
| benchmark.round1_audit_unit | scripts/benchmark_audit.py | pass | 0 | 9ce4a74d6d159c589eb0cee529353f656ee40e5f04861b6f55770af9563aedf9 | .autonomy/evidence/MG-867/retired/benchmark.round1_audit_unit.log | 2ec72406d6040c7cd7301bfc69e026ab1dbc9117 | 69a355599526f22689b0507e07a1c77cf6114efa |
| governance.evidence_map | scripts/evidence_map.py | pass | 0 | e46d4098d67c981b2c68a9d1df6bd705b3471eb57713881e20dfb40748fdde9f | .autonomy/evidence/MG-867/retired/governance.evidence_map.log | 2ec72406d6040c7cd7301bfc69e026ab1dbc9117 | 2b4b340d9036e79625408adf75603d28b50b89c0 |
| governance.evidence_map_negative | scripts/evidence_map.py | pass | 0 | b56c77743fa1741ec66589bbefe67b89947562a4129a2d44e5248b5e6b5057d0 | .autonomy/evidence/MG-867/retired/governance.evidence_map_negative.log | 2ec72406d6040c7cd7301bfc69e026ab1dbc9117 | 2b4b340d9036e79625408adf75603d28b50b89c0 |
| governance.final_reconcile | scripts/final_reconcile.py | pass | 0 | a35e7e04c2465165de779c151020b75e0c4aacbda2da65128a5749a12e8b5351 | .autonomy/evidence/MG-867/retired/governance.final_reconcile.log | 2ec72406d6040c7cd7301bfc69e026ab1dbc9117 | f60d543f43e1cf8d256d111805fa9e22cfffb2e5 |
| governance.final_reconcile_negative | scripts/final_reconcile.py | pass | 0 | acd8ee4a92aea7c3a844261d3b0d04af26556d564281d4a0493048797fd168c4 | .autonomy/evidence/MG-867/retired/governance.final_reconcile_negative.log | 2ec72406d6040c7cd7301bfc69e026ab1dbc9117 | f60d543f43e1cf8d256d111805fa9e22cfffb2e5 |
| governance.final_reconcile_round3_negative | scripts/final_reconcile.py | pass | 0 | 734b2ac568e1f640dfe2fd6bfdd5bb4cc19be0aa95cb6950b712c57374b2a89c | .autonomy/evidence/MG-867/retired/governance.final_reconcile_round3_negative.log | 2ec72406d6040c7cd7301bfc69e026ab1dbc9117 | f60d543f43e1cf8d256d111805fa9e22cfffb2e5 |
| governance.final_reconcile_round4_negative | scripts/final_reconcile.py | pass | 0 | 4367743f85e8edc9aa4b20736dc7e9eaed533f967f9959d3c2c266ddcd27c6cc | .autonomy/evidence/MG-867/retired/governance.final_reconcile_round4_negative.log | 2ec72406d6040c7cd7301bfc69e026ab1dbc9117 | f60d543f43e1cf8d256d111805fa9e22cfffb2e5 |
| governance.final_reconcile_round5_negative | scripts/final_reconcile.py | pass | 0 | 1276f7aa9396dbc8c7b1d5b3e785c2d27e2c8289bd98f39fa20fcff56e8de0f1 | .autonomy/evidence/MG-867/retired/governance.final_reconcile_round5_negative.log | 2ec72406d6040c7cd7301bfc69e026ab1dbc9117 | f60d543f43e1cf8d256d111805fa9e22cfffb2e5 |
| governance.research_backlog | scripts/research_backlog.py | pass | 0 | a02d14f71e012f897927acc8efd5dfaee3b8b8c4a8d55fe41da91a266e7000b6 | .autonomy/evidence/MG-867/retired/governance.research_backlog.log | 2ec72406d6040c7cd7301bfc69e026ab1dbc9117 | 860193d35a7035ff8e4ab021657bc3005934f41b |
| governance.research_backlog_negative | scripts/research_backlog.py | pass | 0 | 07b572ffe2a0dc738baa45f142c1775c86046771cf47ea7894a110136485c1f9 | .autonomy/evidence/MG-867/retired/governance.research_backlog_negative.log | 2ec72406d6040c7cd7301bfc69e026ab1dbc9117 | 860193d35a7035ff8e4ab021657bc3005934f41b |
| governance.round3_migration | scripts/round3_migration_check.py | pass | 0 | 17961506cc281effaa4921db8aa592676a4a43ce64ff37e8febea2c22f5c47e0 | .autonomy/evidence/MG-867/retired/governance.round3_migration.log | 2ec72406d6040c7cd7301bfc69e026ab1dbc9117 | b2e13963fc2534b80fbc2cb68f9871b12934ed30 |
| governance.round3_migration_negative | scripts/round3_migration_check.py | pass | 0 | 09b8668fda661bfd4f45d3e916d74ea699c6c42d1ac7f5bc20c22e76c906b729 | .autonomy/evidence/MG-867/retired/governance.round3_migration_negative.log | 2ec72406d6040c7cd7301bfc69e026ab1dbc9117 | b2e13963fc2534b80fbc2cb68f9871b12934ed30 |
| governance.round4_migration | scripts/round4_migration_check.py | pass | 0 | 0597e6dc18665317f7bf650d7732eaa3b740f1459783aaff985701907b6576c2 | .autonomy/evidence/MG-867/retired/governance.round4_migration.log | 2ec72406d6040c7cd7301bfc69e026ab1dbc9117 | 706c202a90d9536487181001f783622150bd231d |
| governance.round4_migration_negative | scripts/round4_migration_check.py | pass | 0 | decb3d50f86b958695c1ab1dc0d63f2089d721ff706a70a40a282be062945c7b | .autonomy/evidence/MG-867/retired/governance.round4_migration_negative.log | 2ec72406d6040c7cd7301bfc69e026ab1dbc9117 | 706c202a90d9536487181001f783622150bd231d |
| governance.round5_migration | scripts/round5_migration_check.py | pass | 0 | 41b33acbc871daed2ef99e0abba3708e8f199607e1cd22827400f013276010be | .autonomy/evidence/MG-867/retired/governance.round5_migration.log | 2ec72406d6040c7cd7301bfc69e026ab1dbc9117 | f4d27313022ec7f52eb7204471c39ae08c3b5197 |
| governance.round5_migration_negative | scripts/round5_migration_check.py | pass | 0 | 5b019aae8acbc2d860d05a7dacaa1a721bc8b1d12b177836ed6b8876e505ec10 | .autonomy/evidence/MG-867/retired/governance.round5_migration_negative.log | 2ec72406d6040c7cd7301bfc69e026ab1dbc9117 | f4d27313022ec7f52eb7204471c39ae08c3b5197 |
