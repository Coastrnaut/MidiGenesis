# Feature Specification: Simple-id checks without regex and retained-regex bounds

**Feature Branch**: `round8/mg-1031-1032-scanner` (group G7; spec folder `specs/1032-mg-1032-simple-id-checks-without-regex`)

**Created**: 2026-12-09

**Status**: Draft

**Input**: MG-1032 (Round 8, handle F10-b, group G7, wave 2, start PRE: branch only, merge after X06). Master plan
`round8-master-plan.md` section R8F10 and acceptance R8F10-AC01 (simple IDs), R8F10-AC04 (malformed registration) and
R8F10-AC06 (retained regex). Predecessor: MG-1031 (boundary secret scanner; an ordering predecessor: it removes the redaction regexes first, and
this feature's minimization scans follow the same explicit-scan style while keeping their own detection grammar so the
answers stay identical). Files:
`src/orchestration/role.cpp` (prompt-minimization check, lines 306-316 at the branch base), the id checks in
`src/mcp/resources.cpp`, the line parser of `src/analysis/corpus_holdout.cpp` and the pattern bounds in
`src/mgl/schema.cpp`. MG-1042 (experiment kit definitions, F46) waits on this feature and reuses the simple-id checks
for its experiment and feature ids.

## Clarifications

### Session 2026-12-09

Autonomous run: each answer is a documented reversible default (no blocking questions).

- Q: What error code does a refused simple id carry? → A: One code, `id.malformed`, with a message naming the failing part
  (`empty`, `prefix`, `digit count`, `character at byte <N>`, `range`); callers that already have their own codes (MCP,
  corpus) keep returning those, so their outputs do not change.
- Q: How many digits may a numbered id have? → A: `MG-` ids 3 to 18 digits (18 always fits in 64 bits), `E` ids 2 or 3
  digits; leading zeros are allowed only up to the minimum width (`E02` yes, `MG-0999` no: a 4-digit MG id must not
  start with 0).
- Q: When are the schema-pattern bounds checked: at schema load or at validation? → A: At validation, where the keyword
  is met, exactly as today's invalid-pattern error; no new load step.
- Q: Does the census reviewed-files option change the existing `governance.r8_regex_census` outcome for other files? →
  A: No. Files not named keep today's behaviour (unclassified rows are listed, not failed); only named files fail on a
  missing row.
- Q: Do the MCP id checks change their error messages? → A: No. The messages and codes stay byte-identical; only the
  checking code changes.

## User Scenarios & Testing *(mandatory)*

The users are the tools and agents that address MidiGenesis objects by id (MCP clients reading resources and prompts,
the corpus holdout verification, the evidence kit of MG-1042) and the reviewers who keep the list of regular
expressions that remain in the product.

### User Story 1 - Simple ids are checked by an explicit ASCII grammar (Priority: P1)

A client passes an id: a session, project or candidate id (`s_`, `p_`, `c_` and 32 lower-case hex digits), a sha256
digest (64 lower-case hex digits), a feature id (`MG-` and three or more decimal digits) or an experiment id (`E` and
two or three decimal digits). Each is checked today by a regular expression (or not at all). The check must accept
exactly the documented grammar: ASCII only, no sign, no Unicode digit, no surrounding space, no partial match.

**Why this priority**: R8F10-AC01; MG-1042 needs one id check it can trust for E and MG ids.

**Independent Test**: a hand-written expected table of ids and outcomes (accepted with value, or refused with a clear
reason) runs through the id checks.

**Acceptance Scenarios**:

1. **Given** `MG-999`, `MG-1000` and `E02`, **When** parsed, **Then** they are accepted with the numbers 999, 1000 and 2
   and the canonical text unchanged.
2. **Given** `MG-99` (too few digits), `mg-999` (wrong case prefix), `MG--999`, `MG-+999`, `MG- 999`, `MG-999 ` (trailing
   space), `MG-９９９` (full-width digits), `MG-٩٩٩` (Arabic-Indic digits), `E2`, `E0002`, `E-02` and an empty string,
   **When** parsed, **Then** each is refused with a reason naming the bad part (prefix, digit count, non-ASCII or
   non-digit character).
3. **Given** `s_` plus 32 lower-case hex digits, **When** checked as a session id, **Then** it is accepted; with upper-case
   hex, 31 or 33 digits, a `p_` prefix, a trailing newline or an embedded NUL, it is refused.
