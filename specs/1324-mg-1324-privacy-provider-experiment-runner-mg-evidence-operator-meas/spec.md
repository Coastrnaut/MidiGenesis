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

### Session 2026-12-23

After an independent reading found cases in which the scan said "0 hits" about something it had not read. Autonomous run:
documented reversible defaults, not owner approvals. One rule stands over all five: **what the scan could not read
completely is never reported as clean.**

- Q: What happens when one folder, file or part of a record cannot be read? → A: The scan goes on with the rest, names
  that part in the report as "not checked" with a reason, and ends with exit 7, whatever it found elsewhere. The words
  "0 hits" appear only when everything was read.
- Q: Which files count as read completely? → A: Only a closed list: UTF-8 text (with or without a byte order mark),
  UTF-16 text, standard MIDI files, WAV files and stored zips whose entries are themselves on this list. Everything else
  is "not checked": compressed or archive files (`compressed`), text in another or damaged encoding (`encoding`), any
  other format (`format`), links (`link`), and what the system refuses to open or gives only in part (`unreadable`).
- Q: Are the names of files and folders part of the record? → A: Yes, they leave with it. A name that holds a leak is a
  hit on line 0, and the report replaces the name with `[hidden name <n>]`, so the report stays safe to share.
- Q: Which written forms of a leak count? → A: The text as it stands and the text after undoing backslash escapes, `%XX`
  escapes and the basic HTML entities, repeated until nothing changes; a leak in either is a hit.
- Q: Is a path inside a URL a leak? → A: In a web URL (`http`, `https`, `ws`, `wss`) the path belongs to the web site and
  is no hit, unless it holds a drive letter or follows `=` or `:`. Every other URL that names a file (`file:`, editor
  and remote-shell URLs) follows the normal path rules, and `file://` with anything after it is always a hit.

After a second independent reading, which found two ordinary files that still gave "0 hits" (same standing: reversible
defaults, not owner approvals):

- Q: Does a terminal colour code beside or inside a leak hide it? → A: No. A line with such codes is checked as it stands,
  with each code replaced by a space and with each code left out. Codes written as escapes count too, and text struck
  over with backspaces is checked as a terminal shows it.
- Q: Does the length byte in front of a MIDI text hide a leak at its start? → A: No. The text of every MIDI event, each field of a WAV file and the comment of a stored zip are also checked by themselves, without the bytes before and after them.
- Q: Does `_` separate words in file contents, as it does in file names? → A: Yes, the same rule in both places:
  `notes_<account>` is a hit in a log as it is as a file name. The cost is a few more false hits, never a missed one.

After a third independent reading (same standing). The scan stays as it is; these are its limits, said openly:

- Q: Is case ignored in every name? → A: Only for the letters A to Z. An accented letter must be written the same way, in
  the same case; other spellings go on the personal list.
- Q: Which paths count as absolute? → A: The forms FR-004 lists and no others. `/tmp/`, `/var/`, `/Volumes/`, `/etc/` and
  `/opt/` are no hits by themselves; a name of the account or computer inside them is.
- Q: Is a colour code found that has lost its escape character (`[36m/home/<name>`, as in logs copied from a web page)?
  → A: No, it cannot be told from ordinary text in brackets. Scan the original log.
- Q: Can a WAV file with real audio pass? → A: Hardly. Its sound data looks by chance like a drive path about ten times per
  megabyte, so it nearly always gives false hits. That is the safe side.
- Q: What can the operator do about a false hit? → A: Look at the named line, then change or leave out that text in a copy of
  the record and scan the copy again. There is no way to mark a hit as harmless.

After trying these limits (same standing). On Windows a name with accents after `--account` or `--computer` was called
"checked" although it could not be found:

- Q: Which spelling of a name given with `--account` or `--computer` counts? → A: The one given, on every platform. `é` as one
  sign and `e` with a separate accent are two spellings, and `É` is another; the others go on the personal list.
- Q: What happens with a name that cannot be read as text? → A: It could never be found, so the scan refuses (exit 7) and
  names the option, before it reads the record; the same when the system supplies the name. It is never called "checked".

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

A scan that silently skips files would pass a leaking record. Everything under the scanned folder is either read completely
or named in the report as not checked, and a record with a part that was not checked never passes.

**Why this priority**: an unreadable or skipped file is the same as an unscanned leak.

**Independent Test**: a planted folder with an unreadable subfolder and, after it in name order, a nested subfolder
holding a leak; the scan reports the nested leak, names the unreadable subfolder and does not pass.

