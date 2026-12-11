# Evidence: MG-1079b targeted tests (T013)

Slot-2 Release build (agent-ninja-release, full build), branch round8/mg-1079b-followups at 7abae09b5 plus nothing uncommitted,
2026-12-10, through the build and test tokens. Mock and no-send only: no provider, network, real key, key file or
Credential Manager entry (test_real_validation_connect writes a test Credential Manager target and was not run).

| Test | Result |
|------|--------|
| core.budget_profile_parse (good profile + 29 malformed classes) | Passed |
| core.budget_share_open (closed/open/other hash/other share, 5 malformed lines, 10,000-line ledger, key-ring hard-stop override) | Passed |
| core.budget_deadline, core.budget_estimate_vs_recorded, core.budget_price_missing_admission | Passed |
| core.provider_budget_standalone, _concurrency, _crash; test_budget | Passed |
| core.r6_multikey_rollover, _caps, _no_resend, _hard_stop; governance.r6_multikey_redaction (key-ring tests; no core.key_ring* tests exist) | Passed |
| test_real_validation_budget (new slots profileAbsentChangesNothing, profileCapsAndEnd, profileOwnerOnlyShare, profileShaOnDispatchLines, profileAlbumBibleLimit, profileRefusals) | Passed |
| test_real_validation_authz (option table now lists budget-profile), test_real_song_production | Passed |
| docs.audit_fields, docs.audit_fields_selftest, core.r6_audit_fields | Passed |

Fixes found by the run: the good-profile fixture's share caps summed above its combined cap (test data, now 299.5 + 100.5);
`budget-profile` was missing from the common option table of `real_validation run` (the Qt tests call the wire probe
directly, so only test_real_validation_authz's table check caught it).

Governance and docs: see specs/1113-mg-1093b-shared-file-name-rule/evidence/targeted-tests.md (one run for the group).