4. **Given** a feature id larger than the 64-bit range (`MG-` and 25 digits), **When** parsed, **Then** it is refused, not
   wrapped.

---

### User Story 2 - Malformed registrations are refused before anything runs (Priority: P1)

A typed record that registers ids is loaded before work starts: the corpus holdout hash record (`<sha256>  <path>` lines
and a final `set <sha256>`), the MCP resource URI `midigenesis://session/<sid>/project/<pid>/summary` and the MCP prompt
arguments. A bad id, a duplicate, a missing field or a stray character must be refused field by field before anything
is read or executed, and nothing may fall back to a partial parse.

**Why this priority**: R8F10-AC04; a half-read registration is worse than a refusal.

**Independent Test**: negative records written in the test (synthetic, never holdout data) are loaded; each gives its
documented error code and the field or line that is wrong, and no further work happens.

**Acceptance Scenarios**:

1. **Given** a synthetic hash record with an upper-case or 63-digit hash, one space instead of two, a path outside
   `briefs/`, `sidecars/` or `songs/`, a path with `..` or `/` after the folder, a duplicate path, a missing `set` line, a
   CR byte or no final newline, **When** it is loaded, **Then** it is refused with `corpus.holdout_record` and the line
   number (or the record-level reason), and no file is hashed.
2. **Given** a resource URI with a malformed session or project id, extra path segments, a query string or a trailing
   slash, **When** it is read, **Then** the result is "resource not found" before any session lookup.
3. **Given** prompt arguments with a malformed `session_id`, `project_id` or `candidate_id`, **When** the prompt is
   requested, **Then** the argument error names that argument and no prompt text is built.
4. **Given** a well-formed record, URI or argument set, **When** loaded, **Then** the outcome is exactly as today.

---

### User Story 3 - Prompt minimization is checked without regular expressions (Priority: P2)

Before a role sends a prompt, the minimization check refuses path-like text (drive letters, UNC, home paths, file URLs)
and secret-like text (`sk-` keys, credential words). The check must give the same answers as today without regular
expressions.

**Why this priority**: removes three of the remaining regular expressions on the provider path (R8F10 audit).

**Independent Test**: the old check (kept in the test as an oracle) and the new one run over a hand table of positive
and negative texts, including boundary and adversarial cases; the answers are identical.

**Acceptance Scenarios**:

1. **Given** each case of the table (`C:\x`, `c:/x`, `1:/x`, `sk-` and 8 key characters at the start, after a space, after
   a letter, `API-KEY`, `secret_key`, `Bearer` and a tab, `passwd`, `private key`, a clean musical prompt), **When** both
   checks run, **Then** the returned reason is the same, including the lower-cased credential word.
2. **Given** a 1 MB repeated adversarial text (`sk-` repeated, `a:` repeated, `passw` repeated), **When** checked, **Then**
   it finishes in under 1 second.

---

### User Story 4 - Retained regular expressions are listed with their bounds (Priority: P2)

A reviewer needs every regular expression that stays in the four files of this feature to be genuinely simpler than its
replacement, bounded in input length, and reviewed. A new unbounded or unreviewed pattern must be flagged.

**Why this priority**: R8F10-AC06.

**Independent Test**: the regex census (MG-1006) runs with the reviewed purpose table; each retained pattern has a row
with its purpose, input bound and reviewer; a planted unreviewed pattern in a self-test makes the reviewed-files check
fail.

**Acceptance Scenarios**:

1. **Given** the JSON-schema `pattern` keyword in MGL schema validation (patterns come from schema data, so they stay),
   **When** a schema pattern is longer than 256 characters, contains a back-reference, or has a repeated group whose content is all
   repeated atoms (`(a+)+`, `(a*b+)*`), **Then** validation reports `mgl.jsonschema.unsupported` and does not run it; **When** a
   value longer than 4,096 characters is checked against a pattern, **Then** validation reports
   `mgl.jsonschema.pattern_bound` and does not run it.
2. **Given** the patterns of every schema shipped in `resources/`, **When** the bound checks run, **Then** all are
   accepted and validation results are unchanged.
3. **Given** the census with `--reviewed-files` naming the four files, **When** a pattern in them has no purpose row,
   **Then** the census fails and names the file, line and digest; with every retained pattern listed it passes.

### Edge Cases