**Acceptance Scenarios**:

1. **Given** a leak in a nested subfolder, **When** the parent folder is scanned, **Then** the leak is reported.
2. **Given** a file or subfolder that cannot be read, **When** the folder is scanned, **Then** the rest is still scanned,
   the entry is named as not checked with the reason `unreadable`, and the exit code is 7.
3. **Given** an empty folder, **When** it is scanned, **Then** the scan refuses (nothing to check is not a pass).
4. **Given** a compressed file, a file in an unknown format, a text in an unknown encoding or a link, **When** the folder
   is scanned, **Then** it is named as not checked with its reason, and the exit code is 7.
5. **Given** a UTF-16 file or a personal list that starts with a byte order mark or is written in UTF-16, **When** the
   record is scanned, **Then** the leaks are found as in plain UTF-8.
6. **Given** a file or folder whose name holds the account name, **When** the record is scanned, **Then** it is a hit on
   line 0 and the name does not appear in the report.

### Edge Cases

- A 40- or 64-character lower-case hex digest (a SHA-1 or SHA-256 hash) is not a key; records are full of hashes.
- Relative paths (`out/experiments/E-12/run-3/song.mid`) are allowed; only absolute paths are hits.
- A web URL (`https://api.anthropic.com/v1/messages`) is not an absolute path; `file:///C:/Users/...` is one.
- An absolute path after a colon (`PATH=/usr/bin:/home/<name>`) or directly after a command option (`-I/home/<name>`) is
  a hit; `docs/home/x` and `../home/x` are relative and are not.
- A leak directly behind a terminal colour code (`<ESC>[36m/home/<name>`), or with such a code inside it, is a hit.
- A leak at the start of a MIDI text is a hit for every length of the text, also where its length byte is a letter or digit.
- A named secret inside escaped JSON (`{\"password\": \"...\"}`) or in single quotes is a hit.
- The account name is matched as a whole word (no letter or digit next to it; `_` separates words), without regard to case for the letters A to Z, and only when it is at least 3 characters long, so a
  short account name does not flag ordinary words; a shorter name is not checked and the summary says `account name:
  short` (the same for the computer name).
- The personal list file holds one string per line; blank lines and lines starting with `#` are ignored; it is never
  written into the report or the record.
- A personal-list file that is missing when named is an input error, not an empty list; so is a list that is not UTF-8 or
  UTF-16 text. A byte order mark at its start is not part of the first entry.
- MIDI and WAV files are scanned as bytes for the same patterns; no hit in a binary is ignored. The sound itself is not
  checked: what somebody says or plays in a recording is outside this scan.
- Several hits on one line are each reported (one line per kind).
- A stored zip is scanned entry by entry (`<zip>!<entry>:<line>: <kind>`), its entry names and comments included; an
  archive inside it is treated like one outside. A compressed entry, a damaged zip and any other archive are not checked.
- A linked file or folder is not followed; it is named as not checked, because the link's own target is an absolute path
  and what it points to is not part of the folder.
- A legacy 8-bit text file is still searched, and named as not checked (`encoding`), because a name with an accent could
  be missed in it.
- A `.git` folder under the scanned path is an input error.
- There is no allow-list: a pass always means 0 hits.
- Names: `<Name>` and `<NAME>` are the same for the letters A to Z only. `É` and `é`, or an `é` written as `e` plus a separate
  accent, are different; only the spelling given, or supplied by the system, is found. The other spellings are a miss
  unless each is on the personal list.
- A name that is not readable text (not valid UTF-8, or with the sign U+FFFD in place of a lost letter): refused, exit 7.
- A path directly behind a colour code without its escape character (`[36m/home/<name>`) is not found.
- A comment on a single zip entry that has an extra field before it: a path at the very start of the comment can be missed.
- A WAV file with real audio nearly always has false `absolute_path` hits, so a record that holds one does not pass; a silent
  one passes.
- False hits: the operator opens the file at the named line. If the text is harmless, they change it or leave the file out in a
  copy of the record and scan the copy again; the original stays as it is.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The experiment runner MUST offer one read-only scan command that takes a record file or a run folder and
  checks the content of every file and the name of every file and folder under it for the four leak kinds: `key`,
  `request_id`, `absolute_path`, `personal`, in the text as written, in the text with its escapes undone, and in
  both without their terminal colour codes; the text of every MIDI event, the fields of a WAV file and the comment of a stored zip are also checked
  by themselves.
