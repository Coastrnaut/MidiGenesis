# Data model: MG-2808

## StorageStatus (new, core)
| Field | Meaning |
|---|---|
| low | freeBytes known and < minFreeBytes |
| text | status sentence |
| accessible | the same facts for a screen reader ("Storage: ...") |

Inputs: `optional<uint64_t> freeBytes`, `uint64_t minFreeBytes`, `optional<LastSaved{sequence, localTime "HH:mm" or
"yyyy-MM-dd HH:mm"}>`.

## StorageStatusLabel (new, studio)
State: `wasLow` (for the once-per-crossing message). Probe: `std::function<std::optional<uint64_t>()>`.
