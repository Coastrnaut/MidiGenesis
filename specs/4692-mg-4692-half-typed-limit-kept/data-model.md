# Data Model: A half-typed session limit is never stored as "no limit" (MG-4692)

## Finished number (derived from the typed text)

| Rule | Example accepted | Example refused |
|---|---|---|
| spaces around the text are ignored | " 5 " | "  " |
| digits only for requests and tokens | "12" | "12a", "1e3", "0x1", "+3", "-1" |
| cost: digits, optionally the field's decimal point and 1..decimals digits | "0.25" | "0.", ".", ".5", "0.25001" |
| value within the field's range | "10000" (requests) | "99999999" |
| a zero value only as exactly "0" | "0" | "0.0", "00", ".0" |
| the field's own display of the stored value is not a typed text: unchanged, nothing checked | "0.0000" while 0 is stored | - |

A leading decimal point (".5") is refused as unfinished (the person may be typing "0.5" from the end). The decimal point is the
field's locale point ("," in a comma language).

## Fields

| Object name | Page | Stored setting |
|---|---|---|
| `studioMaxRequests` | Provider studio | `budgetMaxRequests` |
| `studioMaxTokens` | Provider studio | `budgetMaxTotalTokens` |
| `studioMaxCost` | Provider studio | `budgetMaxCost` |
| `providerMaxRequests` | provider panel | `limits.maxRequestsPerSession` |

## Notice N1 state

Shown per field from the refused end of typing until a finished number is stored in that field or the page closes. Never stored.
