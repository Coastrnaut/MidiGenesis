# Feature Specification: Boundary secret scanner replacing regex redaction

**Feature Branch**: `round8/mg-1031-1032-scanner` (group G7; spec folder `specs/1031-mg-1031-boundary-secret-scanner-replacing-regex`)

**Created**: 2026-12-09

**Status**: Draft

**Input**: MG-1031 (Round 8, handle F10-a, group G7, wave 2, start PRE: branch only, merge after X06). Master plan
`round8-master-plan.md` section R8F10 (bounded parsers and privacy) and acceptance R8F10-AC02 (long redaction),
R8F10-AC03 (Unicode) and R8F10-AC05 (boundary scanner). Predecessors: MG-1006 (regex census), MG-1024 (one UTF-8
validator in core), MG-1029 (moves of `src/ai` into `src/ai/{provider,consent,keys}`). Files: `src/ai/privacy.cpp`,
`src/ai/secret_scan.*` (new), the redaction calls in `src/ai/claude_connect.cpp`, `src/ai/audit.cpp` and the
credential code (`src/qt/credentials.cpp`).

## Clarifications

### Session 2026-12-09

Autonomous run: each answer is a documented reversible default (no blocking questions).

- Q: Is the time limit of SC-001 asserted in every build type? → A: Only in optimised builds (the Release and RelWithDebInfo
  presets); every build prints the measured times to stderr, and a Debug build asserts only that the run ends (the CTest
  timeout).
- Q: Does the retired regular-expression oracle run on the long inputs too? → A: No. The oracle runs on the short parity
  corpus only (each case at most 4 KiB, where the old engine is fast on every platform); long inputs are checked for
  leakage of the planted values and for time.
- Q: In what order do the listed secrets, the long-run rule and the pattern passes run? → A: Listed and session secrets
  first, then the long-run rule (FR-003), then the pattern passes in today's order, then personal terms. A long run counts
  as one secret, as today.
- Q: Do the Unicode rules (FR-006, FR-007) also apply to the key-masking profile? → A: Yes. Both profiles share the token
  scanners, so a key split by a zero-width character or a Bearer token after a Unicode space is masked in error messages
  and credential details too.
- Q: Where is the difference report written? → A: To the test's output folder under the build tree
  (`<build>/mg1031_parity/differences.tsv`), never into the source tree; the reviewed expected-difference list is a
  checked-in table in the test fixtures (`tests/fixtures/privacy/mg1031-expected-differences.tsv`).

### Session 2026-12-20

Residuals of the full review in the ledger acceptance (RR15-0005, CX012-0163, R-IDEA-0045, R-IDEA-11935). Lead-brief
defaults (reversible), each recorded here with its disposition.

- Q: Does each redaction path mask the fake values, and do the adversarial 1 MB inputs finish in bound? → A: Yes; this is
  the acceptance (not identical text, since FR-010 gives the two profiles different masking). Covered by
  `core.redaction_parity` (hand cases and the mask profiles of `redactKey`/`redactSecrets`) and `core.secret_scan_adversarial`
  (SC-004). No new work.
- Q: Is the redaction the same on the desktop consent preview, the Claude Code CLI route preview and the record path?
  → A: It was not tested; FR-015 and SC-007 add one test. The three surfaces hold the same free-text redaction of the same
  text under the same policy, the audit record keeps it, and the key-masking surfaces (connection status, credential
  error detail) leave none of the planted fake values. Fake values only; no program is started and nothing is sent.
- Q: The time bound is asserted only in optimised builds; is the Debug run within the CTest timeout asserted? → A: The
  2026-12-09 answer stands. No CI job or gate runs tests in a Debug build (Debug is compile-only), so there is no Debug
  runtime to bound; a Debug run still ends at the CTest timeout.
