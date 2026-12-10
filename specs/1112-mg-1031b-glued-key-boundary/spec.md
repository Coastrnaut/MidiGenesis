# Feature Specification: Glued key tokens in free-text redaction (MG-1031 follow-up)

**Feature Branch**: `round8/mg-1079b-followups` (spec folder `specs/1112-mg-1031b-glued-key-boundary`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: MG-1031b, allotted by the lead under cycle-time rule 7 (lead decision 2026-12-10, reversible): a follow-up of
MG-1031 (`specs/1031-mg-1031-boundary-secret-scanner-replacing-regex`, FR-005 complete tokens). The free-text redaction
misses a key glued to a word prefix, for example `req-ghp_` followed by 20 or more letters and digits, because a
third-party key token starts only after a character that cannot be part of a key, and `-` and `_` can. Predecessor:
MG-1031.

## Clarifications

### Session 2026-12-10

Autonomous run: each answer is the recommended option, recorded as a reversible lead-default decision.

- Q: May a GitHub, AWS or Slack key start directly after a letter or digit, not only after `-` or `_`? → A: Yes. Their
  start texts are distinctive; the repository search before the change found 0 tracked lines with such a glued form
  (`git grep -P '[A-Za-z0-9_-](gh[pousr]_[A-Za-z0-9]{20}|AKIA[0-9A-Z]{16}|xox[abprs]-[A-Za-z0-9-]{10})'`).
- Q: May a generic `sk-` key start directly after a letter or digit? → A: No. The same search found 28 tracked lines in 17
  files (words such as `task-and-proposal-command`); after `-` or `_` it found 0, so only those two prefixes are added.
- Q: In which stage does the glued rule run? → A: In the second (MG-1031) stage only, after the boundary pass, so the
  first stage stays equal to the retired passes and `core.redaction_parity` measures only real additions.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A key glued to a prefix is still redacted (Priority: P1)

Text that reaches a record, a log or a provider may hold a key that a person or a tool glued to another word, such as
`req-ghp_...`, `token_AKIA...`, `id-xoxb-...` or `x_sk-...`. The redaction replaces the key and keeps the prefix, as it
already does for a key after a space or punctuation.

**Why this priority**: a missed key is a credential leak (constitution VII, privacy); MG-1031's own boundary table did not
cover glued prefixes.

**Independent Test**: planted, obviously fake keys glued to prefixes go through the free-text redaction; each key is
replaced, the prefix is kept, and the secret count rises by one per key.

**Acceptance Scenarios**:

1. **Given** `req-ghp_` followed by 20 fake letters and digits, **When** redacted, **Then** the output is
   `req-[secret]` and one secret is counted.
2. **Given** a GitHub (`gho_`, `ghu_`, `ghs_`, `ghr_`), AWS (`AKIA` + 16) or Slack (`xoxa-`, `xoxb-`, `xoxp-`, `xoxr-`,
   `xoxs-`) fake key glued directly after a letter, digit, `-` or `_`, **When** redacted, **Then** the key is replaced
   and the prefix kept.
3. **Given** a generic `sk-` fake key of at least 20 characters glued after `-` or `_` (for example `x_sk-...`),
   **When** redacted, **Then** it is replaced and the prefix kept.
4. **Given** a glued key in the middle of a sentence, at the start or at the end of the text, **When** redacted,
   **Then** the surrounding text is unchanged.

---

### User Story 2 - Ordinary words stay readable (Priority: P1)

Words that merely contain a key-family prefix inside a longer word (`task-and-proposal-command`, `risk-full-and-access`)
must not be redacted, so records stay readable and reviewers can trust that a `[secret]` marks a real key.

**Why this priority**: false positives hide evidence in records and reports.

**Independent Test**: the repository's own text is searched for the new glued forms before and after the change; the
counts are recorded and every match is reviewed.

**Acceptance Scenarios**:

1. **Given** `task-and-proposal-command-name` (a generic `sk-` run after a letter), **When** redacted, **Then** it is
   unchanged.
2. **Given** a glued prefix with a key body shorter than the family minimum (19 characters after `ghp_`), **When**
   redacted, **Then** it is unchanged.

---

### User Story 3 - Hostile inputs stay fast (Priority: P2)

An attacker-sized input built from repeated glued prefixes (`_sk-` repeated, `xoxa-` repeated, `aghp_` repeated) is
redacted within MG-1031's time limit (MG-1031 SC-001: under 2 seconds for a 1.2 MB text in optimised builds), never by rescanning the same run again and again.

**Why this priority**: MG-1031 SC-001 (no pathological rescans).

**Independent Test**: the adversarial table of MG-1031 gains the new repeated forms of 1 MiB each.

**Acceptance Scenarios**:

1. **Given** each new 1 MiB repeated input, **When** redacted, **Then** it completes within MG-1031's adversarial limit.

### Edge Cases

- A glued key whose prefix is itself a complete key (for example a generic `sk-` key followed by `-ghp_...`): the first
  key's token already runs through the glued part, so one `[secret]` replaces both and one secret is counted; when the
  first token stops before the glued key, the glued key is replaced separately and counted again. No key byte survives.
- A key glued to a prefix inside a JSON string value or a URL query: replaced; the quotes and the `?name=` text are kept.
- The connection-flow and credential-store masking profiles (MG-1031 FR-010) are unchanged by this feature: they already
  replace `sk-ant-` tokens anywhere and do not handle third-party families.
- Placeholders already in the text (`[secret]`) followed by a glued key: the key is replaced; the placeholder is kept.
- `sk-ant-` keys are already replaced anywhere; unchanged.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The free-text redaction MUST replace a GitHub (`gh` + one of `p o u s r` + `_` + at least 20 letters or
  digits), AWS (`AKIA` + 16 capital letters or digits) or Slack (`xox` + one of `a b p r s` + `-` + at least 10 letters,
  digits or `-`) key wherever it starts, including directly after a letter, digit, `-` or `_`.
- **FR-002**: The free-text redaction MUST replace a generic `sk-` key (at least 20 key characters after `sk-`) that
  starts directly after `-` or `_`, in addition to today's rule (after a non-key character or at the text start). A
  generic `sk-` run directly after a letter or digit MUST stay unchanged (measured false positives, FR-005).
- **FR-003**: The prefix before a glued key MUST be kept unchanged; only the key is replaced by `[secret]`, and each
  replaced key counts as one secret.
- **FR-004**: The first stage of the redaction (the retired passes, MG-1031 FR-004) MUST stay unchanged; the glued rule
  belongs to the second stage, so `core.redaction_parity` keeps its expected-difference list, and every new difference is
  a glued key that the first stage missed (listed per case).
- **FR-005**: False positives MUST be measured on the repository's tracked text with a search for each new glued form,
  before the change, and recorded with every match reviewed (key or not key) in the feature's evidence.
- **FR-006**: The redaction MUST stay linear on adversarial inputs: a failed start inside a run of key characters is not
  rescanned from every later position of the same run.
- **FR-007**: Tests MUST use planted, obviously fake values only (letters such as `FAKE` and repeated digits), never a
  real key, and MUST run offline.

### Key Entities

- **Key family**: GitHub, AWS, Slack, generic `sk-`, Anthropic `sk-ant-` (unchanged); each with its start text, body
  characters and minimum body length (MG-1031 data model).
- **Glued key**: a key whose first character directly follows a key character (letter, digit, `-` or `_`).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the planted glued keys (at least 16 cases over the four families and the prefixes letter, digit,
  `-`, `_`) are replaced with the prefix kept.
- **SC-002**: 0 repository false positives for the forms FR-001 and FR-002 make redacted, recorded with the search used;
  the generic `sk-` after a letter or digit, which stays unredacted, is recorded with its match count.
- **SC-003**: every new 1 MiB adversarial input completes within MG-1031's adversarial limit (MG-1031 SC-001: under 2
  seconds per input in optimised builds).
- **SC-004**: the existing MG-1031 golden, Unicode, adversarial and mask cases and `core.redaction_parity` pass, with
  any new parity difference listed as a glued key.

## Assumptions

- The repository's tracked text is a fair sample of the text the redaction sees (records, logs, docs, test names).
- Masking profiles of MG-1031 FR-010 (connection flow, credential store) are out of scope.
- MG-1031's spec folder is not edited; this follow-up refers to its FR ids.
