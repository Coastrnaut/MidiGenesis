# Converge: MG-1324 (fix/g011-reader-faults, code at 5c415df0ad)

**Correction of 23 December 2026.** The first version of this file (feat/r7-g011-privacy at e5534f35f9) said "none" in the
gap column for every row and "converged". An independent reader showed that this was wrong for four requirements:

- FR-004: `file:///` paths, paths after a colon (`cwd:/home/...`) and paths after an option (`-I/home/...`) were not found.
- FR-006: a file or folder name that holds the account name was printed in the report.
- FR-007: a folder that could not be read ended the walk without a word, and the scan could then say "0 hits" with exit 0.
  A personal list with a byte order mark or in UTF-16 was taken but did not match.
- FR-010: compressed files other than a deflated zip, and UTF-16 files, passed as clean.

Also the key rule (FR-002) and the request ids (FR-003) missed values inside escaped text and in single quotes. The table below
is new. It was filled in before the first build; that build and
its test run followed on the same day (74 of 76 tests pass at 5c415df0ad; the other two need programs outside this build, see plan.md Results), and every row below has passed.

S = tools/evidence/record_scan.cpp, K = tools/evidence/secret.cpp, Z = tools/evidence/zipstore.cpp,
T = tests/evidence/record_scan/record_scan.cmake (backlog.cap_0038.ac01_scan_record_before_leaving_private_r),
N = tests/evidence/record_scan/not_clean.cmake (evidence.record_scan_<mode>).

| Item | Where | Test | Gap |
|------|-------|------|-----|
| FR-001 | S:837 command; S:752 walk; S:550 as written and unescaped; S:599 names | T; N names, secrets | none |
| FR-002 | S:573 with K `namedValue`, K `wordPattern`, K `mixedRun` | T (2 keys); N secrets lines 1-5 | none |
| FR-003 | S:307 | T (2 request ids); N secrets lines 6-7 and 10 | none |
| FR-004 | S:347 URLs, S:371 options, S:377 paths | T (3 paths); N paths (12 hits, 2 clean lines) | none |
| FR-005 | S:414, S:427, S:461 list, S:139 Latin-1 form | T (4 personal); N personal_list, secrets lines 8-9 | none |
| FR-006 | S:606 hidden names; S:780-796 report lines | T (no planted text); N names, and `expect` in every mode | none |
| FR-007 | S:710 file, S:731 folder, S:738, S:746 link, S:801 verdict, S:818-832 text and exit code | N unreadable, links, compressed, utf16, personal_list | none |
| FR-008 | S reads only; no process or socket code | T (same hashes before and after) | none |
| FR-009 | S:799-811 | T json case; N compressed (verdict and not_checked) | none |
| FR-010 | S:521 compressed, S:615 zip, S:685 closed list, S:741 `.git`; Z `spans` | T (stored and deflated zip, repository); N compressed | none |
| SC-001 | | T (4 of 4 kinds) | none |
| SC-002 | | T section 6 (a keys-only result fails the same comparison) | none |
| SC-003 | | T; N `expect` (planted strings are looked for in every report) | none |
| SC-004 | | T (file hashes) | none |
| SC-005 | | files opened before: 0.6 to 1.6 s for 1,000; freshly written files on a machine at 100% load: 8.3 to 18.3 s, of which the scan itself is about 1 s | see below |
| SC-006 | | N unreadable, links, compressed | none |

Known limits, stated in the contract: 8-bit text that is not UTF-8 or UTF-16 is searched but still named as
not checked, and so is every format that is not on the closed list.

## Second reading, 23 December 2026 (code at 4252a33330)

The independent reader read 70f1795ae4. The eight leaks of the first reading were closed, but two ordinary files still gave
"0 hits" with exit 0, and one rule differed between names and contents. In each, a letter or digit that belongs to the format,
not to the text, stood directly beside the leak. Two more places of the same kind were found while closing them (the fields of
a WAV file, the comment of a single zip entry). Each case was seen red on
the program before its fix, then green.

| Item | Where | Test | Gap |
|------|-------|------|-----|
| FR-001 terminal colour codes | S:266, S:273, S:564 | N colours (15 leaks, 1 clean line) | none |
| FR-001 MIDI event texts | S:648 | N length_bytes (6 files, 1 clean file) | none |
| FR-001 WAV fields | S:668 | N length_bytes (field.wav) | none |
| FR-001, FR-010 comments of a zip and of one entry | S:615 | N length_bytes (comment.zip, comment_long.zip, entry.zip) | none |
| FR-005 `_` separates words in contents and names | S:414 | N secrets line 11, names | none |

Outcome: every functional requirement has a passing test and each of the 16 planted faults turned its test red (plan.md Results).

## Third reading, 23 December 2026 (code at b6d3d8342a)

The independent reader answered YES with small points. This update changes texts only:

- SC-005 now speaks of files that have been opened before (0.6 to 1.6 s for 1,000), with the times of fresh files beside it
  (8.3 to 18.3 s on a fully loaded machine; a plain read of such files took 6.7 to 14.6 s). The lead measures once more on
  a quiet machine.
- FR-004 lists every path form that counts; the lead reads "absolute paths" in AC-1 this way.
- The limits of names, colour codes, zip entry comments and WAV files, and what to do about a false hit, stand in the spec, the
  contract and docs/guides/privacy-security.md. Each but the zip entry comment was tried on made-up files (limits-check log).
- Found while trying them: on Windows an accented name given with `--account` or `--computer` is not matched, although the
  summary says "checked", because the option's text arrives in the system's 8-bit encoding. The name the system supplies and
  the personal list work. The code is not changed here; it needs its own fix.
  Later the same day: fixed in the code, not compiled yet; tasks.md phase 9, plan.md Results.
- The logs of all runs are named in plan.md and tasks.md.