- Q: Are "versioned output kept away from registered study templates" and "shared error utilities kept separate" part
  of this feature? → A: No. MG-1031 writes no versioned output and adds no error utility (the error registry is MG-1023's);
  both are out of scope here and named so the residual is closed by narrowing.

## User Scenarios & Testing *(mandatory)*

The users are people who connect MidiGenesis to Claude or a local model: everything sent to a provider, written to an
audit record or shown in an error passes through redaction first. Secondary users are reviewers who must be able to
trust that redaction never lets a credential, e-mail address or private path through, whatever the input.

### User Story 1 - Long input is redacted quickly and safely (Priority: P1)

A person pastes a long text (a tool result, a large prompt, a log) into a request. Today the redaction runs about ten
regular-expression passes over it; on Windows the regular-expression engine takes minutes on 200,000 characters (the
CI runners needed 150 s for one case of `core.redaction_long_input`, and a 1.2 million character case had to be skipped
on Windows), and on Linux and macOS a long text is withheld as a whole once it passes about one million characters.

**Why this priority**: R8F10-AC02 and W15: redaction sits on every provider request; a slow or failed redaction
either stalls the request or withholds the whole text.

**Independent Test**: a synthetic text of more than one megabyte with planted fake credentials, an e-mail address and
a private path at the beginning, the middle and the end is redacted on the Release build; the time is measured and the
output is checked for every planted value.

**Acceptance Scenarios**:

1. **Given** a synthetic 1.2 MB text with a fake `sk-ant-` key at the start, a fake bearer token in the middle and a
   fake JSON password field and an e-mail address at the end, **When** it is redacted, **Then** none of the planted
   values survives, each is replaced by its placeholder, and the redaction finishes within the time limit of SC-001
   on every platform, Windows included.
2. **Given** a text longer than the redaction size limit (FR-009), **When** it is redacted, **Then** the output is the
   withheld placeholder (`[text withheld: it could not be checked for private data]`) and never any part of the input.
3. **Given** a 50,000-character unbroken run before an e-mail address, **When** it is redacted on a secondary thread,
   **Then** the run is replaced by `[long token]`, the address by `[email]`, and nothing crashes.

---

### User Story 2 - Redaction is never weaker than before (Priority: P1)

A reviewer needs proof that replacing the regular expressions did not open a leak. Every input the old redaction
redacted must still be redacted.

**Why this priority**: the security rule of this feature: the scanner must not weaken redaction (CLAUDE.md offline and
credential rules).

**Independent Test**: a parity corpus of planted fake secrets runs through the retired regular-expression redaction
(kept only inside the test as an oracle) and through the new redaction; for every case, every character the old
redaction replaced is also replaced by the new one, and every difference between the two outputs is written to a
difference report and matched against a reviewed list of expected differences.

**Acceptance Scenarios**:

1. **Given** each parity case (API-key shapes of every supported family, bearer tokens, `x-api-key`/`api_key` forms, keys
   in JSON fields, e-mail addresses, file URLs, UNC, drive-letter, home and other absolute Unix paths, placeholders
   already present, adjacent punctuation and repeated delimiters), **When** both redactions run, **Then** no input
   character the old one replaced survives in the new output.
2. **Given** a case where the outputs differ, **When** the parity test runs, **Then** the difference is listed in the
   difference report with the case id, both outputs and its reviewed reason; an unlisted difference fails the test.
3. **Given** the existing privacy, context-minimization, tool-result redaction, provider and key-account tests,
   **When** they run, **Then** they pass unchanged (their expected strings are not edited).

---

### User Story 3 - Unicode and escaped forms are covered (Priority: P2)

A credential can reach redaction in a form the ASCII rules miss: a zero-width character inserted into a key, a
non-breaking or other Unicode space after `Bearer`, a full-width colon or equals sign after `api_key`, a JSON field
name written with `\u` escapes, a quoted `api_key="..."` value, or a JSON credential value cut off before its closing
quote. Text that is not about credentials (paths with accented names, music text in any script) must keep its intended
safe output.

**Why this priority**: R8F10-AC03; the old rules leak several of these forms.

**Independent Test**: independent expected fixtures, written by hand, for every form above plus safe Unicode text;
each is compared with the redaction output exactly.

**Acceptance Scenarios**:

1. **Given** a fake key `sk-ant-` followed by characters with a zero-width space (U+200B), zero-width joiner (U+200D),
   word joiner (U+2060), byte order mark (U+FEFF) or soft hyphen (U+00AD) inside it, **When** redacted, **Then** the
   whole key, both sides of the invisible character, is replaced.
2. **Given** `Bearer` followed by a no-break space (U+00A0), an en/em space (U+2002..U+200A), a narrow no-break space
   (U+202F) or an ideographic space (U+3000) and a token, **When** redacted, **Then** the token is replaced.
3. **Given** `api_key` followed by a full-width colon (U+FF1A) or full-width equals sign (U+FF1D) and a value, or by
   `=` and a quoted value, **When** redacted, **Then** the value is replaced.
4. **Given** a JSON field whose credential name is written with escapes (for example `"api_key"` or
   `"password"`), **When** redacted, **Then** its string value becomes `"[secret]"` and the JSON stays valid.
5. **Given** a credential JSON field whose string value has no closing quote, **When** redacted, **Then** everything
   from the opening quote to the end of the text is replaced (the ambiguous form is withheld, not passed through).
6. **Given** a path or sentence with accented letters, CJK text, emoji or Unicode punctuation and no credential,
   **When** redacted, **Then** the output equals the hand-written expected output (paths still become `[path]`, music
   text is unchanged).

---

### User Story 4 - One scanner for every redaction call (Priority: P2)

The key-masking redaction of the Claude connection flow (error messages and the pinned model id), the audit record and
the credential store's error details each have their own small rule set today (string search in the connection code,
`QRegularExpression` in the credential code). A reviewer needs one place that defines what a key-like token is.

