# Data model: A script run says what stays

No stored data changes.

**Script run (in memory)**, new:

| Field | Meaning |
|---|---|
| changed lines | number of lines after which a branch had another newest version |
| newest versions | per changed branch, its newest version after the last such line |

**Result of a failed transcript write**: the usual result; `transcript.written` is false, `bytes` and `sha256` describe the text that couldn't be stored.
