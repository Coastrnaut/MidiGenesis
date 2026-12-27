# Contract: screen detail, clips and note source

- `studio screen --references R --score S [--detail] [--clips DIR [--clip-margin 0..4] [--overwrite]]`.
- `--clip-margin` outside 0..4 or without `--clips`: `studio.usage.clips`, exit 2. Existing clip file without `--overwrite`: `studio.output.exists`, exit 7, nothing written.
- `studio export --format package --originality-screen [--originality-screen-detail]`; the detail option without the screen option: `studio.usage.originality_screen`, exit 2.
- Without the new options: output unchanged. Detection, threshold and outcome unchanged. Offline.
