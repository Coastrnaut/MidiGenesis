# Data model: MG-1445

## UnmeasuredAsk (mg_core, in AdherenceBrief)
- `ask`: short name (`mood`, `theme`, `ask`, `role_ranges`, `chromaticism`, `genre`, `scale`, `tempo`, `meter`)
- `source`: `prompt` | `plan` | `brief` | `mgl`
- `requested`: the text of the ask (mood word, theme text, free-text ask, a compact form of the field, MGL value)
- `reason`: why it is unmeasured, in words

## Ask row (output, `asks.items[]`)
- `ask`, `source` (`prompt` | `structure` | `plan` | `brief` | `mgl`), `requested`, `status` (`met` | `not_met` |
  `unmeasured`), `reason` (unmeasured rows only)
- prompt/structure rows: `ask` = the item's constraint; status from `satisfied`, except a key item whose actual starts
  with "not run" → `unmeasured`, reason "the key could not be estimated from the notes"

## Totals (`asks`)
- `met`, `not_met`, `unmeasured`, `total` (= the sum; = number of rows)

## Validation (brief field `asks`)
- array of 1..64 strings, each 1..200 bytes after trimming → else `adherence.brief.type` (not an array of strings) or
  `adherence.brief.value` (count or length)
