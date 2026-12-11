# Quickstart: validating RP-201

From `docs/lab/research-review-audit/rp-201/` in Git Bash:

1. `python -I st_dstar_exact.py > st_dstar_exact_output.txt` finishes; output has 120 row lines and the summary labels
   of contracts/st-output.md.
2. `grep "self-check" st_dstar_exact_output.txt` shows both integration checks within 1e-9.
3. `grep "lemma holds"` shows 120/120.
4. The report's verdict lines match the summary block numbers.
5. `grep "^import" st_dstar_exact.py` lists only hashlib, math and os; `grep -n "dstar_r12\|stats_r8\|st_check"
   st_dstar_exact.py` shows only the data-file path.
6. `sha256sum st_dstar_exact_output.txt` equals the item-2 hash in b1-closure.md.
7. b1-closure.md has 5 rows; every CLOSED row has a 64-hex sha256 and a reviewer who is not the writer.
