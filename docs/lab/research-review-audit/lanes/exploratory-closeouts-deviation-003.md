# Exploratory closeouts deviation 003 (2026-12-10, before any slot was filled)

Source: the non-writer check check-shell-fixes-002.md (PASS, 4 minor items). Written by the research lead. Every item is closed here, before the first fill.

- **n-1 (when a setting is "unknown"):** before any value of a segmented line is opened, the filler cites each segment's five settings (binary sha256, model id, effort, protocol or driver version, key) with the file path and line each comes from. A setting with no citable source at that moment is "unknown". The line is then reported per segment, as deviation 002 says.
- **n-2 (step 5 fallback for the T1/T2 header):** the fallback no longer points at the blank header lines. It uses each named text's last commit at or before the deadline (Fri 2026-12-11 06:00 EST or T6, whichever is first), recorded by commit hash and blob sha256.
- **n-3 (same-key reruns):** where §1.7 and plan §5 row 1 differ on same-key reruns, plan §5 row 1 governs. §1.7 is read as adding disclosure only.
- **n-4 ("never larger"):** the sentences "never larger" in §1.6 and in t1-t2-analysis-plan-deviation-003 item 2 are withdrawn. They described the result, they were false in one edge case, and no rule depends on them.
- **Kept as written:** the class 4 reason "rerun without a dated fix note".

| Item | Severity | Disposition |
|---|---|---|
| n-1 | minor | fixed |
| n-2 | minor | fixed |
| n-3 | minor | fixed (plan §5 row 1 governs) |
| n-4 | minor | fixed (sentences withdrawn) |
