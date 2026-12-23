# Contract: `mg_evidence record-scan` (MG-1324)

```text
mg_evidence record-scan <record file or folder> [--personal FILE] [--account NAME] [--computer NAME] [--json]
```

Read-only. Writes nothing, starts no program, opens no connection. `--account`/`--computer` replace the operating
system's names (for planted tests); they cannot be empty (usage error), so no option turns a check off. Names and paths may
hold any letters, also on Windows.

## Exit codes (cli.h table)

| Exit | Code | When |
|------|------|------|
| 0 | - | everything read completely, 0 hits (verdict `clean`) |
| 5 | - | everything read completely, at least one hit (verdict `hits`) |
| 7 | - | at least one part not checked, with or without hits (verdict `not_complete`); the full report is printed |
| 2 | `evidence.usage` | missing record argument, empty `--account`/`--computer`, personal entry under 3 characters |
| 7 | `evidence.record_scan.input` | record or personal list missing or unreadable; a personal list that is not UTF-8 or UTF-16 text; a folder with nothing to check |
| 7 | `evidence.record_scan.name` | the account or computer name, given or supplied by the system, is not valid UTF-8 or holds U+FFFD (a letter that was lost); nothing is scanned |
| 7 | `evidence.record_scan.repository` | a `.git` folder under the record |

The error message names the entry (relative path, hidden names replaced) only, never file contents.

## What is read completely, and what is not checked

| Content | Result |
|---------|--------|
| valid UTF-8 text, with or without byte order mark, no control characters but tab, line ends, form feed, bell, backspace, escape | read |
| UTF-16 text with byte order mark, or without one when its zero bytes show the byte order | read |
| standard MIDI file (`MThd`), WAV (`RIFF`...`WAVE`) | read as bytes, also with the zero bytes left out; and each MIDI text and system-exclusive event and each WAV field by itself |
| stored zip | every entry by this same table (at most 8 levels), every entry name, the bytes between the entries (the letters `PK` that start each record left out), and the zip's comment by itself |
| zip whose structure is damaged, that holds data its own list does not name, or that has a compressed, encrypted or zip64 entry; gzip, compress, zstd, xz, bzip2, lz4, lzip, lzop, 7z, rar, cab, tar; any file with the name ending of a compressed format | `compressed` |
| 8-bit text that is not UTF-8 | searched, and `encoding` |
| anything else | searched as bytes, and `format` |
| a file or folder the system does not open, or gives only in part | `unreadable` |
| a link, a junction or a special file | `link` |

## Text output

Hits (exit 5), one per line, sorted by file, line, kind, then the summary:

```text
run-3/transcript.jsonl:14: request_id
run-3/notes.md:2: absolute_path
run-3/bundle.zip!cells/c1.json:7: key
record scan: 12 files, 3 hits (key 1, request_id 1, absolute_path 1, personal 0)
```

Clean (exit 0): `record scan: 12 files, 0 hits (account name checked, computer name checked, personal list 4)`.

Not complete (exit 7): the hits as above, then one line per part not checked, then the summary. It never says "0 hits":

```text
run-3/[hidden name 1]:0: personal
run-3/old.log.zst: not checked (compressed)
run-3/private: not checked (unreadable)
record scan: NOT COMPLETE, 2 parts not checked; 12 files read, 1 hit (key 0, request_id 0, absolute_path 0, personal 1)
```

Without a hit the summary ends with `no hit so far: the record is not clean`.

For a leak in a zip outside its entries (comments, extra fields), each stretch of bytes between names and entries starts a new line.
Line 0 means the name of the file or folder itself. A name that holds a leak is replaced by `[hidden name <n>]`, numbered
in the order of the walk (names sorted within each folder). `.` stands for the scanned folder's own name.

## JSON output

The cli.h envelope `mg.evidence.cli/1` (tools/evidence/cli.cpp: an `Outcome` with a result prints `ok: true` and its
result whatever its exit). On exit 0, on exit 5 and on exit 7 with parts not checked the result is the
`mg.evidence.record_scan/1` object of data-model.md; its `verdict` and the exit code say the same. Exit 2 and the refusals
with a code (exit 7) are the usual error envelope.

## Kinds

| Kind | Matches | Never matches |
|------|---------|---------------|
| key | secret-like rule (secret.h) on text; `...key/token/password/secret` field or `name=`/`name:`, name and value in double, single or no quotes, with a string value of 8+ characters | 40/64 lower-case hex digests; booleans, numbers, null, empty or short values |
| request_id | `req_`/`msg_` + 16 or more letters/digits; value of `request-id`, `x-request-id`, `request_id` | cell ids, run ids |
| absolute_path | `X:\`, `X:/`, `\\host\`, `/home/`, `/Users/`, `/root/`, `/mnt/x/`, `/x/` + path part, also after `:` or directly after an option (`-I/home/...`); `file://` + anything; the path of an editor or remote-shell URL | the path of a web URL (http, https, ws, wss) unless it holds a drive or follows `=` or `:`; relative paths; any other beginning (`/tmp/`, `/var/`, `/Volumes/`, `/etc/`, `/opt/`) |
| personal | account name, computer name (whole word, `_` separates words, case ignored for A to Z only, >= 3 chars), e-mail, personal-list entries | substrings inside longer words |

Every line is tested as it stands and again with backslash escapes (`\"`, `\\`, `\/`, `\n`, `\uXXXX`, `\xXX`), `%XX` and
the HTML entities for quotes, `&`, `<`, `>` and character numbers undone, until nothing changes. A line that still
changes after 32 rounds makes its file `encoding`.

At every one of these steps a line with terminal codes is tested two more times: with each code replaced by a space and with
each code left out. Codes are `ESC [` with its parameters and letter (also as the single character U+009B, as `^[[`, and as
the escapes `\u001b[`, `\x1b[`, `\033[`, `\e[`) and the shorter `ESC` sequences. A backspace takes back the character before it.
The text of a window title or terminal link stays and is searched.

## Known limits, and what the operator can do

| Limit | What to do |
|-------|------------|
| An accented letter matches only in the same spelling and case (`É` is not `é`; `e` with a separate accent is not `é`) | put every spelling on the personal list |
| Paths that begin with `/tmp`, `/var`, `/Volumes`, `/etc`, `/opt` are no hits | put the beginning on the personal list without a slash at its end: `/Volumes`; it is then reported as `personal` |
| A colour code without its escape character hides a path directly behind it (`[36m/home/x`) | scan the original log, or put a space behind each code in the copy |
| A path at the very start of a zip entry's comment, when the entry also has an extra field | unpack the zip and pack it again without comments |
| WAV with real audio: about ten false `absolute_path` hits per megabyte of random data | leave the WAV out of the copy; read its title and comment by eye |
| Any other false hit | open the file at the named line; change the text or leave the file out in a copy of the record, and scan the copy again |

There is no option that accepts a hit: exit 0 always means that nothing was found.
