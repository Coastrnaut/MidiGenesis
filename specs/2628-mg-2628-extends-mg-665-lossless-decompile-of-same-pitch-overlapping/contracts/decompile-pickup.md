# Contract: `midigenesis mgl decompile` with a pickup (MG-2628)

Input: FILE.mgproj or FILE.mid whose score is pickup-shaped (data-model.md).

Output plan text (stdout or --out), in addition to the unchanged header lines:
- one `PICKUP <length>` line, `<length>` = duration of score bar 0 (for example `PICKUP 1/4`);
- no `METER` line for bar 0; the meter of score bar 1 is written without `AT BAR`, later meters `AT BAR <score bar>`;
- no `GAP_n` section for bar 0; sections start at bar 1;
- `PATCH TRACK <t> BARS 0..<last> { ... }`, notes in bar 0 as `AT BAR 0 BEAT <b>`.

Report: as before, minus the `mgl.decompile.section_fill` note caused by the bar-0 gap. No new code.
Exit codes: unchanged. Non-pickup input: byte-identical output.
