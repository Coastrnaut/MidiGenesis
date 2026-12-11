# RP-214 deviation note 001 (2026-12-10, before any case ran)

Protocol: `rp214-seed-sensitivity.md`, fixed at b1e5f72cf. Review answered: `review-rp213-217.md` (findings
214-1..214-5).

Written 2026-12-10 ~21:10 EST by a research writer agent, outcome blind: no run folder, cells file, MidiGenesis-out
content, lane log, rulings file or holdout path was read, and no compile of RP-214 has run. The protocol file is not
edited. This note is its dated deviation note 001; every rule below holds from the first compile on.

## D1. Commands per stratum (214-1, major): fixed

Each stratum uses its own binary (section 4) and only these two commands; the only option that varies is the global
`--seed`:

- **song**: `studio export --input <plan>.mgl --format mid --seed <s> --out <dir> --json`;
- **metric values**: `studio analyze --all --input <plan>.mgl --seed <s> --json` (the plan, not the re-imported .mid,
  so chord-map metrics keep the plan's chord map).

No refinement, humanize, style, critique or other option is passed; every other setting stays at the binary's default.
The run log records each command line as run. For MF and MO this measures the spread of the plain compile of the kept
plan; any later step the MIDI lane applied to its own songs is not part of this spread, and the report says so in one
sentence. If a stratum binary refuses either form, that stratum does not run until a dated deviation note names the
form.

## D2. Determinism plan (214-2, minor): fixed

D: plan D1. MF and MO: the first row in index order that has a kept plan .mgl. Its .mid is exported twice at seed 7101
in two fresh folders and compared byte for byte.

## D3. Median and P90 (214-3, minor): fixed

The median of an even count is the mean of the two middle values. P90 is the nearest-rank value at position
ceil(0.9 x n); for n = 4 (stratum D) that is position 4, the maximum, and the report labels it "P90 (= maximum at
n = 4)". Same for any stratum with n <= 10, where nearest rank gives the maximum.

## D4. Report units (214-4, minor): fixed

"Too few" counts plans (k < 5). "Undefined" and "Failures" count seed runs. The table header says so: "Too few
(plans)", "Undefined (seed runs)", "Failures (seed runs)".

## D5. Which MIDI-lane index commit (214-5, minor): fixed

The MIDI lane's index is read at the commit named in the MIDI-lane close record. If the close record names no commit,
MF and MO wait and a dated deviation note names it before the first compile.

## Disposition table

| Finding | Severity | Disposition |
|---|---|---|
| 214-1 | major | fixed (D1) |
| 214-2 | minor | fixed (D2) |
| 214-3 | minor | fixed (D3) |
| 214-4 | minor | fixed (D4) |
| 214-5 | minor | fixed (D5) |

Counts: 5 findings; fixed 5, deferred 0, rejected 0.
