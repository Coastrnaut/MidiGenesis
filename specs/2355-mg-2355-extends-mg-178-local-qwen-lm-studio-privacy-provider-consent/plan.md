# Implementation Plan: The privacy notice names who controls what the recipient keeps (MG-2355)

**Branch**: `feat/r7-g006-privacy` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

`mg::ai::RetentionDisclosure` gains one text field, `controlledBy`, filled by `retentionDisclosure()` per recipient
with the fixed wording of FR-002. `describeWhatIsSent()` adds the statement `retention_control` (sent = false) right
after `retention`, copying `controlledBy`. The payload preview and provider studio read the disclosure but print only
their own fields, so they are unchanged. One Qt-free check, `backlog.r8_082.ac01`, builds the notice for the four
recipients plus the test provider and runs its oracle once on a planted notice with the role statement removed.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: mg_core only (ai/consent); no Qt

**Storage**: N/A

**Testing**: CTest, `mg_core_tests` runner, PASS_REGULAR_EXPRESSION "mg2355_retention_role_check: OK"

**Target Platform**: Windows x64 of record; Linux, macOS dev

**Project Type**: desktop application, Qt-free core library change

**Performance Goals**: N/A

**Constraints**: Qt-free core; no network, no file read; existing statements unchanged

**Scale/Scope**: about 20 lines of product code, one check

## Constitution Check

- II Local-first, Qt-free core: change stays in mg_core with no Qt or network. PASS
- VI Honest claims: the role wording says only what MidiGenesis knows (who controls; not what is kept). PASS
- VII Privacy: the notice tells more, sends nothing. PASS
- V Proportionate verification: one check with a planted fault. PASS
- I, III, IV: not affected. PASS

Post-design re-check: PASS.

## Project Structure

```text
include/midigenesis/ai/privacy.h          # RetentionDisclosure::controlledBy
src/ai/consent/privacy.cpp                # retentionDisclosure() fills it
src/ai/consent/privacy_summary.cpp        # retention_control statement
include/midigenesis/ai/privacy_summary.h  # statement id list comment
tests/ai/privacy/mg2355_retention_role_check.cpp   # new check
tests/privacy_provider_r7.cmake           # R7-G006 registrations (moves the MG-2300 GUI registration here too)
tests/CMakeLists.txt                      # include line
tests/governance/gate_core_step/core-step-dropped-tests.tsv  # row for backlog.r8_082.ac01
docs/guides/privacy-security.md           # one sentence: the in-app notice names who controls it
```

**Structure Decision**: the wording lives with the retention text per recipient (clarification 2), so one function owns
both.

## Complexity Tracking

None.
