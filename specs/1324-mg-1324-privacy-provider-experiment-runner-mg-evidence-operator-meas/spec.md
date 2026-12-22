# Feature Specification: Leak scan of a run record before it leaves the private results repo (MG-1324)

**Feature Branch**: `feat/spec-ahead-1` (spec directory `1324-mg-1324-privacy-provider-experiment-runner-mg-evidence-operator-meas`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-1324 (CAP-0038, unit R-IDEA-11702), experiment runner (mg_evidence), actor operator, capability measure,
class privacy-provider-consent-spend; started under owner decisions 311 and 323. AC-1: scan a record before it leaves
the private repo: no keys, request ids, absolute paths or personal strings remain. Test
`backlog.cap_0038.ac01_scan_record_before_leaving_private_r`; planted fault: scanning only for API key patterns.

## Clarifications

### Session 2026-12-22

Autonomous run (spec-ahead agent): documented reversible defaults under the owner's standing authorization, not owner
approvals.

- Q: Can the operator mark a hit as a known false positive and pass anyway? → A: No; there is no allow-list in this
  feature. A false positive is removed from the record (or the rule is changed under a later id), so a pass always means
  0 hits.
- Q: Are zip bundles inside a run folder scanned entry by entry? → A: Yes; every entry of a stored zip (the runner's own
  bundle format) is scanned and reported as `<zip>!<entry>:<line>: <kind>`; an entry using any compression method
  other than stored, or any other compressed archive, is an input error (exit 7), never skipped.
- Q: What happens with a `.git` folder inside the scanned folder? → A: The scan refuses with an input error (exit 7):
  it scans records, not repositories, and a repository's metadata would otherwise be either skipped or flagged noisily.
- Q: Is the machine's own name treated as personal? → A: Yes; the computer name from the operating system is matched like
  the account name (whole word, case-insensitive, at least 3 characters).
- Q: Does the scan read the git user name or e-mail of the machine? → A: No; that would need another program or a
  credential-adjacent file. Any e-mail is already a hit; the operator adds other names to the personal list.

## Operator boundary

Moving a record out of the private results repository (MidiGenesis-out) into the public repository is an **operator
action**: the owner or the lead decides what to copy and runs the scan on the real record. No agent copies, opens or
scans real run folders of MidiGenesis-out, and no agent publishes anything. This feature delivers only the agent-doable
part: the scan command, its report format, and tests on planted records. The scan itself reads local files only; it
never contacts a provider or any network host.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A clean record passes, a leaking record is stopped (Priority: P1)

Before copying a run record (one file or a run folder) from the private results repository into the public one, the
operator runs one scan over it. The scan looks for four kinds of leak: secret-like keys or tokens, provider request ids,
absolute paths of the operator's machine, and personal strings (the operator's account name, e-mail addresses and any
string on the operator's own personal list). A clean record passes; any hit stops the move and names where it is.

**Why this priority**: AC-1; a record published with a request id, a path holding the account name or a personal
e-mail cannot be taken back.

**Independent Test**: a planted run folder with one leak of each kind (and one clean file) is scanned; every leak is
reported with its file, line and kind, the clean file is not reported, and the planted fault "scan only for API keys"
makes the test fail because three of the four leaks are missed.

**Acceptance Scenarios**:

1. **Given** a record with no key, request id, absolute path or personal string, **When** the operator scans it,
   **Then** the scan passes, reports the number of files checked and 0 hits.
2. **Given** a record containing a key-like string, **When** it is scanned, **Then** the scan fails and reports
   `<file>:<line>: key`.
3. **Given** a record containing a provider request id (for example `req_` followed by an id, or a `request-id`
   header value), **When** it is scanned, **Then** it fails with `<file>:<line>: request_id`.
4. **Given** a record containing an absolute path (a drive path such as `C:\Users\...` or `C:/GIT/...`, a UNC path, or a
   home path such as `/home/<name>` or `/Users/<name>`), **When** it is scanned, **Then** it fails with
   `<file>:<line>: absolute_path`.
5. **Given** a record containing the operator's account name, an e-mail address, or a string from the personal list
   file, **When** it is scanned, **Then** it fails with `<file>:<line>: personal`.
6. **Given** any hit, **When** the report is printed, **Then** the matched text itself never appears in the report
   (only file, line and kind), so the report can be shared safely.

---

### User Story 2 - The scan cannot pass by seeing less (Priority: P1)

A scan that silently skips files would pass a leaking record. Every regular file under the scanned folder is read
(including JSON, JSONL, Markdown, logs and text inside other formats as raw bytes); a file that cannot be read stops the
scan as an error, never counts as clean.

**Why this priority**: an unreadable or skipped file is the same as an unscanned leak.

**Independent Test**: a planted folder with an unreadable entry and a nested subfolder holding a leak; the scan reports
the nested leak and refuses on the unreadable entry.

**Acceptance Scenarios**:

1. **Given** a leak in a nested subfolder, **When** the parent folder is scanned, **Then** the leak is reported.
2. **Given** an entry that cannot be read, **When** the folder is scanned, **Then** the scan stops with an input error
   naming the entry, and it is not reported as passing.
3. **Given** an empty folder, **When** it is scanned, **Then** the scan refuses (nothing to check is not a pass).

### Edge Cases

- A 40- or 64-character lower-case hex digest (a SHA-1 or SHA-256 hash) is not a key; records are full of hashes.
- Relative paths (`out/experiments/E-12/run-3/song.mid`) are allowed; only absolute paths are hits.
- A URL (`https://api.anthropic.com/v1/messages`) is not an absolute path; only file-system paths are.
- The account name is matched as a whole word, case-insensitive, and only when it is at least 3 characters long, so a
  short account name does not flag ordinary words; a shorter name is not checked and the summary says `account name:
  short` (the same for the computer name).
- The personal list file holds one string per line; blank lines and lines starting with `#` are ignored; it is never
  written into the report or the record.
- A personal-list file that is missing when named is an input error, not an empty list.
- Binary files (MIDI, audio) are scanned as bytes for the same patterns; no hit in a binary is ignored.
- Several hits on one line are each reported (one line per kind).
- A stored zip is scanned entry by entry (`<zip>!<entry>:<line>: <kind>`); a compressed entry or archive is an input
  error.
- A `.git` folder under the scanned path is an input error.
- There is no allow-list: a pass always means 0 hits.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The experiment runner MUST offer one read-only scan command that takes a record file or a run folder and
  checks every regular file under it for the four leak kinds: `key`, `request_id`, `absolute_path`, `personal`.
- **FR-002**: The `key` kind MUST use the existing secret-like rule of the runner's command-line guard (same patterns,
  same hex-digest exception), applied to file text. Its option-name form becomes: a field or `name=`/`name:` whose name ends in key, token,
  password or secret, followed by a string value of at least 8 characters that is not a 40- or 64-character lower-case
  hex digest; booleans, numbers, null, empty strings and digests are not hits.
