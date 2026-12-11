# RC1 operational rules: the single source (research lead, 2026-12-11)

This file holds the only wording of the operational rules for the RC1 exploratory reports. The other RC1 sections link to it and do not restate it.

Sources: research rulings §150-§162 of 2026-12-10/11 (docs/lab/research-review-audit/rulings-2026-12-10.md), the owner's key rules of 2026-12-10, and fill-runbook.md §3.4.

1. **Pauses.** Each host reboot or planned pause gets one line in the closeout of every lane it affects: "operational pause: <reason> <stop> to <resume> EST". The pause is reported as wall-clock time only. No USD or per-row figure is adjusted, and no time is subtracted from any measure.
2. **Cells in flight at an unplanned reboot.** Attempt 1's money is counted once, split by §8: its result rows with reported usage are billed, and everything else (result rows without reported usage, plus worst_usd of each dispatch with no result) is booked, not billed. It is recorded as "cancelled (host reboot)" and is never scored. It counts in the latency cancel count and in the latency denominators.
   - **Done check:** if attempt 1's own output is on disk (a result row plus its out files), attempt 1 is the record and the cell is not rerun.
   - **Rerun:** otherwise the cell is rerun once, whole, as the same cell (attempt 2), at the end of its lane, on that lane's key, under the lane's own funds rule.
   - **Funds:** if the lane cannot fund it, the cell is "not run (funds)".
3. **Spend refusals** (credit or usage limit). These are operational, not study failures. The refused cell is rerun once, whole, as the same cell (attempt 2), on the lane's next approved key under the per-lane key mapping. That may happen at the end of the lane. It is never rerun on another lane's key.
   - **No approved key:** if the lane has no further approved key, the cell stays recorded and is rerun only if a later approved key is assigned to that lane. Otherwise it is "not run (funds)".
4. **Planned cells never sent before a pause** run later as ordinary attempt-1 cells.
5. **Record attempt.** After an operational stop, the record is the attempt the done check names: attempt 1 if its output is on disk, otherwise attempt 2. Attempt 2 stays the record even when attempt 1 holds partial model output. "The first attempt with model output is the record" applies to study failures only.
   - Non-record attempts are never scored. Their tokens and USD count in the cost totals and the reruns row.
   - A cell is counted once, in one of the seven row classes, by its record attempt. A cancelled attempt is listed beside it.
6. **Segments.** A lane is split into segments only when the binary, model, effort, driver or key changes.
7. **Missing values.** No value is imputed. The one exception is RP-031's pre-registered intention-to-treat (ITT) line, which scores cells in classes 3-7 as 0. That line is always shown beside the complete-case line.
8. **Billed versus booked** (§163; real_validation.cpp:476-487 at 3190b5597).
   - "Billed" is charged_usd summed over result rows where usage_reported is true.
   - "Booked, not billed" is charged_usd over rows where usage_reported is false, plus worst_usd of each dispatch with no result.
   - Closeouts show both totals. Ledger "spent" figures include the booked part.
9. **Timeouts.** They are counted by failure_code `provider.timeout` only. `provider.stream_idle` gets its own count, and cancels are counted separately (§2).
10. **Class strings for RP-031.** A cancelled attempt has no RP-031 §4 class of its own and no ITT value. Only the cell's record attempt is classed and ITT-scored. The cancelled attempt is listed beside it as "cancelled (host reboot), attempt 1".
11. **Shell common rules.** Where a closeout shell copies an older common rule (for example "the refused request is never resent"), this file overrides it for reboot cancels and spend refusals (§2, §3). The frozen binary's own replay rule still means it never resends anything by itself. Every rerun here is a separate, ruled and logged step.
