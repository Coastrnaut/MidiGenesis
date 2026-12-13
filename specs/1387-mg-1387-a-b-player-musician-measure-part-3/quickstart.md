# Quickstart: matched A/B preview

1. `midigenesis render one.mgproj --ab two.mgproj --out a.wav --out-b b.wav --match-loudness`
2. Read the two gains; play both files in any player.
3. Run it again without `--match-loudness`: both gains are 0.00.

Test: `cli.render.ab_loudness_match` (written, not run in this build phase).
