# Contract: `studio lab control` and `studio lab perturb` (MG-919)

Studio family `mg.studio.cli/1`; both hosts. Songless (`--like` and `--input` are SMF files). Side effect `read` (writes
only `--out`). Base revision `none`. Exit codes 0, 1, 2 (usage), 3 (io), 4 (parse: a plan that is not UTF-8), 5
(validation: malformed SMF, refused metre, swap plan with a non-number ENERGY), 7 (output exists).

## lab control

`studio lab control --kind constant|arpeggio|random --like SONG.mid --seed S --out F.mid [--dry-run] --json`

| key | value |
|---|---|
| schema | `mg.lab.control/1` |
| kind, seed | as given (constant = E59 chord) |
| like | {name, sha256} |
| shape | {tempo_usec, metre: [num, den], quarters, bars} |
| notes | control notes written |
| out, sha256, bytes, written | of the written SMF |

## lab perturb

`studio lab perturb --input F.mid --kind displace|transpose-top|jitter --strength 1|2|3 --seed S --out G.mid`
`studio lab perturb --input F.mid --kind swap --plan PLAN.mgl --out G.mid`

| key | value |
|---|---|
| schema | `mg.lab.perturb/1` |
| kind | as given |
| status, outcome | `perturbed` or `not_applicable` |
| level, strength | level 1..3 and the frozen value (null for swap) |
| seed | seed (null for swap) |
| input | {name, sha256}; plan {name, sha256} for swap, else null |
| moved | notes changed (swap: note-ons moved) |
| pair | swap only: {a: {name, type, bars, start}, b: {...}, bar_ticks}, else null |
| out, sha256, bytes, written | of the written SMF; null/0/false when not_applicable |

Errors: unknown kind, strength outside 1..3, missing/invalid seed (non-swap), `--plan` with a non-swap kind or missing
for swap: exit 2.

## Condition-9 keys (read by MG-934, MG-938, MG-930)

control: sha256, out, notes, shape. perturb: status, sha256, out, moved, pair. A real-CLI fixture holds each key.
