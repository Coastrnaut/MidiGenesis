# w4-s32 missing and partly done ideas

Source: screening-redteam-C10.csv (1737 lines, all read). Most included works repeat points already inventoried from C10.json and review-round5-C10.json; rows keep both citations.

## Privacy of AI requests
- R-IDEA-23200 (partly done): test sanitised payloads against an inference or re-identification check; only surface redaction is tested.
- R-IDEA-23202 (partly done): restrict each allowlisted host to its API paths and audit user-content endpoints; redirects are already refused.

## Consent
- R-IDEA-23205 (partly done): audit every consent surface for equal prominence and neutral wording; default-deny on the consent dialog is tested.

## Literature process
- R-IDEA-23209 (missing): read in full the C10 works flagged for full-text reading, or record why not.