- **FR-003**: The `request_id` kind MUST match provider request ids: `req_` followed by at least 16 letters or digits,
  `msg_` followed by at least 16 letters or digits, and the value of a `request-id`, `x-request-id` or `request_id`
  field or header.
- **FR-004**: The `absolute_path` kind MUST match Windows drive paths (a letter, a colon and `\` or `/`), UNC paths
  (`\\host\share`), and POSIX home or root paths beginning `/home/`, `/Users/`, `/root/`, `/mnt/<letter>/` or
  `/c/`..`/z/` followed by a further path part; URLs and relative paths MUST NOT match.
- **FR-005**: The `personal` kind MUST match the operator's account name and the computer name (both from the operating
  system, whole word, case-insensitive, at least 3 characters), any e-mail address, and every entry of an optional personal list file named
  on the command line.
- **FR-006**: Each hit MUST be reported as one line `<relative file>:<line>: <kind>`; the matched text, the account
  and computer names and the personal list entries MUST NOT appear in any output.
- **FR-007**: The command MUST exit 0 with a summary line (`files` checked, `0 hits`) only when every file was read and
  no hit was found; it MUST exit 5 when any hit is found, 2 on a usage error, and 7 when an input (the record, an entry
  under it, or the personal list file) is missing or unreadable, or when the folder holds no regular file.
- **FR-008**: The command MUST NOT write, move, copy or change any file, MUST NOT run any other program, and MUST NOT open
  any network connection.
- **FR-010**: The command MUST scan every entry of a stored zip under the record and MUST refuse (exit 7) a compressed
  archive or entry and a `.git` folder; it MUST NOT offer any way to suppress a hit.
- **FR-009**: A `--json` option MUST print the same result as one JSON object (schema `mg.evidence.record_scan/1`:
  files, hits by kind, and a list of {file, line, kind}) with no matched text.

### Key Entities

- **Record**: a file or a run folder of the private results repository that the operator wants to copy out.
- **Hit**: one leak found: relative file, line number, kind. Never the matched text.
- **Personal list**: a local file of the operator's own strings (names, hostnames) to treat as personal; never copied.
- **Scan report**: the text or JSON result; safe to share because it holds no matched text.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the planted record with one leak of each kind, 4 of 4 kinds are reported and the clean file gives 0
  hits.
- **SC-002**: The planted fault "scan only for API key patterns" is caught: the AC-1 test fails against it (3 of 4 leaks
  missed).
- **SC-003**: 0 matched strings appear in the text or JSON report of any test case.
- **SC-004**: 0 files are written or changed by a scan (the planted folder's file hashes are identical before and after).
- **SC-005**: A run folder of 1,000 small files is scanned in under 10 seconds on the development machine.

## Assumptions

- The operator copies records by hand (or with their own commands); this feature does not automate the copy.
- The secret-like rule of `mg_evidence`'s command-line guard (MG-737/MG-908) is the agreed definition of a key.
- The account name comes from the operating system user name; on a machine where it cannot be read, the scan still
  runs the other checks and says so in its summary (`account name: unavailable`).
- Hashes, run ids, cell ids and relative paths are expected in records and are not leaks.
- Real records of MidiGenesis-out are never used by agents or tests; tests use planted folders only.
