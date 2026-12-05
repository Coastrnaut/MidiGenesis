# Contract: tools/oa.py additions (RP-180)

```
python -I tools/oa.py [--pass review2] --who <name> search|cites|get ...      as RP-179
python -I tools/oa.py [--pass review2] --who <name> batch <field> <v1|v2|...> [--select extra]
python -I tools/oa.py [--pass review2] budget
python -I tools/oa.py [--pass review2] selftest
```
- Without `--pass` the RP-179 behaviour, log and caps are unchanged.
- `--pass review2`: log review2/oa-calls.jsonl; pass cap 0.80; buckets cc|pl|rse|law|daw 0.10 each, all other callers
  share 0.30; floor 0.03.
- `batch`: filter `<field>:v1|...|vN` (N <= 50), per-page 50, expected cost 0.0001; output includes is_retracted,
  publication_date and locations (source, version, doi, landing url) in addition to the compact fields.
- Exit codes 0 / 2 refused / 3 network as before. Key never printed or logged.