**Why this priority**: R8F10-AC05 and the F10 file list; three copies of the rules drift apart.

**Independent Test**: the connection-flow and credential-store tests run unchanged; boundary cases (token at the start
and the end of the text, next to punctuation, repeated delimiters) give the expected output from one golden table that
covers both masking profiles.

**Acceptance Scenarios**:

1. **Given** a fake key token at the start, at the end, between punctuation (`(`, `)`, `,`, `;`, `"`, `'`, `}`) or after
   repeated delimiters (`::`, `==`, several spaces), **When** each profile redacts it, **Then** the complete token is
   replaced and the surrounding characters are kept.
2. **Given** a word that only contains a prefix-like substring (for example `task-antenna`, `sk-antique` shorter than
   the minimum token length, `bearer` with no token after it, `Bearerx`), **When** redacted, **Then** it is unchanged:
   the scanner validates a complete token, not a substring.
3. **Given** an adversarial repeated input (`sk-ant-` repeated 200,000 times, `Bearer ` repeated, `"password":` repeated,
   `@` and `.` repeated, `a@` repeated), **When** redacted, **Then** the time stays within SC-001 (no pathological
   backtracking or quadratic rescans).

### Edge Cases

- Empty text, a text of only placeholders (`[secret]`, `[email]`, `[path]`, `[long token]`, `[REDACTED]`) and a text that
  already contains `"[secret]"` as a JSON value: unchanged, no count added.
- A listed secret or a registered session secret that overlaps a key-like token: replaced once; counts as one secret.
- Invalid UTF-8 bytes inside or next to a token: treated as token characters (so they are replaced with the token), never
  as separators that would cut a token short.
- A key-like token longer than the long-run limit: replaced (by `[long token]` or `[secret]`), never kept.
- CRLF and tab separators, NUL bytes inside the text.
- A text exactly at the size limit is redacted; one byte over is withheld.
- Several threads redacting at once (the session-secret list is shared).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Redaction of free text (`redactText`) MUST replace the same classes of private data as today, in the same
  order and with the same placeholders: listed and session secrets, JSON credential fields, `sk-ant-` keys, third-party
  key formats (`sk-`, `gh[pousr]_`, `AKIA`, `xox[abprs]-`), bearer tokens, `api_key`/`x-api-key` forms (`[secret]`),
  e-mail addresses (`[email]`), file URLs, UNC, drive-letter, home/system and other multi-segment absolute Unix paths
  (`[path]`), then personal terms (`[personal]`).
- **FR-002**: Every pattern pass MUST be a single left-to-right scan whose work is linear in the input length, with no
  recursion and no backtracking, so that the time and the stack used do not depend on the shape of the input.
