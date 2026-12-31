# Quickstart: MG-4154

After the build (targets `mg_core_tests`), run:

```text
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -R "^cli\.studio\.album_planned_" -j 8 --timeout 900
```

| AC / FR | Test | Shows | Planted fault rejected |
|---------|------|-------|------------------------|
| AC-1 / FR-001..003 | cli.studio.album_planned_cases | 14 planted cases through add-track; only FX-A2-F (tempo of two) and FX-A3-F (key of two) name a difference | album where the plan was overwritten |
| AC-2 / FR-004 | cli.studio.album_planned_old_album | album stored without `song` opens byte for byte; filled tracks show planned unknown | an entry claiming a planned value for an old filled track |
| AC-3 / FR-005 | cli.studio.album_planned_help | stage help names the KEY line | help without the sentence |
| AC-4 / FR-006 | cli.studio.album_planned_together | stage `plan` list and add-track `plan` carry planned, song version and song values | entry without song version |

By hand: `studio album create --file tests/fixtures/album_stage/planted/album.json`, then
`studio album add-track --mgl tests/fixtures/album_stage/planted/two-4-bpm-fast.mgl --id two --json` shows
`plan.differs = ["tempo"]`, planned 110, song 114.

Result, gate 32 at cd0451833d (from C:/GIT/MidiGenesis-tmp/closeout/reads-nightB4.md, sha256 96d7854de8, MG-4154 T015;
log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log): every test matching album or catalog Passed, among them
cli.studio.album_planned_cases, _old_album, _help and _together (817 to 820) and governance.r6_studio_catalog_docs (4473), so
the catalog pages are current.