- Ids with embedded NUL, CR or LF; ids of the right length made of `g`..`z`.
- The prompt-minimization text with invalid UTF-8 bytes (unchanged answer; the checks are byte-based as today).
- A schema pattern exactly 256 characters long (accepted) and a value of exactly 4,096 characters (checked).
- The thread-local compiled-pattern cache holds at most 64 patterns; the oldest is dropped (no unbounded growth).
- The holdout record parser is tested only with synthetic temporary records; no holdout data is read, listed or opened.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A Qt-free simple-id module MUST provide checks for: prefixed hex ids (prefix plus an exact count of
  lower-case hex digits), lower-case hex digests of an exact length, and numbered ids (prefix plus a decimal number with
  a minimum and maximum digit count, value within 64 bits), all ASCII only, whole-string, without regular expressions.
- **FR-002**: A refused id MUST give the code `id.malformed` and a reason that names the failing part (empty, prefix, digit count, character at a
  byte offset, range).
- **FR-003**: `MG-` ids MUST accept 3 to 18 digits (no leading zero beyond 3 digits) and `E` ids exactly two or three digits; a leading `+`, `-`,
  space, non-ASCII digit or trailing character MUST be refused.
- **FR-004**: The MCP resource reader and prompt-argument checks MUST use the simple-id checks; outcomes for well-formed
  and malformed input MUST stay as today (same error codes and messages).
- **FR-005**: The corpus holdout record parser MUST parse each line with explicit field checks (64 lower-case hex, two
  spaces, an allowed folder, one file name of `[A-Za-z0-9._-]`), keep every existing refusal and message, and refuse the
  whole record on any malformed line (no partial registry). It MUST additionally refuse the file names `.` and `..`
  (today's pattern accepts them; this is the only stricter outcome, and no shipped record uses them).
- **FR-006**: The prompt-minimization check MUST return the same result as today for every input, using explicit scans.
- **FR-007**: MGL JSON-schema patterns MUST be bounded: pattern length at most 256, no back-reference (`\1`..`\9`,
  `\k<`), no a repeated group whose content is all repeated atoms (a group followed by `*`, `+` or `{n,}` in which every top-level atom, outside character classes and escapes, itself carries `*`, `+`, `?` or `{`; for example `(a+)+`, `(a*b+)*`, `(.*)*`; `(,[0-9]+)*` is accepted because `,` is required) (refused as `mgl.jsonschema.unsupported`), checked values at most 4,096 bytes
  (`mgl.jsonschema.pattern_bound`), and the compiled-pattern cache at most 64 entries.
- **FR-008**: The regex census MUST support a reviewed-files option that fails when a pattern in a named file has no
  purpose row; the census governance test MUST use it for the four files of this feature, and the purpose table MUST
  list each retained pattern with purpose, bound and reviewer.
- **FR-009**: The test of the holdout parser MUST use synthetic records written to a temporary folder only.

### Key Entities

- **Simple id grammar**: prefix, digit class (hex lower-case or decimal), digit count bounds, value range.
- **Retained pattern row**: file, digest, purpose (with input bound), reviewer.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the hand id table (at least 30 rows covering MG-999, MG-1000, E02 and every refusal kind of User
  Story 1) gives the expected outcome.
- **SC-002**: Every malformed-registration case of User Story 2 (at least 14) is refused with the expected code before any
  further work; every well-formed case keeps today's outcome.
- **SC-003**: The prompt-minimization table (at least 25 cases) gives identical answers from the old and the new check;
  each adversarial 1 MB input finishes in under 1 second.
- **SC-004**: After this feature, `role.cpp`, `resources.cpp` and `corpus_holdout.cpp` hold no regular expression, and the
  only pattern in `schema.cpp` is the bounded, reviewed schema `pattern` keyword.
- **SC-005**: The existing MCP, orchestration, MGL schema and corpus tests pass with unchanged expected outputs.

## Assumptions

- "Registration" for this feature means the typed records parsed in its four files; the experiment registration of
  `experiments.md` is replaced by MG-1042 (F46) and is out of scope here.
- The simple-id module lives in core (`include/midigenesis/core/`), so MG-1042 and the tools can use it.
- The 4,096-byte bound is far above every id-like value the shipped schemas match (at most 70 characters).
- The schema pattern check keeps the ECMAScript engine for data-supplied patterns; replacing it with a custom matcher is
  not simpler and is not in scope (AC06 retained pattern).