- **FR-002**: The `key` kind MUST use the existing secret-like rule of the runner's command-line guard (same patterns,
  same hex-digest exception), applied to file text. Its option-name form becomes: a field or `name=`/`name:` whose name ends in key, token,
  password or secret, in single, double or no quotes, followed by a string value of at least 8 characters that is not a 40- or 64-character lower-case
  hex digest; booleans, numbers, null, empty strings and digests are not hits.
- **FR-003**: The `request_id` kind MUST match provider request ids: `req_` followed by at least 16 letters or digits,
  `msg_` followed by at least 16 letters or digits, and the value of a `request-id`, `x-request-id` or `request_id`
  field or header.
- **FR-004**: The `absolute_path` kind MUST match Windows drive paths (a letter, a colon and `\` or `/`), UNC paths
  (`\\host\share`), and POSIX home or root paths beginning `/home/`, `/Users/`, `/root/`, `/mnt/<letter>/` or
  `/c/`..`/z/` followed by a further path part, also after a colon or directly after a command option, and every
  `file://` URL that names something; web URLs (as clarified on 23 December) and relative paths MUST NOT match. No other
  path form counts (`/tmp/...`, `/var/...`, `/Volumes/...`, `/etc/...`, `/opt/...`); the operator can add such a beginning
  to the personal list.
- **FR-005**: The `personal` kind MUST match the operator's account name and the computer name (both from the operating
  system, whole word with `_` as a separator in contents and names alike, case-insensitive for the letters A to Z, at least 3 characters), any e-mail address, and every entry of an optional personal list file named
  on the command line. A name given on the command line replaces the system's name and MUST be found in the spelling given,
  letters with accents included, on every platform. A name that cannot be read as text MUST be refused and MUST NOT be
  reported as checked.
- **FR-006**: Each hit MUST be reported as one line `<relative file>:<line>: <kind>` (line 0 for the name of the file or
  folder itself); the matched text, the account and computer names and the personal list entries MUST NOT appear in any
  output, error messages included, and a file or folder name that holds a leak MUST be replaced by `[hidden name <n>]`.
- **FR-007**: The command MUST exit 0 with a summary line (`files` checked, `0 hits`) only when everything under the record
  was read completely and no hit was found. It MUST exit 7 when any part was not checked, also when hits were found, and
  the report MUST then name every such part as `<relative file>: not checked (<reason>)` beside all hits found, and MUST
  NOT say "0 hits". It MUST exit 5 when everything was read and a hit was found, 2 on a usage error, and 7 when the record
  or the personal list file is missing or unreadable, the folder holds nothing to check, or the account or computer name
  cannot be read as text.
- **FR-008**: The command MUST NOT write, move, copy or change any file, MUST NOT run any other program, and MUST NOT open
  any network connection.
- **FR-009**: A `--json` option MUST print the same result as one JSON object (schema `mg.evidence.record_scan/1`:
  a verdict `clean`, `hits` or `not_complete`, files, hits by kind, a list of {file, line, kind} and a list of the parts
  not checked as {file, reason}) with no matched text.
- **FR-010**: The command MUST scan every entry of a stored zip under the record. It MUST name as not checked (exit 7)
  every compressed file or archive and every file whose format is not on the closed list of the clarification of 23
  December, and MUST refuse (exit 7) a `.git` folder; it MUST NOT offer any way to suppress a hit or a part not checked.

### Key Entities

- **Record**: a file or a run folder of the private results repository that the operator wants to copy out.
- **Hit**: one leak found: relative file, line number, kind. Never the matched text.
- **Part not checked**: a file, folder, link or zip entry the scan could not read completely: its name and the reason.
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
- **SC-005**: A run folder of 1,000 small files is scanned in under 10 seconds on the development machine once the files
  have been opened before. Files written a moment ago can take longer, because the system needs time to open them the first
  time: 8.3 to 18.3 seconds, measured while the machine was fully loaded.
- **SC-006**: Of the planted parts that cannot be read completely (unreadable folder and file, link, each compressed
  form, unknown format, unknown encoding), 100% are named as not checked and 0 of these records get exit 0 or the words
  "0 hits".

## Assumptions

- The operator copies records by hand (or with their own commands); this feature does not automate the copy.
- The secret-like rule of `mg_evidence`'s command-line guard (MG-737/MG-908) is the agreed definition of a key.
- The account name comes from the operating system user name; on a machine where it cannot be read, the scan still
  runs the other checks and says so in its summary (`account name: unavailable`).
- Hashes, run ids, cell ids and relative paths are expected in records and are not leaks.
- Real records of MidiGenesis-out are never used by agents or tests; tests use planted folders only.
