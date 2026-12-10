# Data model: MG-1027

## BoundedOptions
| Field | Default | Rule |
|---|---|---|
| timeoutSeconds | 120 | > 0 |
| maxOut, maxErr | 16 MiB each | bytes kept per stream; 0 allowed |
| cwd | inherit | |
| stdinText / stdinFile | none (empty, closed) | at most one set; both set -> start_failed "both stdin forms given" |
| env | none | added to / replacing in the inherited environment |

## RunKind and result
| Kind | exitCode | out/err | truncated |
|---|---|---|---|
| Exited | child code | full | false |
| OutputCap | child code | up to the limits | true |
| Timeout | none | up to the limits | as happened |
| StartFailed | none | empty | false |

Precedence: Timeout over OutputCap over Exited.

## Registry mapping (MG-1023)
Callers converting to an error use `proc.timeout`, `proc.output_cap`, `proc.start`; Exited with nonzero code is the
caller's decision.
