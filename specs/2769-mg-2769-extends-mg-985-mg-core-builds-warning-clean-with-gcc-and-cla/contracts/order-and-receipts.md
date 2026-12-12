# Contract: order guard and receipts

`mg_core_tests r7_linux_build_check order <repository root>`: planted self-test, then the scan. Prints one
`FINDING <file>:<line> unspecified-order <name>` per unlisted site, `STALE <file> <line text>` per stale row,
`BAD ROW <n> <reason>` per malformed row. Exit 0 OK, 1 findings, 2 unreadable input. CTest `core.unspecified_order`.

`mg_core_tests r7_note_identity_check <fixture dir> [<receipt file>]`: as today, plus the receipt, written also on a pin
mismatch. An unwritable receipt is exit 2.

`cmake "-DRECEIPTS=<file>;<file>[;...]" -P tests/core_standalone/note_identity_receipts.cmake`

| Input | Result |
|---|---|
| 2 or more receipts, one commit, at least 2 platforms, all hashes equal | `note identity: same (<n> platforms, 40 of 40 hashes, commit <sha>)`, exit 0 |
| one hash differs | `DIFF <cell> <kind>: <platform a> / <platform b>`, fails |
| one receipt, one platform only, different commits, commit `unknown` or `-dirty`, not 40 rows | `REFUSED: <reason>`, fails |

`-DSELF_TEST=ON -DWORK=<dir>` runs every row above on planted receipts: CTest `core.note_identity_receipts`.

`build.core_warnings_fatal`: a planted project with the real flag functions: clean source builds, an unused function
fails when the option is ON and builds when it is OFF (GCC/Clang); under MSVC the same source fails by `/WX`. No Ninja or
compiler: prints `SKIPPED` like `build.oracle_warnings`, never a pass.
