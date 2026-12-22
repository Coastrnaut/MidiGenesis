# Contract: control sources

Plan JSON (new brief): `"sources": {"length": "explicit", "meter": "inherited"}`.

generate --prompt, metre line for a genre word: `prompt meter: 3/4 (inherited from the genre word "waltz")`.

Last line: `prompt sources: requested <items>; inherited <items>; defaulted <items>`, items `meter 4/4`, `length 32 bars`,
comma-separated, `none` when empty, an option-set item suffixed ` (--meter)`, ` (--bars)` or ` (--duration)`.
Example: `prompt sources: requested meter 4/4; inherited length 32 bars; defaulted none`.
