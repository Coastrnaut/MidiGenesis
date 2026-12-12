# Research: MG-1079b

## R1 Combined cap scope
- Decision: the profile's combined cap is compared with the sum of this profile's share spend files (spent + reserved)
  plus the request's worst case; the key ring's compiled combined cap stays beside it.
- Rationale: the studio key-ring ledger already holds RC1 spend; comparing a 400 USD study cap with it would refuse the
  study at once. A study's own files measure exactly the study's spend.
- Alternatives: replace `kCombinedCapMicros` in the ring check (rejected: mixes RC1 spend into the study); a separate
  ring ledger per study (rejected: real runs always use the studio ledger).

## R2 Profile share files
- Decision: `budget-<profile_id>-share-<share>.jsonl` beside the key-ring ledger, same line format as the RC1 share files.
- Rationale: keeps RC1 files untouched; profile id is already restricted to `[A-Za-z0-9_-]`, share names to `[a-z0-9_-]`,
  so the name is a safe file name.

## R3 Hard stop
- Decision: `KeyRingSession::setHardStop(utcText, personText)` overrides the compiled hard stop for the session; the
  tool calls it with the profile's `end_utc` when given.
- Rationale: otherwise a 2027 study would hit the RC1 hard stop. Default unchanged keeps byte identity.

## R4 Strict JSON and duplicate keys
- Decision: `Json::parseStrict` (refuses duplicate keys, as MG-1078 `parseAuthorization` uses) plus an explicit field
  list; amounts as strings through `parseUsdMicros`; end through `parseUtcTimestamp`.

## R5 Key labels
- Decision: at run start, a non-removed key-ring key whose label is not in `key_labels` stops the run with
  `budget.profile_key_label`; labels in the profile follow the key-ring label rule (`keyring.bad_label` rule).
- Alternative: filter rollover to listed labels (rejected: changes the key-ring rollover code that MG-871 gated).

## R6 Opening entries
- Decision: the ledger is read only; one strict JSON object per non-empty line; any malformed line stops the run
  (`budget.profile_invalid`, field `ledger`). The tool gives no command to append an opening (owner action).
