# Data Model: MG-1362

## ListedClaudeModel (added)
- `retiresAt`: string as the list gives it, at most 64 characters; empty when null or absent.
- `retiresEpoch`: UTC seconds; 0 when empty or unreadable.

## ModelMetadata (added; snapshot JSON keys in brackets)
- `retiresOn` [`retires_on`]: `YYYY-MM-DD` (UTC date of `retiresEpoch`), empty = not stated. Written only when set.
- `lifecycle` [`lifecycle`]: "deprecated" | "retired" | empty (active or not stated). Written only when set.
- `previousRetiresOn` [`previous_retires_on`]: `YYYY-MM-DD` or empty. Written only when set.
- Reading: a value of another type or shape is ignored (empty), never an error. Version stays 1.

## RetirementView (new, Qt-free)
- `state`: not_stated | scheduled | changed | overdue | retired.
- `date`, `previous`: `YYYY-MM-DD` or empty.
- `text`: the screen line (contracts/retirement-view.md).
- Rules, in order: lifecycle retired -> retired; no date -> not_stated; previous set and different -> changed; date
  before today and not retired -> overdue; else scheduled.

## Store transition (deriveAndApply)
- stored same model, stored date non-empty, new date different -> previous = stored date.
- otherwise -> previous empty.
