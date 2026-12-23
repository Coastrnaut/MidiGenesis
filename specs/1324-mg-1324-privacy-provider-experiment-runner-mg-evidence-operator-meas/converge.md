# Converge: MG-1324 (fix/g011-reader-faults, code at 5da2599d08)

**Correction of 23 December 2026.** The first version of this file (feat/r7-g011-privacy at e5534f35f9) said "none" in the
gap column for every row and "converged". An independent reader showed that this was wrong for four requirements:

- FR-004: `file:///` paths, paths after a colon (`cwd:/home/...`) and paths after an option (`-I/home/...`) were not found.
- FR-006: a file or folder name that holds the account name was printed in the report.
- FR-007: a folder that could not be read ended the walk without a word, and the scan could then say "0 hits" with exit 0.
  A personal list with a byte order mark or in UTF-16 was taken but did not match.
- FR-010: compressed files other than a deflated zip, and UTF-16 files, passed as clean.

Also the key rule (FR-002) and the request ids (FR-003) missed values inside escaped text and in single quotes. The table below
is new. **The code and the tests of this table are written but not compiled and not run**, so no row counts as proven yet; the open
work is Phase 7 of tasks.md. The results in plan.md belong to the first version.

S = tools/evidence/record_scan.cpp, K = tools/evidence/secret.cpp, Z = tools/evidence/zipstore.cpp,
T = tests/evidence/record_scan/record_scan.cmake (backlog.cap_0038.ac01_scan_record_before_leaving_private_r),
N = tests/evidence/record_scan/not_clean.cmake (evidence.record_scan_<mode>).

| Item | Where | Test | Gap |
|------|-------|------|-----|
| FR-001 | S:738 command; S:653 walk; S:504 as written and unescaped; S:546 names | T; N names, secrets | not run |
| FR-002 | S:520 with K `namedValue`, K `wordPattern`, K `mixedRun` | T (2 keys); N secrets lines 1-5 | not run |
| FR-003 | S:262 | T (2 request ids); N secrets lines 6-7 and 10 | not run |
| FR-004 | S:302 URLs, S:326 options, S:332 paths | T (3 paths); N paths (12 hits, 2 clean lines) | not run |
| FR-005 | S:368, S:381, S:415 list, S:140 Latin-1 form | T (4 personal); N personal_list, secrets lines 8-9 | not run |
| FR-006 | S:555 hidden names; S:681-697 report lines | T (no planted text); N names, and `expect` in every mode | not run |
| FR-007 | S:611 file, S:632 folder, S:639, S:647 link, S:702 verdict, S:719-733 text and exit code | N unreadable, links, compressed, utf16, personal_list | not run |
| FR-008 | S reads only; no process or socket code | T (same hashes before and after) | not run |
| FR-009 | S:700-712 | T json case; N compressed (verdict and not_checked) | not run |
| FR-010 | S:475 compressed, S:564 zip, S:588 closed list, S:642 `.git`; Z `spans` | T (stored and deflated zip, repository); N compressed | not run |
| SC-001 | | T (4 of 4 kinds) | not run |
| SC-002 | | T section 6 (a keys-only result fails the same comparison) | not run |
| SC-003 | | T; N `expect` (planted strings are looked for in every report) | not run |
| SC-004 | | T (file hashes) | not run |
| SC-005 | | measured on the first version only (368 ms); measure again, each line is now also unescaped | open |
| SC-006 | | N unreadable, links, compressed | not run |

Outcome: not converged. Known limits, stated in the contract: 8-bit text that is not UTF-8 or UTF-16 is searched but still named as
not checked, and so is every format that is not on the closed list.
