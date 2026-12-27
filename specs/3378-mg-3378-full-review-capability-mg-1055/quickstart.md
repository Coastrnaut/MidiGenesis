# Quickstart: MG-3378
Build mg_core_tests, then `ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(backlog\.mg_3378\.ac01_(playing|hanging|planted)|analysis\.playing_(report|articulation)|core\.inspector_findings|backlog\.cap_0541\.ac01_import_map_names_source_track)$"`.
Expected: new cases print `OK`; the existing ones pass with the one regenerated golden.