- **FR-003**: After the listed and session secrets, unbroken runs longer than 256 characters (the separators of today's rule: whitespace, `"`, `'`, `<`, `>`,
  `|`, `,`, `;`) MUST be replaced by `[long token]` on every platform before the pattern passes, as Linux and macOS
  already do (on Windows this was only done after an engine failure). This keeps unknown long secret shapes out.
- **FR-004**: For every input of the parity corpus, every character replaced by the retired redaction MUST also be
  replaced by the new redaction (the new output keeps no input character the old one removed); differences MUST be
  reported per case and matched against a reviewed expected-difference list.
- **FR-005**: Key tokens MUST be matched as complete tokens: a token family's prefix inside a longer word does not
  start a token where today's rule needs a boundary, a token shorter than its family minimum is not replaced, and the
  whole token up to its family's end characters is replaced.
- **FR-006**: The invisible format characters U+00AD, U+200B..U+200D, U+2060 and U+FEFF inside or directly after a key
  token MUST be treated as part of the token, so the token is replaced on both sides.
- **FR-007**: The Unicode spaces U+00A0, U+1680, U+2000..U+200A, U+202F, U+205F and U+3000 MUST count as whitespace
  between `Bearer` and its token and around the `api_key` separator; the full-width colon U+FF1A and full-width equals
  U+FF1D MUST count as `api_key` separators; a quoted `api_key` value (single or double quotes) MUST be replaced.
- **FR-008**: JSON credential field names MUST be compared after decoding JSON string escapes (`\uXXXX`, `\_` is not a
  JSON escape and stays literal); a credential string value without a closing quote MUST be replaced to the end of the
  text.
- **FR-009**: Text longer than the redaction size limit (8 MiB, 8,388,608 bytes) MUST be withheld as a whole with the
  withheld placeholder, and the report MUST count one secret, as the old withheld path does. Redaction MUST never throw.
- **FR-010**: The key-masking used by the Claude connection flow (`redactKey`) and by the credential store's error
  details (`redactSecrets`) MUST use the same scanner with a masking profile that replaces at least what each replaces
  today (the given key, registered session secrets, `sk-ant-` tokens of any length, the token after `Bearer`, the value
  after `x-api-key :`/`=`), keeping the `[REDACTED]` marker and the kept prefixes (`Bearer `, `x-api-key: `).
- **FR-011**: The audit record (`redactedRequestText`, `scrubId`, `redactTelemetryValue`) MUST keep calling the
  free-text redaction; its output is checked by the existing audit and telemetry tests.
- **FR-012**: The redaction report counts (`secrets`, `emails`, `paths`, `personal`) MUST stay as today for inputs with
  no long run and no new Unicode or escaped form; where FR-003, FR-006..FR-008 replace more, the counts rise.
- **FR-013**: The core redaction MUST stay Qt-free and network-free; the credential code may call it from the Qt layer.
- **FR-014**: The retired regular expressions MUST be removed from product code (`privacy.cpp`, `credentials.cpp`); they
  may live only in the parity test as its oracle.
- **FR-015**: One test MUST give one text with planted fake values (an API-key-like token, an e-mail address, a
  user path and the computer name) to the desktop consent preview, the Claude Code CLI route preview and the free-text
  redaction under the same policy, and show that the preview body and the CLI route's outbound user text both hold the
  free-text redaction's output, that the bounded record text equals it, and that no planted value survives on any of
  them or on the key-masking surfaces (`redactKey`, `redactSecrets`).

### Key Entities

- **Scanner profile**: which token families run, their minimum lengths, end characters and placeholders (free-text
  profile for `redactText`; key-masking profile for `redactKey`/`redactSecrets`).
- **Parity case**: id, input, family, old output, new output, reviewed difference reason (or none).
- **Difference report**: one row per case whose outputs differ, with the reason; written by the parity test.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: A 1.2 MB synthetic text with planted fake values at start, middle and end is redacted in under 2 seconds
  on the Windows Release build (asserted in optimised builds; times printed in every build) and every planted value is
  replaced; `core.redaction_long_input` runs all its cases on
  Windows (none skipped) in under 30 seconds in total.
- **SC-002**: 100% of the parity corpus cases show no surviving old-redacted character; 100% of output differences are
  in the reviewed expected-difference list.
- **SC-003**: Every Unicode and escaped form of User Story 3 (at least 20 hand fixtures) is redacted as its expected
  fixture says.
- **SC-004**: The adversarial repeated inputs of User Story 4 (at least 6, each at least 1 MB) each finish in under
  2 seconds.
- **SC-005**: The existing redaction-related tests (privacy, context minimization, tool-result redaction, provider,
  key accounts, connection flow, credentials) pass with unchanged expected outputs. (No existing test asserts that a run
  over 256 characters is kept: `test_context_minimization` and `core.redaction_long_input` already accept `[long token]`,
  so FR-003 needs no expected-string edit.)
- **SC-006**: The regex census shows no regular expression left in `privacy.cpp` and `credentials.cpp`.
- **SC-007**: The cross-surface case of FR-015 passes: 3 surfaces equal to the free-text redaction, 0 planted values
  surviving on 5 surfaces.

## Assumptions

- Values in every test are fake and built in the test (split literals so that the source holds no key-shaped literal);
  no real key and no key file is read.
- The 8 MiB limit is far above the per-turn caps (`maxTurnChars`) applied after redaction; it bounds memory and time.
- MG-1029 only moves the files (`git mv` into `src/ai/consent` and `src/ai/provider`); the new scanner files go beside
  `privacy.cpp` wherever it lives when implement starts.
- MG-1024's UTF-8 validator is used only to describe invalid bytes in tests; the scanner itself treats bytes, so invalid
  UTF-8 never shortens a token.
- No change to MCP, CLI or Studio behaviour other than outputs that are redacted more.
- Limitation (recorded, not handled): full-width or other confusable Latin letters inside key prefixes (for example a
  full-width `ｓｋ-ant-`) and Unicode normalisation (NFKC) are out of scope; such text is redacted only by the long-run
  rule or the listed/session secrets.
