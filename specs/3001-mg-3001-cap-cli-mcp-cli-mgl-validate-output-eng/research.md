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
