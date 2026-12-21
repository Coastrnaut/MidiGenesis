# Contract: depth bound of the independent judgement

`oracleTextValid(schema, text)` returns false when `text` nests deeper than 300 levels. It returns the same as before for all
other text.

`studio toolsafety fuzz`: options, report fields, exit codes and the recorded summary are unchanged.
