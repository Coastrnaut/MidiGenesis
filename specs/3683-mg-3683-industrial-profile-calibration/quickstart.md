# Quickstart: MG-3683

1. Write a list file: `001<TAB>C:/GIT/MidiGenesis-tmp/industrial/cli/built/001/song.mgchart` ... (scratchpad only).
2. `midigenesis_studio_core studio chart calibrate list.tsv --out-dir OUT --split-seed 3683 --format .../FORMAT.md --json`
3. Run it twice; compare OUT files byte for byte.
4. Copy OUT/industrial-v2.json to resources/analysis/profiles/, update the manifest sha, rebuild.
5. `studio chart analyze song.mgchart --dialect industrial --weights industrial-v2 --lead-title 001 --json`: the
   composite shows profile_version industrial-v2 and profile_sha256.
6. Send OUT/report.json and OUT/split.tsv to research for review and the freeze signature.
