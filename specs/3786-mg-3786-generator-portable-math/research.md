# Research

## Exponential

Decision: the fdlibm method: `x = k ln 2 + r`, a rational function of `r`, then an exact scaling by `2^k`. Rationale: error below 1 unit
in the last place, only basic operations. Alternative: a table with polynomial (faster, needs a data table).

## Power of two and power

Decision: `exp2(x)` splits off the whole number exactly and takes `exp(fraction * ln 2)`. `pow(x, y)` multiplies for whole `y` up to
64 in size, and is `exp(y * log(x))` otherwise. Rationale: the generators use squares, exponents of -2/3 and 1 and a cooling
factor to a step number; results become ranks, loudness or a comparison with a random number. The error grows with `|y log x|`; up to 40 it is
below 1e-14, which is the bound the spec asks for. Alternative: the full fdlibm power (300 lines for bits that no note shows).
Squares keep today's bits because the system's library is exact there too.

## Functions the system may keep

`sqrt`, `fmod`, `floor`, `nearbyint`, `frexp`, `ldexp`, `fabs` and the rounding functions are exact by IEEE 754 or by definition.

## Reference values

Decision: 60 values computed with 60 decimal digits (Python's `decimal` module) and rounded to the nearest binary64 value, written as
hexadecimal text, as for the sine table. The generator is not a repository script; the method is stated in the file.

## The table

Decision: SHA-256 of the canonical note list per registered strategy at seeds 1, 2 and 2026 with the catalogue's fixture input; the same
for each performance editor on a fixed phrase; one annealing run with an exact score; three whole songs as MIDI. Existing per-system tables
(`tests/fixtures/runtime-pins`) hold statistics and never notes; a note table per system would hide exactly the fault. Alternative: the X1
census (132 songs, already on all systems) covers presets, but not every strategy.

## What the rule covers

`src/generators`, `src/orchestration/specialists`, `src/mgl`, `src/evolution`, `src/midi`. `src/composer` and `src/theory` have only
exact calls today and are added too.
