# Research: record leak scan (MG-1324)

## R1. Definition of a key

- Decision: reuse the secret-like rule of tools/evidence/secret.cpp (sk-ant-, sk- plus 20+, bearer plus token, AKIA plus
  16, a 40+ mixed-case-and-digit run that is not a 40/64 lower-case hex digest), moved into `secretLikeText(text)`; the
  option-name part (`--api-key VALUE`) has a text form: a JSON key or `name=`/`name:` whose name ends in key, token,
  password or secret followed by a non-empty value.
- Rationale: one definition for the argv guard and the scan (MG-737/MG-908 agreed rule); the hex exception keeps
  hash-heavy records clean.
- Alternatives: a new key list (would drift from the guard); entropy scoring (non-deterministic thresholds).

## R2. Matching without std::regex on file text

- Decision: hand-written scanners per kind over each line (as ne6_operator_scan.cpp does); secret.cpp's regexes keep
  running on argv words (short) but the text path uses the same rules by character tests.
- Rationale: platform.h `kRegexBoundsItsComplexity` is false on POSIX: libstdc++ regex recursion overflows on long
  lines (~10,000 chars), and JSONL records hold long lines.
- Alternatives: `runWithStack` around regex (works but slower and still bounded by line length).

## R3. Request ids

- Decision: `req_` or `msg_` followed by 16+ of [A-Za-z0-9]; any value (string or bare token) after a key
  `request-id`, `x-request-id`, `request_id` (case-insensitive) as JSON key or header (`name:`).
- Rationale: Anthropic response ids and request-id headers are the provider ids our records could carry (MG-833 request
  journal stores none, but transcripts and logs may).
- Alternatives: any `_`-prefixed id (too many false hits on cell ids).

## R4. Absolute paths

- Decision: `<letter>:\` or `<letter>:/` not preceded by a letter or digit (so `https://` and `E-12:` do not match),
  `\\name\`, and `/home/`, `/Users/`, `/root/`, `/mnt/<letter>/`, `/<letter>/` followed by a path character, each not
  preceded by a letter, digit, `.` or `:` (so URL paths like `https://x/home/a` do not match: preceded by a host part,
  handled by skipping text inside `scheme://...` up to the next space or quote). Changed on 2026-12-23: see R9.
- Rationale: covers Windows, MSYS and POSIX homes; relative run paths stay legal.

## R5. Personal strings

- Decision: account (`USERNAME`, else `USER`) and computer (`COMPUTERNAME`, else `HOSTNAME`) via `mg::platform::getEnv`,
  overridable by `--account`/`--computer` for planted tests (an override replaces, never disables, the check); whole
  word, case-insensitive, length >= 3; e-mail = `local@domain.tld` by character classes; personal list file lines.
- Rationale: no other program or git config read (FR-008, clarification 5).

## R6. Zip bundles and compressed files

- Decision: a file starting with `PK\x03\x04` is opened with `zipRead`; `Unsupported` (compressed or zip64) is exit 7;
  gzip (`\x1f\x8b`), 7z and other zip-like signatures with compression are exit 7.
- Rationale: compressed bytes hide text; refusing is the only honest answer (clarification 2).

- Changed on 2026-12-23: see R8 (a compressed file is named as not checked and the scan goes on).

## R7. Output

- Decision: text lines sorted by file then line then kind; summary `record scan: <n> files, <h> hits`; JSON envelope
  through cli.h with schema `mg.evidence.record_scan/1`.

## R8. A closed list of what counts as read (2026-12-23)

- Decision: a file counts as read only when it is on a closed list (UTF-8 or UTF-16 text, MIDI, WAV, stored zip); all else
  is named as not checked. Signatures and name endings of compressed formats only give the better reason.
- Rationale: a list of formats to refuse is never complete (the first version missed .zst, .xz, .bz2 and .rar). With a
  list of formats to accept, a format nobody thought of fails safely.
- Alternatives: more signatures (same fault again later); measuring entropy (a threshold, wrong in both directions).
- UTF-16 without a byte order mark: big-endian ASCII read as little-endian gives valid Chinese characters, so a wrong guess
  would look like clean text. The order is taken from where the zero bytes stand (at least half of the units, none on the
  other side), else the file is not checked. A UTF-16 file is also searched with its zero bytes left out, since a program
  can append plain ASCII to it.

## R9. Paths and escapes (2026-12-23)

- Decision: only web URLs hide their path. A colon before `/` no longer protects it. A letter before `/` protects it
  (`docs/home/x`) unless the word starts with `-` (`-I/home/x`). Each line is also tested with its escapes undone.
- Rationale: `cwd:/home/x`, `PATH=a:/home/x` and `file:///C:/Users/x` are ordinary lines of logs; transcripts hold JSON
  inside JSON strings, where `\n/home/x` has a letter in front of the slash and `\"password\"` has no plain quote.

## R10. Reading a folder (2026-12-23)

- Decision: one `directory_iterator` per folder, its error checked after construction and after every step; the length read
  is compared with the file size; `symlink_status` decides link or not.
- Rationale: `recursive_directory_iterator::increment(ec)` turns into the end iterator on an error, so a check inside the
  loop never runs and everything after the unreadable folder is lost. A read error at the stream buffer sets no `badbit`.

## R11 Letters that belong to the format, not to the text (second reading, 23 December 2026)
- Finding: the path, request-id and name rules want no letter or digit in front. Three formats put one there: a colour code
  ends in `m`, a MIDI event's length byte is a letter or digit for texts of 48-57, 65-90 and 97-122 bytes, and so is the
  first length byte of a zip comment once the zero bytes are left out. The time byte of the next MIDI event can stand
  directly behind a name in the same way.
- Decision: search the text without what the format adds. Loosening the rules themselves would turn relative paths
  (`docs/home/x`) into hits.
- MIDI: every `FF <type> <length>` and `F0`/`F7 <length>` in the file is taken as an event, without following the tracks. That
  finds every real event, also in a damaged file; a false start only searches some bytes twice.
- WAV: each field of the file (and of a LIST in it) is searched by itself too, since the four letters of the next field's name
  can stand directly behind a text.
- Zip records: each starts with the letters `PK`, which stand directly behind the comment of the entry before it, so they are
  left out before the bytes between the entries are searched.
