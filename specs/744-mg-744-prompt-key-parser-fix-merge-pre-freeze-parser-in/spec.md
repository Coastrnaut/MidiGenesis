# Feature Specification: Prompt key-parser fix merge (pre-freeze parser input)

**Feature Branch**: `feat/mg-669-originality-screen` (group branch; lead rule 2026-12-05: about 5 related features per slot branch)

**Created**: 2026-12-05

**Status**: Draft

**Input**: MG-744 (R6-246), theme T31 (Recorded LLM plans); Spec Kit prompts docs/lab/round6/prompts.md#r6-246.
Predecessors MG-644, MG-651, MG-652 (all pass).

## Clarifications

### Session 2026-12-05

- Q: Merge or cherry-pick? → A: Merge, so 4effd7d0 itself becomes an ancestor that R6-230 can check with
  `git merge-base --is-ancestor`. Applied: 4effd7d0 was already merged into main by 1fe09d72 before this feature
  started, so the branch already contains it; a further merge is a no-op and none is made (FR-001, Edge Cases).
- Q: What is recorded for the tempo branch? → A (prompt): `excluded`, because e0ccb5c0 is a red phase. Applied
  (reversible lead decision, documented divergence): the premise no longer holds; the tempo branch's implementation
  68d69280 was merged into main with the key branch by 1fe09d72 on 2026-12-03 and its tests run in the suite, so
  recording `excluded` would be false. The record states `merged` with merge commit 1fe09d72 and names e0ccb5c0 and
  68d69280 as the commits checked; R6-230 accepts `merged` or `excluded` (FR-003).
- Q: How are conflicts with main resolved? → A: In favour of main's later changes plus the branch's key reading; the
  named tests and the prompt and benchmark suites are rerun. Applied: no conflict exists (already merged).
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound
  connections, 0 USD (FR-005).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The evidence build reads the stated key of every tuning prompt (Priority: P1)

An experiment runner builds the Round 6 evidence binaries (R6-230). The prompt compiler in that build must read the
stated key of all 30 MG-286 tuning prompts (the MG-064 fix of branch fix/r5-prompt-key-parser, commit 4effd7d0), and
the freeze must be able to prove it with a plain ancestry check, without a person merging anything.

**Why this priority**: E-entries that compare prompts depend on the key being read; a missing fix silently weakens them.

**Independent Test**: the four named tests `core.prompt_key`, `cli.prompt_key_bare`, `cli.prompt_key_default`,
`cli.prompt_key_flat` pass on the branch, and `git merge-base --is-ancestor 4effd7d0 HEAD` succeeds.

**Acceptance Scenarios**:

1. **Given** the feature branch, **When** the ancestry of 4effd7d0 is checked, **Then** 4effd7d0 is an ancestor.
2. **Given** the prompt "Driving rock verse in E ...", **When** `midigenesis generate --prompt` runs, **Then** it prints
   `prompt key: E major (stated "in E")` (a bare tonic is major).
3. **Given** "... in B-flat minor ...", **When** it runs, **Then** it prints `prompt key: Bb minor (stated "in B-flat minor")`.
4. **Given** a prompt with no key, **When** it runs, **Then** it prints the notice
   `key not stated; using <key> (default of preset <preset>)` (never silent).
5. **Given** the MG-286 comparative benchmark, **When** its tests run, **Then** they still pass unchanged (they stay
   pinned to the Round 1 key grammar).

### User Story 2 - The parser inputs are recorded for the freeze (Priority: P1)

R6-230 copies the decision for both prompt-parser branches from one record. The record names, for the key branch,
`merged` with the merge commit, and for the tempo branch (fix/r5-prompt-tempo-parser) either `merged` with its merge
commit or `excluded` with the commit checked, so the freeze never waits for a person.

**Independent Test**: the record exists, parses, and every commit it names exists and is an ancestor of the branch
(for `merged`).

**Acceptance Scenarios**:

1. **Given** the record, **When** it is read, **Then** `prompt_key_parser_fix` is `merged` with the commit that merged
   4effd7d0 into main, and that commit is an ancestor of the branch.
2. **Given** the record, **When** it is read, **Then** `prompt_tempo_parser_fix` states `merged` or `excluded` with the
   commit checked and a one-line reason.

### Edge Cases

- The branch was already merged into main before this feature started: no new merge commit is made; the record names
  the existing merge commit (a second merge of an ancestor is a no-op).
- A later change to the key grammar after the freeze needs a new freeze (R6-230 rule), not an edit of this record.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: 4effd7d0 (full id 4effd7d0558b717fa75c34fa086cecc6212fd6b0) MUST be an ancestor of the feature branch (and so of the freeze commit once merged).
- **FR-002**: The four named tests MUST pass; the existing prompt and benchmark suites (prefixes `core.prompt_`,
  `cli.prompt_`, and the MG-286 benchmark tests `benchmark.comparative_report` and `benchmark.comparative_reduced`) MUST stay green and unchanged.
- **FR-003**: docs/lab/engineering/rounds/round6/parser-inputs.json MUST record both branches: name, tip commit
  checked, decision (`merged` | `excluded`), merge commit (for `merged`) and reason.
- **FR-004**: The record MUST state facts that `git merge-base --is-ancestor` can confirm; no decision is left open.
- **FR-005**: Offline only, zero outbound connections, 0 USD; mg_core stays Qt-free.

### Key Entities

- **Parser-inputs record** (`midigenesis.r6.parser_inputs/1`): prompt_key_parser_fix, prompt_tempo_parser_fix, each
  {branch, commit_checked, decision, merge_commit?, reason}.

## Success Criteria *(mandatory)*

- **SC-001**: `ctest --preset windows-msvc-release -R "^(core\.prompt_key|cli\.prompt_key_bare|cli\.prompt_key_default|cli\.prompt_key_flat)"` lists 4 tests and all pass.
- **SC-002**: 2 of 2 parser branches have a recorded decision whose commits are confirmed by ancestry checks.
- **SC-003**: 0 changes by this feature to src/evolution/comparative_benchmark.cpp (the Round 1 grammar pin) and to tests/evaluation/CMakeLists.txt (the two benchmark tests).

## Assumptions

- Facts found at the start (2026-12-05): 4effd7d0 is already an ancestor of main through merge commit 1fe09d72
  (2026-12-03, "prompt compiler reads stated keys and tempi"), which also merged the tempo branch with its
  implementation 68d69280 after the red phase e0ccb5c0. The prompt text assumed the tempo branch held only the red
  phase; the record therefore states the facts found (see Clarifications).
