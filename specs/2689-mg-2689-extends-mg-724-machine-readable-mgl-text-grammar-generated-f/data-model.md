# Data model: MG-2689

| Entity | Fields | Rules |
|--------|--------|-------|
| Grammar statement | production name, leading keyword | from the `statement` production; 19 since grammar revision 9 added CUE (MG-2339); 18 when this was planned |
| GrammarPageOnlyStatement | keyword, reason | one list; keywords unique; each must be a grammar statement, not shown in the reference, and described on the page |
| Verdict | keyword, `reference` / `grammar_page` / failure (`missing`, `stale`, `not_on_page`) | every statement gets exactly one; any failure fails the test |
