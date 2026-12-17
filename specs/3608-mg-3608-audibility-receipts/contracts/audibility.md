# Contract: studio audibility plan | receipt | check (MG-3608)

Exit codes: 0 ok (verdicts in `result.outcome`), 2 usage (`studio.usage.audibility`), 3 io (`studio.io.audibility`),
4 parse (`studio.parse.audibility`), 5 validation (`studio.validation.audibility`), 7 refused
(`studio.refused.audibility.permit|root|lease`).

## Files

**Cell** `mg.audibility.cell/1` (closed): `template {rpp_sha256, fx_state_sha256, reaper_version}`, `title`,
`mix_sha256`, `track`, `key` (written, 0..127), `trigger` (0..127), `velocity` (1..127), `gate_s` (0..60], `gate_ticks` (optional, >= 0; written by check and probe-cells),
`cc {cc7, cc11, bend (0..16383), cc11_curve [[seconds after the attack, value]...], cc11_plateau_s}` (null = not set /
unknown), `keyswitch` (key or null). Id = sha256 of the canonical (sorted-key, compact) JSON.
**Cell list** `mg.audibility.cells/1`: `{schema, cells: [...]}`; duplicate cells collapse.
**Setup** `mg.audibility.setup/1`: `{schema, template, title, mix_sha256, lanes: {track: {shift, keyswitches?}}}`;
trigger = key + shift; keyswitch = the last note on the track at or before the attack whose trigger is listed.
**Permit** `mg.audibility.permit/1` (minted by the operator): `{schema, offline: true, expires_utc, cells_sha256,
cell_count, template_sha256}`; its file sha256 goes in `MG_AUDIBILITY_PERMIT`; expiry later than now and at most 2 h
ahead.
**Identity of kit and mix folders**: sha256 of `<name>\t<sha256>\n` lines of the present files in name order (kit:
fx-funk2.tsv, kset.tsv, levels.tsv; mix: delay.txt, fxset.tsv, gain.tsv, lowcut.tsv).
**Measurement** `mg.audibility.measurement/1` (written by the Lua script): `{schema, cell_id, wav, repeats [..],
render {origin_s, attack_s, end_s, sample_rate, channels, reaper_version, permit_sha256}, readback {emitted_key,
emitted_velocity, time_error_s, problems [..]}}`, beside `fx-state.tsv` (track, plug-in and parameter values right
before the render; the receipt's `render.session_fx_sha256`, required). Recorded evidence instead holds `recorded {peak_dbfs,
rendered_after_attack_s, preroll_peak_dbfs?, momentary_lufs (array or null), rail_samples}` and `source`.
**Rule** `mg.audibility.rule/2`: `peak_above_dbfs` -60, `momentary_max_min_lufs` -55, `frame_above_lufs` -60,
`frames_min` 3, `window_min_s` 0.4, `block_s` 0.4, `hop_s` 0.1, `preroll_max_dbfs` -60 (owner decision 110 defaults; window
of owner decision 138: attack .. attack + max(gate, window_min_s)). Rule version 1 (`window_cap_s` 3, window min(gate, 3 s))
is refused as a rule file; its receipts stay distinguishable by `schema_version` 1 and `rule.schema`.
**Receipt** `mg.audibility.receipt/1`, `schema_version` 2 (1 before decision 138): `cell_id, cell, setup {rpp_sha256, fx_state_sha256,
reaper_version}, pins {probe_binary_sha256 (the measuring binary; null = unpinned), probe_script_sha256 | null, rule,
kit_sha256, project_sha256, reaper_version, mix_sha256}, measured_from (wav|recorded), wav_sha256, render, window {from: attack, length_s, gate_s, min_s, rule},
levels {peak_dbfs, silent, preroll_peak_dbfs, rail_samples, rendered_after_attack_s, momentary_lufs, max_momentary_lufs,
frames_above}, repeat {n, peak_spread_db, momentary_max_spread_db} | null, rule, verdict, reasons, scope, created_utc`.
Stored at `receipts/<first 16 hex digits of cell_id>/<sha256 of the body without created_utc>.json`; never overwritten. Readers ignore unknown
fields (later stages add fields under a new schema_version).

## Commands

- `studio audibility probe-cells PROBES --cells OUT [--overwrite]`: PROBES is `mg.audibility.probes/1`:
  `{schema, probes: [{title, midi, setup, track, key, tick, length?, velocities: [1..127], control?}]}` (paths relative to
  the probe file). Result `{outcome: listed, cells, probes: [{title, track, key, trigger, tick, velocity, role
  (target|control), gate_s, cell_id}]}`.
- `studio audibility plan CELLS --template RPP --kit DIR --mix DIR --permit FILE --root DIR [--dry-run]`: checks per
  the spec; writes `<root>/plan.json`, `<root>/jobs.tsv` and `<root>/jobs/<cell id>/` (cell.json plus the title's mix
  files). Result `{outcome: planned, cells, template_sha256, fx_state_sha256, permit_sha256}`.
- `studio audibility receipt --root DIR [--receipts DIR] [--rule FILE]`: every `jobs/<id>/measurement.json`; result
  `{outcome: receipted, pass, fail, unavailable, created, rule, receipts: [{cell_id, track, trigger, velocity, verdict,
  reasons, receipt, created}]}`.
- `studio audibility check CANDIDATE --parent PARENT --setup SETUP --receipts DIR [--cells OUT [--overwrite]]`: result
  `{outcome: ok|refused, new_low_notes, proven, refused, cells, invalid_receipts, notes: [{track, tick, key, velocity,
  parent_min, cell_id, status, reason?}]}`. Reasons: no receipt for this cell | receipt only on a different template |
  receipt only on a different kit/FX state | receipt only on a different REAPER version | no passing receipt | receipts disagree.
- `studio audibility check --keys KEYS --receipts DIR [--setup SETUP]` (owner decision 140, key cells; scope from the Codex
  review): KEYS `{schema: mg.audibility.keys/1, cells: [{title, track, key, velocity, mix_sha256, shift, cc7, cc11,
  keyswitch, gate_ticks?}]}` (cc7, cc11 and keyswitch may be null = no controller event before the attack / no keyswitch, but
  must be present; `gate_ticks` is optional, owner decision 141: given, the receipt's cell must have been measured at that
  gate within +-1 tick, so a longer-gate receipt never clears a shorter note; absent, the gate is not asked about).
  Probe entries of `probe-cells` take an optional `gate_ticks` (>= 1) to probe the note held for that many ticks. A key cell is proven only by a receipt of the same title, track, written key and velocity (on the setup's
  template when given) that pins the probe binary, rule version, kit, REAPER version and mix, and matches the stated
  context exactly: mix sha, trigger shift, CC7 and CC11 at the attack, keyswitch, and the gate when asked. A receipt does not
  establish any other gate, shift, controller state, articulation or mix. Result rows `{title, track, key, velocity,
  status: proven|refused, receipts, reason?}`. Reasons: no receipt for this key cell | the key cell does not state its
  context | receipt only on a different template, kit/FX state or REAPER version | no receipt pins ... | receipt only for a
  different mix | trigger shift | gate | CC7 at the attack | CC11 at the attack | keyswitch (articulation) | no passing
  receipt (verdict, or repeat renders more than 1 dB apart) | receipts disagree for this key cell.

**Momentary frames.** One 0.4 s block ending at attack + k x 0.1 s for k = 1 .. floor(window / 0.1 s): a 0.4 s window has 4
frames. The first blocks reach back up to 0.3 s before the attack, so a measured pre-roll of at least block - hop (0.3 s)
at or below `preroll_max_dbfs` is required (else `unavailable`). A neighbour's tail ringing into the window makes the
pre-roll loud and the cell `unavailable`; the probe renders the probed note alone, so nothing else starts inside the window.

## Running the probe in REAPER (Music session)

1. `QUIET` absent, no other REAPER running. Working root, for example `C:/GIT/MidiGenesis-tmp/funk/music-work/cal`.
2. `studio audibility check` (writes `--cells`), or write a cell list of synthetic probes by hand.
3. The operator writes the permit and sets `MG_AUDIBILITY_PERMIT`; run `studio audibility plan`.
4. Set `MG_ROOT` to the root (and optionally `MG_AUDIBILITY_REPEATS`, `KIT_WAIT`), then start REAPER with the pinned
   config: `reaper.exe -cfgfile <cfg>/reaper.ini -newinst -nosplash -new tools/daw/audibility_probe.lua`. It quits when
   `done.flag` is written; `refused.txt` explains a refusal; `stop-now` in the root stops after the current cell.
5. `studio audibility receipt --root <root>`, then `studio audibility check` again.
