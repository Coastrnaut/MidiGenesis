# CLI contract: mg_evidence kit verify/packet (MG-1045)

Envelope `mg.evidence.cli/1`; exits 0, 2 usage, 3 io, 5 findings, 7 refused.

| Command | Result | Notes |
|---|---|---|
| `kit check --base FILE --output FILE --locks FILE --out FILE [--case ID]` | `mg.kit.check/1` | missing `--output` file means "no output": E = E_max |
| `kit compare --product FILE --oracle FILE --out FILE` | `mg.kit.compare/1` | exit 5 on any mismatch or missing case |
| `kit paired --plan FILE --results FILE --arm-a ID --arm-b ID [--outcome FIELD] --out FILE` | `mg.kit.paired/1` | `--outcome` only a boolean field of `mg.kit.check/1` |
| `kit packet --pairs FILE --seed N --out DIR --key FILE` | listener folder + key | 7 `key_inside_packet`, `pair_unmatched`, `range`; 5 `label_leak` |
