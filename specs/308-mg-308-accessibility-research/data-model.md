# Data model: MG-308

## ChecklistItem (table under "## Desktop checklist")
Columns: `ID | Requirement | Reference | Measurable criterion | Qt mapping | Test | Features`.
- ID `A11Y-01`..; at least 20 rows; all cells non-empty.
- Reference cites WCAG SC numbers (`d.d.d`) or a platform source id; the union over rows covers 1.1.1, 1.3.1, 1.4.1,
  1.4.3, 1.4.11, 2.1.1, 2.1.2, 2.1.4, 2.2.2, 2.4.3, 2.4.7, 2.4.11, 2.5.7, 2.5.8, 3.3.1, 4.1.2, 4.1.3.
- Measurable criterion contains a digit, a key name or a named property.
- Test starts with `Automated:` or `Manual:`; Features MG-302..MG-581.

## ContrastRow (table under "## Contrast measurements")
Columns: `ID | Context | Foreground | Background | Ratio | Target | Result | Colour source`.
- Foreground/Background `#RRGGBB`; Ratio `N.NN:1` equal (+/- 0.01) to the WCAG recomputation; Target `N:1` or `N.N:1`;
  Result `meets` iff ratio >= target else `below`; Colour source has backticked `path:line` evidence verified as in MG-305.
