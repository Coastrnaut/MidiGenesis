# Data model: MG-1407

- GrammarFuzzFinding: kind, stage, caseIndex, detail (unchanged); + code (`mgl.fuzz.<kind>`, never the case number or
  seed), + name (non-empty offending item).
- Report finding JSON: `{"kind","stage","case","detail","code","name"}` (keys sorted by the writer).
- findingIdentities(report) -> sorted unique "code\tname" strings.
