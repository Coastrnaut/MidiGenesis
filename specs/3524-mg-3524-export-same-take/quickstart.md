# Quickstart: MG-3524

Build `mg_core_tests midigenesis_ws` (token). Then:
```
midigenesis_ws studio export --project p --format mid --export-report --out D --json
midigenesis_ws studio export verify --file D/song.mid --json     # pair same_take, exit 0
copy an older D-old/song.mid.export_report.json over D/song.mid.export_report.json
midigenesis_ws studio export verify --file D/song.mid --json     # exit 5 studio.validation.export_pair_mixed
```
Tests: `ctest -R "^backlog\.mg3524\."` plus the export tests (`export|r6_studio_album_export|cap_0177`).
