# Contract: palindrome exact retrograde (MG-3788)

## Parameter

`exact_retrograde` of engine `ra_reversible_palindrome` (version 1): whole number, 0..1, default 0, opt-in, unit
"switch (0 bar-order mirror, 1 exact note retrograde)".

- 0: today's output (generation rows mirrored by bar order).
- 1: the rendered notes pass through `exactRetrograde`.

## exactRetrograde(notes, spanStart, spanEnd)

Offsets from spanStart, span = spanEnd - spanStart. Keeps every note with 2s + d <= span; for each kept note with
2s + d < span adds a note at span - s - d with the same length, pitch and velocity; drops every other note. Output
sorted by start, then pitch. Pure and deterministic.

## Check

CTest `backlog.cap_0504.ac04_exact_retrograde_palindrome` (driver `palindrome_retrograde_check`, pass text
`palindrome_retrograde_check: OK`).
