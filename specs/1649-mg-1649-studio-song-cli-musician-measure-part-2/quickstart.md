# Quickstart: dead sections

1. Build Release and run `ctest -R backlog.cap_0234.ac02_lead_gap_not_dead_section`: expect `song_measure_check dead: OK`.
2. `midigenesis_studio_core studio song dead-sections --input song.mid --json`: exit 0, schema `midigenesis.findings/1`.
