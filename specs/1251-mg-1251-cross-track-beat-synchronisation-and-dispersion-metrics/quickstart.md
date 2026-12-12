# Quickstart: Cross-track beat synchronisation and dispersion metrics

From the slot root (build token, below-normal priority):

1. Build: `cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmd //c "start /belownormal /wait /b cmake --build --preset agent-ninja-release -j 8 & call exit %^errorlevel%"`
2. Test: the same wrapper with `-DPOOL=test` and `ctest --preset agent-ninja-release -R "^(core[.]literature_beat_sync|mcp[.]literature_metrics|core[.]metric_baseline)$" -j 8 --timeout 900`

Expected: `literature_metrics_check: OK (beat_sync)`; the planted fixture values in data-model.md hold; the catalog
golden lists `rhythm.cross_track_beat_sync`, `rhythm.cross_track_beat_dispersion`.
