# Research: MG-3001

1. **Which line stands for a duplicate**
   - Decision: the lint line (MG-1723 rule: the paired lint line carries the fix and names the first declaration).
   - Alternatives: keep the validation line (rejected: two conventions in one printer).
2. **Pairing key**
   - Decision: code pair plus the same line, the existing MG-1723 rule.
   - Rationale: both diagnostics are made from the same item location; a JSON plan (no lines) keeps both, as today.
3. **Grouping skipped rules**
   - Decision: group by exact reason text, first-appearance order; one-rule groups keep today's line.
   - Alternatives: one fixed sentence for all skips (rejected: reasons differ by rule in future rules).
4. **Kind word**
   - Decision: pass a singular word; do not derive it from the plural.
   - Rationale: "harmonies" has an irregular singular; paths keep the plural.
5. **Repair turns**
   - Decision: no template change; the corrected word reaches repair turns as diagnostic content only. No research
     ruling needed (prompt versions unchanged).

## Built on 2026-12-31 (from commit b9c2a44a42, not yet compiled into a program)

- The test has three parts: `cli.mgl_validate_duplicates_once` (one error line per duplicate, the count), `_words` (rules
  grouped, the harmony word) and `_planted`. The grouped line is compared with the skipped rules of `--lint --json`, so a
  rule lost in the grouping is found. Each planted output must be refused for its own fault, not for any fault.
- So F3 turns `_once` red, F4 and F5 turn `_words` red (T005 and the fault list name one run mode for all three).
- The analysis of 2026-12-31 asked for a test of a name declared three times: three_times.mgl, two error lines, one per later
  declaration. US2/AC2 and AC3 (one rule alone, two reasons) cannot be reached with a plan today: at least five rules are
  always skipped together and for one reason.
