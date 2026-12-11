# H1 runbook v3, note 002 (2026-12-11, research lead, before H1)

These settle the five gaps that rt-command-pack.md §4 lists. Where the runbook and a ruling differ, the ruling governs.

1. **Late-file flag:** RT accepts either wording, "flag: LATE" or "flag: COMMITTED AFTER T_cut, listed and not counted:". Both mean the same, and the count of flagged files is what RT records.
2. **Step 4f, source not recorded:** rulings §146 governs. A build that has not passed 4f gives latency "absent" for its rows, counted by build, and this is not a stop. Reserve-build v2-evidence and E44 rows are expected to show "absent".
3. **Step 7c and the §25 literal counts:** the counts are computed over the scanned part with the roots-record byte copy removed, and compared with the baseline (⟨LOCK⟩ 42, then 20, 19 and 18 at fill blob 6, fill blob 8 and the H1 commit).
   - If they match, any difference seen with the copy included is recorded as "caused by the copy".
   - If they do not match, the step stops.
   - The copy itself is checked separately: its bytes must equal the committed roots-record blob.
4. **Needles that could match folder names** ("draft", "pending" and the like): this is closed by item 3. The needle counts never scan the roots-record copy, so folder names cannot trip them.
5. **P10:** the trace blob is edaa92a5…, as note 001 says, and the pack is right.

The mg_evidence `sha256` and `lane-files` commands stay placeholders until engineering's final sha arrives. RT's own git commands remain the basis for PASS.
