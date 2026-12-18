# Implementation Plan: A song counts as model-written when every role that asks the model was answered

**Branch**: `feat/mg-3453-3487-small` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

## Summary

The aisong record of the real_validation developer tool (tests/tools/real_validation.cpp, MG-1141 block) computes
`all_roles_model_written` inline and counts the revision specialist's offline, 0-call outcome against it. The rule
moves into one function `mgrv::allRolesModelWritten(outcomes)` that leaves out outcomes of roles on a named list
(`mgrv::offlineByDesignRoles()` = {"revision_specialist"}) when they are offline, made 0 calls and did not fall back.
The record gains `roles_offline_by_design` and `model_written_rule` = 2 (generation and final). The Q11 oracle
(tests/oracles/q11/main.cpp) applies the same exemption for rule-2 records with its own code and keeps the MG-1141 rule
for records without the field. Tests: a pure unit test of the function in test_real_validation_role_outcomes, the new
generation keys in its key check, and new Q11 planted cases.

## Technical Context

**Language/Version**: C++20, Qt 6 test harness for real_validation (a developer tool, not mg_core)
**Primary Dependencies**: mg::orch::RoleOutcome (include/midigenesis/orchestration/coordinator.h); oracle JSON reader
**Storage**: result.json written per run; stored results read only
**Testing**: `test_real_validation_role_outcomes`, `oracle.q11_planted`
**Target Platform**: Windows x64; Linux and macOS development
**Constraints**: mocks only, offline; Q11 independence (standard library and the oracle's own JSON reader only);
mg_core untouched
**Scale/Scope**: one function, two record fields, one oracle branch, 4 new Q11 cases

## Constitution Check

- II Offline: tests use the scripted mock and planted files only. PASS
- III Optional integrations: provider paths unchanged; no silent fallback (announcement unchanged). PASS
- V Proportionate verification: the feature's two tests plus the product guards (tests/ changed). PASS
- VI Honest quality: the list can only exempt a 0-call, non-fallback offline outcome; mocks never count. PASS
- VII Provenance: frozen stored results unchanged; rule version recorded. PASS

Post-design: PASS.

## Project Structure

```text
specs/3475-mg-3475-all-roles-model-written/  spec, plan, research, data-model, contracts/, quickstart, tasks, checklists
tests/tools/real_validation.h|.cpp           allRolesModelWritten, offlineByDesignRoles, record fields
tests/qt/test_real_validation_role_outcomes.cpp  unit cases + new keys
tests/oracles/q11/main.cpp, PROTOCOL.md      rule-2 branch
tests/oracles/q11/cases/rule2_*/             planted cases; cases/expected.txt lines
```

## Complexity Tracking

None.
