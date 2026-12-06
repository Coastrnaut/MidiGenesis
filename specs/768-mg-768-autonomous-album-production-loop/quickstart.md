# Quickstart (MG-768)

```text
ctest --preset windows-msvc-release -R "^(core\.r6_auto_album_loop|core\.r6_auto_album_locality|cli\.r6_auto_album)$"
midigenesis_ws studio auto album --project {project} --album-brief tests/r6/autonomy/album/albums/planted-duplicate.json --provider mock --budget '{"requests":40,"seconds":3600,"cost_micros":0}' --stop '{}' --seed 1 --json
```

Expected: the planted fault is located and repaired on the located track only; outcome `satisfied`; main unchanged.
Evidence: ctest logs and album decision-log samples under tests/r6/autonomy/album/.
