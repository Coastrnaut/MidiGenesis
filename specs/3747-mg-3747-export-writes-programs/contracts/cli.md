# Contract: MG-3747

## midi-export (chart path)

`midigenesis midi-export FILE.mgchart --dialect D --out F.mid [--no-program-changes] [other MG-3742 options]`

- Default: tracks with a sound program start with `C<ch> <program>` at tick 0 after the track name.
- Standard error: `programs: <track>=<p>; <track>=<p>` (track order) when any were written;
  `programs: none written from SOUND lines (--no-program-changes)` under the opt-out; nothing when none apply.
  Per shared channel: `warning chart.sound.shared_channel: tracks <A> and <B> share channel <N> with programs <x> and <y>; a player uses one program per channel`.
- Standard output summary (MG-3742 line): ` programs=<n>` or ` programs=off` appended.
- `--reader-check`: unchanged.

## MCP chart.export_midi

Input and output schemas unchanged; bytes equal the CLI export without the opt-out. The applied lines' CHART 3
"SOUND writes nothing" warnings are not in its warnings list.
