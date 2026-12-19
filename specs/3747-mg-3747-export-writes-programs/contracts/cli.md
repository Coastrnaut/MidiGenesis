# Contract: MG-3747

## midi-export (chart path)

`midigenesis midi-export FILE.mgchart --dialect D --out F.mid [--sound-programs] [other MG-3742 options]`

- Default: tracks with a sound program start with `C<ch> <program>` at tick 0 after the track name.
- Standard error: `programs: <track>=<p>; <track>=<p>` (track order) when any were written;
  nothing when none is written.
  Per shared channel: `warning chart.sound.shared_channel: tracks <A> and <B> share channel <N> with programs <x> and <y>; a player uses one program per channel`.
- Standard output summary (MG-3742 line): ` programs=<n>` appended (0 without `--sound-programs` unless LANE programs apply).
- `--reader-check`: unchanged.

## MCP chart.export_midi

Input and output schemas unchanged; bytes equal the CLI export without `--sound-programs`. The applied lines' CHART 3
"SOUND writes nothing" warnings are not in its warnings list.
