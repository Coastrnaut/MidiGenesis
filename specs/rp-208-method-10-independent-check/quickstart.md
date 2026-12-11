# Quickstart: re-check RP-208

Git Bash; no build, binary or download.

1. Copy the function block of §3 of `docs/lab/research-review-audit/rp208-method10-table3-check.md` to a scratch file;
   `sha256sum` it → matches the record; `python -I <file>` → the 18 rows of §3 to six decimals.
2. Compare §3 with the printed columns → method 8 18/18, method 10 17/18 within 0.00005; the miss is (1, 97, 1, 1) m10 L.
3. `grep -n -i "method 8\|method 10" docs/lab/paper/manuscript.md docs/lab/paper/technical-report.md` → the lines of §6.
4. After MG-1129: compare its committed goldens with §3 row by row (§5).
5. `grep -c "\- \[ \]" specs/rp-208-method-10-independent-check/checklists/*.md` → 0 each.
