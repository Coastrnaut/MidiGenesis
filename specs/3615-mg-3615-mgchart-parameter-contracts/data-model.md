# Data model: MG-3615

## ParameterContractRow (tests/catalog/parameter-contracts.tsv, one per parameter)
| Field | Rule |
|---|---|
| id | registered strategy id; rows sorted by id then parameter order |
| param | parameter name |
| unit | audited unit; never "unspecified" |
| min, max, default | numbers as registered (min < max, min <= default <= max) |
| integer | true/false |
| enabled | true/false; disabled rows are not run |
| fp_min, fp_default, fp_max | output fingerprint prefix (12 hex) or the refusal code |
| effect | changes output, no observable effect on the fixture, refused, or disabled: not run |

## AgreementCase (on-demand TSV, one per case)
id, param, unit, case (min, max, default, below_min, above_max, nan, fraction, missing_equals_default, unknown_name),
value, run, check, edit, agreement (agree, DISAGREE, documented divergence (MG-621 run truncates)).

## PolicyProbe (rows of the same TSV with id "policy")
label, policy JSON, accepted/refused, schema-valid/schema-invalid, verdict (agree, DISAGREE, semantic refusal, scratch
copy touched before refusal).
