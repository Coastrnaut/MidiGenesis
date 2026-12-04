# Test layout: core_standalone (no Qt, proves MG-009 boundary) + QtTest suites per module. Every test program is
# declared with mg_test_program(<runner> <name> ...) and linked into one of three runners (mg_core_tests, mg_qt_tests,
# mg_studio_tests); see tests/cmake/MidiGenesisTestRunners.cmake.
include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/MidiGenesisTestRunners.cmake")
set(MG_FIXTURE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/fixtures")
# MG-639: compiler cache and Qt code-generation guard checks (script mode).
include("${CMAKE_CURRENT_SOURCE_DIR}/build.cmake")

mg_test_program(mg_core_tests core_standalone_check core_standalone/main.cpp)
target_link_libraries(core_standalone_check PRIVATE mg_core)
mg_apply_flags(core_standalone_check)
add_test(NAME core.standalone COMMAND mg_core_tests core_standalone_check)

# MG-147+: Qt-free MGL check, built and run in every preset including the core-only one.
mg_test_program(mg_core_tests mgl_core_check core_standalone/mgl_check.cpp)
target_link_libraries(mgl_core_check PRIVATE mg_core)
mg_apply_flags(mgl_core_check)
add_test(NAME core.mgl_standalone COMMAND mg_core_tests mgl_core_check)
set_tests_properties(core.mgl_standalone PROPERTIES PASS_REGULAR_EXPRESSION "mgl_check: OK")
# MG-619: Qt-free MGL plan lint (rule fixtures, pilot P0/P1a classes, clean lab plans, corpus baseline; every preset).
mg_test_program(mg_core_tests mgl_lint_check core_standalone/mgl_lint_check.cpp)
target_link_libraries(mgl_lint_check PRIVATE mg_core)
mg_apply_flags(mgl_lint_check)
add_test(NAME core.mgl_lint COMMAND mg_core_tests mgl_lint_check "${MG_FIXTURE_DIR}/mgl")
set_tests_properties(core.mgl_lint PROPERTIES PASS_REGULAR_EXPRESSION "mgl_lint_check: OK")
# MG-620: Qt-free harmony-aware themes (theme/loop warning, FOLLOW HARMONY snap/transpose, lint alignment; every preset).
mg_test_program(mg_core_tests mgl_theme_follow_check core_standalone/mgl_theme_follow_check.cpp)
target_link_libraries(mgl_theme_follow_check PRIVATE mg_core)
mg_apply_flags(mgl_theme_follow_check)
add_test(NAME core.mgl_theme_follow COMMAND mg_core_tests mgl_theme_follow_check "${MG_FIXTURE_DIR}")
set_tests_properties(core.mgl_theme_follow PROPERTIES PASS_REGULAR_EXPRESSION "mgl_theme_follow_check: OK")

# MG-637: Qt-free plan directive realization (ENERGY TO, VARIATION, DEVELOPMENT realized; VOICING/CADENCE and no-effect
# cases warn in compile, preview and lint; locks; byte identity); every preset including the core-only one.
mg_test_program(mg_core_tests mgl_directives_check core_standalone/mgl_directives_check.cpp)
target_link_libraries(mgl_directives_check PRIVATE mg_core)
mg_apply_flags(mgl_directives_check)
add_test(NAME core.mgl_directives COMMAND mg_core_tests mgl_directives_check "${MG_FIXTURE_DIR}")
set_tests_properties(core.mgl_directives PROPERTIES PASS_REGULAR_EXPRESSION "mgl_directives_check: OK")
# MG-637 follow-up (research mismatch item 14): section TENSION and harmony CADENCE realized in ENGINE notes (exact
# oracle, measured tonal tension proxy over fixed seeds, cadence arrival/approach/bass root, remaining no-effect cases).
mg_test_program(mg_core_tests mgl_tension_cadence_check core_standalone/mgl_tension_cadence_check.cpp)
target_link_libraries(mgl_tension_cadence_check PRIVATE mg_core)
mg_apply_flags(mgl_tension_cadence_check)
add_test(NAME core.mgl_tension_cadence COMMAND mg_core_tests mgl_tension_cadence_check)
set_tests_properties(core.mgl_tension_cadence PROPERTIES PASS_REGULAR_EXPRESSION "mgl_tension_cadence_check: OK")

# MG-637 follow-up (research mismatch item 14, song-engine path): declared section tension carried by gen::FormSection from
# MGL sections and plans and realized by composeSong (neutral byte identity, measured tonal tension proxy, bass on chord changes).
mg_test_program(mg_core_tests song_tension_check core_standalone/song_tension_check.cpp)
target_link_libraries(song_tension_check PRIVATE mg_core)
mg_apply_flags(song_tension_check)
add_test(NAME core.song_tension COMMAND mg_core_tests song_tension_check)
set_tests_properties(core.song_tension PROPERTIES PASS_REGULAR_EXPRESSION "song_tension_check: OK")

# MG-621: chord-aware melody engines (chord_snap, contour span, 3/4 cadence fold, DENSITY sustain mode and strong-beat
# warning, fractional integer parameter refusal); Qt-free, every preset including the core-only one.
mg_test_program(mg_core_tests chord_aware_engines_check core_standalone/chord_aware_engines_check.cpp)
target_link_libraries(chord_aware_engines_check PRIVATE mg_core)
mg_apply_flags(chord_aware_engines_check)
add_test(NAME core.chord_aware_engines COMMAND mg_core_tests chord_aware_engines_check)
set_tests_properties(core.chord_aware_engines PROPERTIES PASS_REGULAR_EXPRESSION "chord_aware_engines_check: OK")

# MG-636: Qt-free engine robustness (measured limits, fallback chain, announced per-section fallback; every preset).
mg_test_program(mg_core_tests engine_robustness_check core_standalone/engine_robustness_check.cpp)
target_link_libraries(engine_robustness_check PRIVATE mg_core)
mg_apply_flags(engine_robustness_check)
add_test(NAME core.engine_robustness COMMAND mg_core_tests engine_robustness_check "${MG_FIXTURE_DIR}/mgl")
set_tests_properties(core.engine_robustness PROPERTIES TIMEOUT 600 PASS_REGULAR_EXPRESSION "engine_robustness_check: OK")

# MG-629: Qt-free album layer (schema, readings, arc template with margin, sequencing, persistence, export; every preset).
mg_test_program(mg_core_tests album_check core_standalone/album_check.cpp)
target_link_libraries(album_check PRIVATE mg_core)
mg_apply_flags(album_check)
add_test(NAME core.album COMMAND mg_core_tests album_check "${MG_FIXTURE_DIR}/album")
set_tests_properties(core.album PROPERTIES PASS_REGULAR_EXPRESSION "album_check: OK")
# MG-630: cross-track album metrics (motif recurrence in four forms, energy/tempo/density curves; every preset).
mg_test_program(mg_core_tests album_metrics_check core_standalone/album_metrics_check.cpp)
target_link_libraries(album_metrics_check PRIVATE mg_core)
mg_apply_flags(album_metrics_check)
add_test(NAME core.album_metrics COMMAND mg_core_tests album_metrics_check "${MG_FIXTURE_DIR}/album")
set_tests_properties(core.album_metrics PROPERTIES PASS_REGULAR_EXPRESSION "album_metrics_check: OK")
# MG-623: Qt-free song-level metrics (known-answer fixtures for fit, contrast, hook, energy; registry kinds; every preset).
mg_test_program(mg_core_tests song_metrics_check core_standalone/song_metrics_check.cpp)
target_link_libraries(song_metrics_check PRIVATE mg_core)
mg_apply_flags(song_metrics_check)
add_test(NAME core.song_metrics COMMAND mg_core_tests song_metrics_check)
set_tests_properties(core.song_metrics PROPERTIES PASS_REGULAR_EXPRESSION "song_metrics_check: OK")

# MG-483 (extended by MG-484): Qt-free provider profile and role routing check (every preset incl. core-only).
mg_test_program(mg_core_tests provider_routing_check core_standalone/provider_routing_check.cpp)
target_link_libraries(provider_routing_check PRIVATE mg_core)
mg_apply_flags(provider_routing_check)
add_test(NAME core.provider_routing COMMAND mg_core_tests provider_routing_check)
set_tests_properties(core.provider_routing PROPERTIES PASS_REGULAR_EXPRESSION "provider_routing_check: OK")
# MG-587: Qt-free one-step Claude connect decisions (scripted mock models port; every preset incl. core-only).
mg_test_program(mg_core_tests claude_connect_check core_standalone/claude_connect_check.cpp)
target_link_libraries(claude_connect_check PRIVATE mg_core)
mg_apply_flags(claude_connect_check)
add_test(NAME core.claude_connect COMMAND mg_core_tests claude_connect_check)
set_tests_properties(core.claude_connect PROPERTIES PASS_REGULAR_EXPRESSION "claude_connect_check: OK")
# MG-588: Qt-free automatic provider parameters (derivation, family table, overrides; every preset incl. core-only).
mg_test_program(mg_core_tests model_parameters_check core_standalone/model_parameters_check.cpp)
target_link_libraries(model_parameters_check PRIVATE mg_core)
mg_apply_flags(model_parameters_check)
add_test(NAME core.model_parameters COMMAND mg_core_tests model_parameters_check)
set_tests_properties(core.model_parameters PROPERTIES PASS_REGULAR_EXPRESSION "model_parameters_check: OK")
# MG-618: Qt-free hard gate reasons (every reason, PROGRAM-resolved and named ranges, REGISTER, per-track cap).
mg_test_program(mg_core_tests gate_reasons_check core_standalone/gate_reasons_check.cpp)
target_link_libraries(gate_reasons_check PRIVATE mg_core)
mg_apply_flags(gate_reasons_check)
add_test(NAME core.gate_reasons COMMAND mg_core_tests gate_reasons_check)
set_tests_properties(core.gate_reasons PROPERTIES PASS_REGULAR_EXPRESSION "gate_reasons_check: OK")
# MG-648 (R6-027): Qt-free export drop report (planted tempo/key/chord-length/duplicate/overlap items, MIDI overlap fix,
# sidecar, manifest hash, structure check, repeat identity, missing-item detection).
mg_test_program(mg_core_tests r6_export_drop_report_check core_standalone/r6_export_drop_report_check.cpp)
target_link_libraries(r6_export_drop_report_check PRIVATE mg_core)
mg_apply_flags(r6_export_drop_report_check)
add_test(NAME core.r6_export_drop_report COMMAND mg_core_tests r6_export_drop_report_check)
set_tests_properties(core.r6_export_drop_report PROPERTIES PASS_REGULAR_EXPRESSION "r6_export_drop_report_check: OK")
# MG-357..MG-361: Qt-free durable orchestration task model check (every preset incl. core-only).
mg_test_program(mg_core_tests orchestration_tasks_check core_standalone/orchestration_tasks_check.cpp)
target_link_libraries(orchestration_tasks_check PRIVATE mg_core)
mg_apply_flags(orchestration_tasks_check)
add_test(NAME core.orchestration_tasks COMMAND mg_core_tests orchestration_tasks_check)
set_tests_properties(core.orchestration_tasks PROPERTIES PASS_REGULAR_EXPRESSION "orchestration_tasks_check: OK")
# MG-361: per-role MCP tool sets and role context (links mg_mcp; every preset incl. core-only).
mg_test_program(mg_core_tests role_tools_check core_standalone/role_tools_check.cpp)
target_link_libraries(role_tools_check PRIVATE mg_mcp)
mg_apply_flags(role_tools_check)
add_test(NAME core.role_tools COMMAND mg_core_tests role_tools_check)
set_tests_properties(core.role_tools PROPERTIES PASS_REGULAR_EXPRESSION "role_tools_check: OK")
# MG-611: role tool sets v2, song tools, tool-use prompts and the tool path of role tasks (mock providers only).
mg_test_program(mg_core_tests role_tool_use_check core_standalone/role_tool_use_check.cpp)
target_link_libraries(role_tool_use_check PRIVATE mg_mcp)
mg_apply_flags(role_tool_use_check)
add_test(NAME core.role_tool_use COMMAND mg_core_tests role_tool_use_check)
set_tests_properties(core.role_tool_use PROPERTIES PASS_REGULAR_EXPRESSION "role_tool_use_check: OK")
# MG-614: generation specialists in the AI song session (per-track windows, guard facts, fair budget; mock only).
mg_test_program(mg_core_tests specialist_roles_check core_standalone/specialist_roles_check.cpp)
target_link_libraries(specialist_roles_check PRIVATE mg_mcp)
mg_apply_flags(specialist_roles_check)
add_test(NAME core.specialist_roles COMMAND mg_core_tests specialist_roles_check)
set_tests_properties(core.specialist_roles PROPERTIES PASS_REGULAR_EXPRESSION "specialist_roles_check: OK")
# MG-611 follow-up: resumable role tool loops (stable loop ids, replay, unknown-outcome decision, budget carry-over).
mg_test_program(mg_core_tests role_loop_resume_check core_standalone/role_loop_resume_check.cpp)
target_link_libraries(role_loop_resume_check PRIVATE mg_core)
mg_apply_flags(role_loop_resume_check)
add_test(NAME core.role_tool_loop_resume COMMAND mg_core_tests role_loop_resume_check)
set_tests_properties(core.role_tool_loop_resume PROPERTIES PASS_REGULAR_EXPRESSION "role_loop_resume_check: OK")
# Orchestration headers in one translation unit: coordinator (MG-218) and durable sessions (MG-359) coexist.
mg_test_program(mg_core_tests orchestration_headers_check core_standalone/orchestration_headers_check.cpp)
target_link_libraries(orchestration_headers_check PRIVATE mg_core)
mg_apply_flags(orchestration_headers_check)
add_test(NAME core.orchestration_headers COMMAND mg_core_tests orchestration_headers_check)
set_tests_properties(core.orchestration_headers PROPERTIES PASS_REGULAR_EXPRESSION "orchestration_headers_check: OK")

# MG-182+: Qt-free MCP tool-service check (protocol, registry, server, workspace), every preset incl. core-only.
mg_test_program(mg_core_tests mcp_core_check core_standalone/mcp_check.cpp)
target_link_libraries(mcp_core_check PRIVATE mg_mcp)
target_compile_definitions(mcp_core_check PRIVATE MG_FIXTURE_DIR="${MG_FIXTURE_DIR}" MG_DOCS_DIR="${PROJECT_SOURCE_DIR}/docs")
mg_apply_flags(mcp_core_check)
add_test(NAME core.mcp_standalone COMMAND mg_core_tests mcp_core_check)
set_tests_properties(core.mcp_standalone PROPERTIES PASS_REGULAR_EXPRESSION "mcp_check: OK")

# MG-622: Qt-free anti-gaming melody guards (core table, measures, guarded ranking, evolve tools; every preset incl. core-only).
mg_test_program(mg_core_tests melody_guards_check core_standalone/melody_guards_check.cpp)
target_link_libraries(melody_guards_check PRIVATE mg_mcp)
target_compile_definitions(melody_guards_check PRIVATE MG_FIXTURE_DIR="${MG_FIXTURE_DIR}" MG_DOCS_DIR="${PROJECT_SOURCE_DIR}/docs")
mg_apply_flags(melody_guards_check)
add_test(NAME core.melody_guards COMMAND mg_core_tests melody_guards_check)
set_tests_properties(core.melody_guards PROPERTIES PASS_REGULAR_EXPRESSION "melody_guards_check: OK")
# MG-635: Qt-free genre presets check (pop, rock, lofi_hiphop, rnb, trap: sources, calibrated bands, weight profiles,
# gate-passing compose and MGL fixtures; every preset incl. core-only).
mg_test_program(mg_core_tests genre_presets_check core_standalone/genre_presets_check.cpp)
target_link_libraries(genre_presets_check PRIVATE mg_core)
target_compile_definitions(genre_presets_check PRIVATE MG_FIXTURE_DIR="${MG_FIXTURE_DIR}" MG_DOCS_DIR="${PROJECT_SOURCE_DIR}/docs")
mg_apply_flags(genre_presets_check)
add_test(NAME core.genre_presets COMMAND mg_core_tests genre_presets_check)
set_tests_properties(core.genre_presets PROPERTIES PASS_REGULAR_EXPRESSION "genre_presets_check: OK")
# MG-634: Qt-free prompt alias resolver and weights for every preset (acceptance words, announced fallback, negative
# cases, table invariants, reachability and weight coverage; every preset incl. core-only).
mg_test_program(mg_core_tests preset_aliases_check core_standalone/preset_aliases_check.cpp)
target_link_libraries(preset_aliases_check PRIVATE mg_core)
mg_apply_flags(preset_aliases_check)
add_test(NAME core.preset_aliases COMMAND mg_core_tests preset_aliases_check)
set_tests_properties(core.preset_aliases PROPERTIES PASS_REGULAR_EXPRESSION "preset_aliases_check: OK")
# MG-647 (R6-010): Qt-free objective-conflict diagnostic, one unknown policy for every ranker, Chebyshev and weight-sweep
# rankers (synthetic pools with known tau, fronts and missingness; every preset incl. core-only).
foreach(_r6 IN ITEMS objective_conflict chebyshev unknown_policy)
    mg_test_program(mg_core_tests r6_${_r6}_check core_standalone/r6_${_r6}_check.cpp)
    target_link_libraries(r6_${_r6}_check PRIVATE mg_core)
    mg_apply_flags(r6_${_r6}_check)
    add_test(NAME core.r6_${_r6} COMMAND mg_core_tests r6_${_r6}_check)
    set_tests_properties(core.r6_${_r6} PROPERTIES PASS_REGULAR_EXPRESSION "r6_${_r6}_check: OK")
endforeach()
# MG-064 fix (research RP-164 X8): the prompt compiler reads the stated key of all 30 MG-286 tuning prompts (spelled and
# hyphenated accidentals, bare tonic after "in" = major), refuses false positives, announces the default key, and keeps
# every key the Round 1 grammar read.
mg_test_program(mg_core_tests prompt_key_check core_standalone/prompt_key_check.cpp)
target_link_libraries(prompt_key_check PRIVATE mg_core)
mg_apply_flags(prompt_key_check)
add_test(NAME core.prompt_key COMMAND mg_core_tests prompt_key_check "${PROJECT_SOURCE_DIR}")
set_tests_properties(core.prompt_key PROPERTIES PASS_REGULAR_EXPRESSION "prompt_key_check: OK")
# MG-064 tempo fix (research RP-164 X8): the prompt compiler reads stated tempi in every documented phrasing (units,
# "tempo N", ranges -> midpoint), refuses years/"808"/track numbers, announces the default tempo, and keeps every tempo
# the Round 1 grammar read from a whole number.
mg_test_program(mg_core_tests prompt_tempo_check core_standalone/prompt_tempo_check.cpp)
target_link_libraries(prompt_tempo_check PRIVATE mg_core)
mg_apply_flags(prompt_tempo_check)
add_test(NAME core.prompt_tempo COMMAND mg_core_tests prompt_tempo_check "${PROJECT_SOURCE_DIR}")
set_tests_properties(core.prompt_tempo PROPERTIES PASS_REGULAR_EXPRESSION "prompt_tempo_check: OK")
# MG-622 measuring tool (evidence, not a test): cookbook-style lead sweep with guards on and off.
mg_test_program(mg_core_tests melody_guard_sweep tools/melody_guard_sweep.cpp)
target_link_libraries(melody_guard_sweep PRIVATE mg_core)
mg_apply_flags(melody_guard_sweep)

# MG-102 / research mismatch item 10 (C08): MusicXML writes tempo and key changes; what it cannot write is reported
# (fidelity report), and scores without such changes keep their pinned output hashes. Qt-free, every preset.
mg_test_program(mg_core_tests musicxml_fidelity_core_check core_standalone/musicxml_fidelity_check.cpp)
target_link_libraries(musicxml_fidelity_core_check PRIVATE mg_core)
mg_apply_flags(musicxml_fidelity_core_check)
add_test(NAME core.musicxml_fidelity_standalone COMMAND mg_core_tests musicxml_fidelity_core_check)
set_tests_properties(core.musicxml_fidelity_standalone PROPERTIES PASS_REGULAR_EXPRESSION "musicxml_fidelity_check: OK")

# MG-195: MusicXML returned by the export.musicxml MCP tool validates against the vendored MusicXML 4.0 XSD (every preset).
mg_test_program(mg_core_tests mcp_export_dump tools/mcp_export_dump.cpp)
target_link_libraries(mcp_export_dump PRIVATE mg_mcp)
mg_apply_flags(mcp_export_dump)
add_test(NAME mcp.export_musicxml_xsd
    COMMAND ${CMAKE_COMMAND} "-DDUMP=$<TARGET_FILE:mg_core_tests>" "-DPROGRAM=mcp_export_dump" "-DXSD=${MG_FIXTURE_DIR}/musicxml/xsd-4.0"
            "-DSCRIPT=${PROJECT_SOURCE_DIR}/scripts/validate_musicxml.ps1" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/mcp_musicxml_xsd"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/mcp_musicxml_xsd_test.cmake")
set_tests_properties(mcp.export_musicxml_xsd PROPERTIES PASS_REGULAR_EXPRESSION "mcp_musicxml_xsd: OK")
# MG-195: only export.render can be granted on the command line; anything else is a usage error (exit 2, nothing on stdout).
add_test(NAME mcp.stdio_bad_grant
    COMMAND ${CMAKE_COMMAND} -DEXE=$<TARGET_FILE:midigenesis_mcp> -DINPUT=${MG_FIXTURE_DIR}/mcp/interop/modern_2026-07-28.in.jsonl
            "-DSERVER_ARGS=--grant|shell.exec" -DEXPECT_EXIT=2 -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/mcp_stdio_test.cmake")
# MG-197: resources and prompts over stdio (2026-07-28): lists, reads, refusals, prompt injection escaped, unsupported methods.
add_test(NAME mcp.stdio_resources
    COMMAND ${CMAKE_COMMAND} -DEXE=$<TARGET_FILE:midigenesis_mcp> -DVERSION=${PROJECT_VERSION} -DSERVER_ARGS=--verbose -DMIN_STDERR_LINES=3
            -DINPUT=${MG_FIXTURE_DIR}/mcp/interop/resources_2026-07-28.in.jsonl
            -DEXPECTED=${MG_FIXTURE_DIR}/mcp/interop/resources_2026-07-28.expected.jsonl -DEXPECT_LINES=12
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/mcp_stdio_test.cmake")
# MG-196: project.mutate can never be granted on the command line.
add_test(NAME mcp.stdio_grant_project_mutate
    COMMAND ${CMAKE_COMMAND} -DEXE=$<TARGET_FILE:midigenesis_mcp> -DINPUT=${MG_FIXTURE_DIR}/mcp/interop/modern_2026-07-28.in.jsonl
            "-DSERVER_ARGS=--grant|project.mutate" -DEXPECT_EXIT=2 -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/mcp_stdio_test.cmake")

# MG-184: process-level MCP stdio interoperability and stdout purity (CMake script mode; every preset).
set(_mcp_interop "${MG_FIXTURE_DIR}/mcp/interop")
set(_mcp_stdio_common -DEXE=$<TARGET_FILE:midigenesis_mcp> -DVERSION=${PROJECT_VERSION} -DSERVER_ARGS=--verbose -DMIN_STDERR_LINES=3)
add_test(NAME mcp.stdio_legacy
    COMMAND ${CMAKE_COMMAND} ${_mcp_stdio_common} -DINPUT=${_mcp_interop}/legacy_2025-11-25.in.jsonl
            -DEXPECTED=${_mcp_interop}/legacy_2025-11-25.expected.jsonl -DEXPECT_LINES=8 -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/mcp_stdio_test.cmake"
    WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}")
add_test(NAME mcp.stdio_modern
    COMMAND ${CMAKE_COMMAND} ${_mcp_stdio_common} -DINPUT=${_mcp_interop}/modern_2026-07-28.in.jsonl
            -DEXPECTED=${_mcp_interop}/modern_2026-07-28.expected.jsonl -DEXPECT_LINES=7 -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/mcp_stdio_test.cmake"
    WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}")
add_test(NAME mcp.stdio_noise
    COMMAND ${CMAKE_COMMAND} ${_mcp_stdio_common} -DINPUT=${_mcp_interop}/noise.in.jsonl -DMAKE_OVERSIZED=1
            -DEXPECTED=${_mcp_interop}/noise.expected.jsonl -DEXPECT_LINES=11 -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/mcp_stdio_test.cmake"
    WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}")
# The server must answer while stdin stays open (interactive MCP clients); piping a whole file would hide buffering bugs.
find_package(Python3 3.10 COMPONENTS Interpreter)
# MG-611: docs/lab/engineering/rounds/round4/role-toolsets.md equals the document generated from the core role tool table.
if(Python3_EXECUTABLE)
    add_test(NAME core.role_toolsets_doc COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/role_toolsets_doc.py" check
             --exe $<TARGET_FILE:mg_core_tests> --program role_tool_use_check)
    set_tests_properties(core.role_toolsets_doc PROPERTIES PASS_REGULAR_EXPRESSION "role toolsets doc: OK")
endif()
if(Python3_EXECUTABLE)
  add_test(NAME mcp.stdio_interactive COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/mcp_interactive_check.py" $<TARGET_FILE:midigenesis_mcp>)
  set_tests_properties(mcp.stdio_interactive PROPERTIES PASS_REGULAR_EXPRESSION "mcp_interactive: OK")
  # MG-201: a scripted MCP host drives a compose-analyze-revise-export session through the real executable in both eras, offline.
  add_test(NAME mcp.end_to_end COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/mcp_end_to_end.py" $<TARGET_FILE:midigenesis_mcp>)
  set_tests_properties(mcp.end_to_end PROPERTIES PASS_REGULAR_EXPRESSION "mcp_end_to_end: OK" TIMEOUT 300)
endif()
# Negative control: the purity check must reject a program that prints a banner on stdout (the CLI's version line).
add_test(NAME mcp.stdio_purity_negative
    COMMAND ${CMAKE_COMMAND} -DEXE=$<TARGET_FILE:midigenesis> -DINPUT=${_mcp_interop}/modern_2026-07-28.in.jsonl
            -DSERVER_ARGS=--version -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/mcp_stdio_test.cmake"
    WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}")
set_tests_properties(mcp.stdio_purity_negative PROPERTIES WILL_FAIL TRUE)
# MG-185: an invalid workspace root stops the server before serving (exit 2, nothing on stdout).
add_test(NAME mcp.stdio_bad_root
    COMMAND ${CMAKE_COMMAND} -DEXE=$<TARGET_FILE:midigenesis_mcp> -DINPUT=${_mcp_interop}/modern_2026-07-28.in.jsonl
            "-DSERVER_ARGS=--root|${CMAKE_CURRENT_BINARY_DIR}/no-such-workspace-root" -DEXPECT_EXIT=2
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/mcp_stdio_test.cmake"
    WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}")
add_test(NAME mcp.stdio_usage
    COMMAND ${CMAKE_COMMAND} -DEXE=$<TARGET_FILE:midigenesis_mcp> -DINPUT=${_mcp_interop}/modern_2026-07-28.in.jsonl
            -DSERVER_ARGS=--no-such-flag -DEXPECT_EXIT=2 -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/mcp_stdio_test.cmake"
    WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}")

# MG-198: host configuration generator (prints only; never serves, never writes a file).
add_test(NAME mcp.print_config
    COMMAND ${CMAKE_COMMAND} -DEXE=$<TARGET_FILE:midigenesis_mcp>
            "-DARGS=--print-config|all|--exe|E:/Apps/MidiGenesis/mcp/midigenesis_mcp.exe|--root|D:/Music/Midi Genesis|--grant|candidate.write"
            "-DEXPECT_EXE=E:/Apps/MidiGenesis/mcp/midigenesis_mcp.exe" -DEXPECT_ARGS=4
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/mcp_print_config_test.cmake")
set_tests_properties(mcp.print_config PROPERTIES PASS_REGULAR_EXPRESSION "mcp_print_config: OK")
add_test(NAME mcp.print_config_refused
    COMMAND ${CMAKE_COMMAND} -DEXE=$<TARGET_FILE:midigenesis_mcp> "-DARGS=--print-config|claude-desktop|--root|relative/music"
            -DEXPECT_EXIT=2 -DEXPECT_CODE=mcp.hostconfig.relative_path -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/mcp_print_config_test.cmake")
set_tests_properties(mcp.print_config_refused PROPERTIES PASS_REGULAR_EXPRESSION "mcp_print_config: OK")
add_test(NAME mcp.print_config_bad_host
    COMMAND ${CMAKE_COMMAND} -DEXE=$<TARGET_FILE:midigenesis_mcp> "-DARGS=--print-config|vscode"
            -DEXPECT_EXIT=2 -DEXPECT_CODE=mcp.hostconfig.bad_host -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/mcp_print_config_test.cmake")
set_tests_properties(mcp.print_config_bad_host PROPERTIES PASS_REGULAR_EXPRESSION "mcp_print_config: OK")
# MG-200: the committed tool catalog equals the generated one (counts, 0 aliases).
add_test(NAME mcp.tool_catalog_current
    COMMAND ${CMAKE_COMMAND} -DEXE=$<TARGET_FILE:midigenesis_mcp> "-DDOC=${PROJECT_SOURCE_DIR}/docs/mcp/tool-catalog.md"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/mcp_catalog_test.cmake")
set_tests_properties(mcp.tool_catalog_current PROPERTIES PASS_REGULAR_EXPRESSION "mcp_catalog: OK")

# MG-202+: Qt-free orchestration check (composition state and roles), built and run in every preset.
mg_test_program(mg_core_tests orchestration_core_check core_standalone/orchestration_check.cpp)
target_link_libraries(orchestration_core_check PRIVATE mg_core)
mg_apply_flags(orchestration_core_check)
add_test(NAME core.orchestration_standalone COMMAND mg_core_tests orchestration_core_check)
set_tests_properties(core.orchestration_standalone PROPERTIES PASS_REGULAR_EXPRESSION "orchestration_check: OK")

# MG-293: Qt-free composer workbench check (plan storage, offline proposals, preview, approval gate), every preset.
mg_test_program(mg_core_tests composer_workbench_core_check core_standalone/composer_workbench_check.cpp)
target_link_libraries(composer_workbench_core_check PRIVATE mg_core)
mg_apply_flags(composer_workbench_core_check)
add_test(NAME core.composer_workbench_standalone COMMAND mg_core_tests composer_workbench_core_check)
set_tests_properties(core.composer_workbench_standalone PROPERTIES PASS_REGULAR_EXPRESSION "composer_workbench_check: OK")

# MG-318: Qt-free workspace identity check (typed v7 IDs, monotonic concurrent minting, UTC time, export/import), every preset.
mg_test_program(mg_core_tests workspace_identity_core_check core_standalone/workspace_identity_check.cpp)
target_link_libraries(workspace_identity_core_check PRIVATE mg_core)
mg_apply_flags(workspace_identity_core_check)
add_test(NAME core.workspace_identity_standalone COMMAND mg_core_tests workspace_identity_core_check)
set_tests_properties(core.workspace_identity_standalone PROPERTIES PASS_REGULAR_EXPRESSION "workspace_identity_check: OK")

# MG-319: Qt-free workspace schema check (embedded DDL validator, negative DDL, migration planning, pin), every preset.
mg_test_program(mg_core_tests workspace_schema_core_check core_standalone/workspace_schema_check.cpp)
target_link_libraries(workspace_schema_core_check PRIVATE mg_core)
mg_apply_flags(workspace_schema_core_check)
add_test(NAME core.workspace_schema_standalone COMMAND mg_core_tests workspace_schema_core_check)
set_tests_properties(core.workspace_schema_standalone PROPERTIES PASS_REGULAR_EXPRESSION "workspace_schema_check: OK")

# MG-320: Qt-free canonical revision envelope check (canonical bytes, golden hash, invariants, no recompilation), every preset.
mg_test_program(mg_core_tests workspace_envelope_core_check core_standalone/workspace_envelope_check.cpp)
target_link_libraries(workspace_envelope_core_check PRIVATE mg_core)
mg_apply_flags(workspace_envelope_core_check)
add_test(NAME core.workspace_envelope_standalone COMMAND mg_core_tests workspace_envelope_core_check)
set_tests_properties(core.workspace_envelope_standalone PROPERTIES PASS_REGULAR_EXPRESSION "workspace_envelope_check: OK")

# MG-321: Qt-free content-addressed blob layer check (dedupe, verified reads, corruption, no hash authorization), every preset.
mg_test_program(mg_core_tests workspace_blob_core_check core_standalone/workspace_blob_check.cpp)
target_link_libraries(workspace_blob_core_check PRIVATE mg_core)
mg_apply_flags(workspace_blob_core_check)
add_test(NAME core.workspace_blob_standalone COMMAND mg_core_tests workspace_blob_core_check)
set_tests_properties(core.workspace_blob_standalone PROPERTIES PASS_REGULAR_EXPRESSION "workspace_blob_check: OK")

# MG-322: Qt-free workspace service check (compare-and-commit, locks, permissions, branches, history, checkpoints,
# shared command contract through cli/gui/mcp bindings), every preset.
mg_test_program(mg_core_tests workspace_service_core_check core_standalone/workspace_service_check.cpp)
target_link_libraries(workspace_service_core_check PRIVATE mg_core)
mg_apply_flags(workspace_service_core_check)
add_test(NAME core.workspace_service_standalone COMMAND mg_core_tests workspace_service_core_check)
set_tests_properties(core.workspace_service_standalone PROPERTIES PASS_REGULAR_EXPRESSION "workspace_service_check: OK")

# MG-202 FR-006 (Round 5 fix): a locked section protects the notes, controller events and chords in its bar range on
# every track at commit (lock invariant, workspace service, cli/gui/mcp command contract, agent patches), every preset.
mg_test_program(mg_core_tests section_lock_notes_check core_standalone/section_lock_notes_check.cpp)
target_link_libraries(section_lock_notes_check PRIVATE mg_core)
mg_apply_flags(section_lock_notes_check)
add_test(NAME core.section_lock_notes COMMAND mg_core_tests section_lock_notes_check)
set_tests_properties(core.section_lock_notes PROPERTIES PASS_REGULAR_EXPRESSION "section_lock_notes_check: OK")

# MG-324: Qt-free single writer queue check (ordered revisions under concurrency, non-blocking submission, lifecycle).
mg_test_program(mg_core_tests workspace_writer_core_check core_standalone/workspace_writer_check.cpp)
target_link_libraries(workspace_writer_core_check PRIVATE mg_core)
mg_apply_flags(workspace_writer_core_check)
add_test(NAME core.workspace_writer_standalone COMMAND mg_core_tests workspace_writer_core_check)
set_tests_properties(core.workspace_writer_standalone PROPERTIES PASS_REGULAR_EXPRESSION "workspace_writer_check: OK" RUN_SERIAL TRUE)

# MG-547: Qt-free bounded job scheduler and thread roles (bounds, refusal, priority, cancellation latency, shutdown).
mg_test_program(mg_core_tests jobs_core_check core_standalone/jobs_check.cpp)
target_link_libraries(jobs_core_check PRIVATE mg_core)
mg_apply_flags(jobs_core_check)
add_test(NAME core.jobs_standalone COMMAND mg_core_tests jobs_core_check)
set_tests_properties(core.jobs_standalone PROPERTIES PASS_REGULAR_EXPRESSION "jobs_check: OK" RUN_SERIAL TRUE TIMEOUT 120)

# MG-548: Qt-free memory budget (caps, song-copy estimate, legacy undo history byte cap).
mg_test_program(mg_core_tests memory_budget_core_check core_standalone/memory_budget_check.cpp)
target_link_libraries(memory_budget_core_check PRIVATE mg_core)
mg_apply_flags(memory_budget_core_check)
add_test(NAME core.memory_budget_standalone COMMAND mg_core_tests memory_budget_core_check)
set_tests_properties(core.memory_budget_standalone PROPERTIES PASS_REGULAR_EXPRESSION "memory_budget_check: OK")

# MG-550: Qt-free open-phase model (order, texts, fractions, cancellable phases).
mg_test_program(mg_core_tests workspace_open_progress_check core_standalone/workspace_open_progress_check.cpp)
target_link_libraries(workspace_open_progress_check PRIVATE mg_core)
mg_apply_flags(workspace_open_progress_check)
add_test(NAME core.workspace_open_progress COMMAND mg_core_tests workspace_open_progress_check)
set_tests_properties(core.workspace_open_progress PROPERTIES PASS_REGULAR_EXPRESSION "workspace_open_progress_check: OK")

# MG-485: Qt-free provider budget ledger check (no overspend under concurrency, charging, recovery, decorator).
mg_test_program(mg_core_tests provider_budget_core_check core_standalone/provider_budget_check.cpp)
target_link_libraries(provider_budget_core_check PRIVATE mg_core)
mg_apply_flags(provider_budget_core_check)
add_test(NAME core.provider_budget_standalone COMMAND mg_core_tests provider_budget_core_check)
set_tests_properties(core.provider_budget_standalone PROPERTIES PASS_REGULAR_EXPRESSION "provider_budget_check: OK")

# MG-490: Qt-free provider audit persistence check (append, validation, result links, decorator, no text).
mg_test_program(mg_core_tests provider_audit_core_check core_standalone/provider_audit_check.cpp)
target_link_libraries(provider_audit_core_check PRIVATE mg_core)
mg_apply_flags(provider_audit_core_check)
add_test(NAME core.provider_audit_standalone COMMAND mg_core_tests provider_audit_core_check)
set_tests_properties(core.provider_audit_standalone PROPERTIES PASS_REGULAR_EXPRESSION "provider_audit_check: OK")

# MG-491: Qt-free transcript vault check (default off, no plaintext path, expiry, deletion; test-only cipher).
mg_test_program(mg_core_tests transcript_vault_core_check core_standalone/transcript_vault_check.cpp)
target_link_libraries(transcript_vault_core_check PRIVATE mg_core)
mg_apply_flags(transcript_vault_core_check)
add_test(NAME core.transcript_vault_standalone COMMAND mg_core_tests transcript_vault_core_check)
set_tests_properties(core.transcript_vault_standalone PROPERTIES PASS_REGULAR_EXPRESSION "transcript_vault_check: OK")

# MG-493: Qt-free provider failover policy check (decision table, pause log, authorization, accounting).
mg_test_program(mg_core_tests failover_policy_core_check core_standalone/failover_policy_check.cpp)
target_link_libraries(failover_policy_core_check PRIVATE mg_core)
mg_apply_flags(failover_policy_core_check)
add_test(NAME core.failover_policy_standalone COMMAND mg_core_tests failover_policy_core_check)
set_tests_properties(core.failover_policy_standalone PROPERTIES PASS_REGULAR_EXPRESSION "failover_policy_check: OK")

# MG-326: Qt-free read model check (immutable published views, stale render discard, publish after commit).
mg_test_program(mg_core_tests workspace_read_model_core_check core_standalone/workspace_read_model_check.cpp)
target_link_libraries(workspace_read_model_core_check PRIVATE mg_core)
mg_apply_flags(workspace_read_model_core_check)
add_test(NAME core.workspace_read_model_standalone COMMAND mg_core_tests workspace_read_model_core_check)
set_tests_properties(core.workspace_read_model_standalone PROPERTIES PASS_REGULAR_EXPRESSION "workspace_read_model_check: OK")

# MG-337: Qt-free durability policy check (mode classification, UNC detection, event payload, save tracker, writer-queue
# integration with an observed and a failing commit), every preset including core-only.
mg_test_program(mg_core_tests workspace_durability_core_check core_standalone/workspace_durability_check.cpp)
target_link_libraries(workspace_durability_core_check PRIVATE mg_core)
mg_apply_flags(workspace_durability_core_check)
add_test(NAME core.workspace_durability_standalone COMMAND mg_core_tests workspace_durability_core_check)
set_tests_properties(core.workspace_durability_standalone PROPERTIES PASS_REGULAR_EXPRESSION "workspace_durability_check: OK")

# MG-338: Qt-free atomic revision commit check (decision trail, proposal rules, refusals store nothing), every preset.
mg_test_program(mg_core_tests workspace_atomic_core_check core_standalone/workspace_atomic_check.cpp)
target_link_libraries(workspace_atomic_core_check PRIVATE mg_core)
mg_apply_flags(workspace_atomic_core_check)
add_test(NAME core.workspace_atomic_standalone COMMAND mg_core_tests workspace_atomic_core_check)
set_tests_properties(core.workspace_atomic_standalone PROPERTIES PASS_REGULAR_EXPRESSION "workspace_atomic_check: OK")

# MG-339: Qt-free durable proposal receipt check (atomic receipt, exact restore, refusals, recovery), every preset.
mg_test_program(mg_core_tests workspace_receipt_core_check core_standalone/workspace_receipt_check.cpp)
target_link_libraries(workspace_receipt_core_check PRIVATE mg_core)
mg_apply_flags(workspace_receipt_core_check)
add_test(NAME core.workspace_receipt_standalone COMMAND mg_core_tests workspace_receipt_core_check)
set_tests_properties(core.workspace_receipt_standalone PROPERTIES PASS_REGULAR_EXPRESSION "workspace_receipt_check: OK")

# MG-340: Qt-free request intent journal check (intent before send, permit-only sender, refusals, budget), every preset.
mg_test_program(mg_core_tests workspace_intent_core_check core_standalone/workspace_intent_check.cpp)
target_link_libraries(workspace_intent_core_check PRIVATE mg_core)
mg_apply_flags(workspace_intent_core_check)
add_test(NAME core.workspace_intent_standalone COMMAND mg_core_tests workspace_intent_core_check)
set_tests_properties(core.workspace_intent_standalone PROPERTIES PASS_REGULAR_EXPRESSION "workspace_intent_check: OK")

# MG-341: Qt-free in-flight uncertainty check (outcome classification, pending decisions, explicit person-only
# resolution with acknowledged retry), every preset.
mg_test_program(mg_core_tests workspace_inflight_core_check core_standalone/workspace_inflight_check.cpp)
target_link_libraries(workspace_inflight_core_check PRIVATE mg_core)
mg_apply_flags(workspace_inflight_core_check)
add_test(NAME core.workspace_inflight_standalone COMMAND mg_core_tests workspace_inflight_core_check)
set_tests_properties(core.workspace_inflight_standalone PROPERTIES PASS_REGULAR_EXPRESSION "workspace_inflight_check: OK")
# MG-372: Qt-free retry policy check (failure classes, bounded linked attempt chains, explicit ambiguous retry, MG-493
# pauses, persisted accounting on the memory store; mock providers only), every preset.
mg_test_program(mg_core_tests retry_policy_core_check core_standalone/retry_policy_check.cpp)
target_link_libraries(retry_policy_core_check PRIVATE mg_core)
mg_apply_flags(retry_policy_core_check)
add_test(NAME core.retry_policy_standalone COMMAND mg_core_tests retry_policy_core_check)
set_tests_properties(core.retry_policy_standalone PROPERTIES PASS_REGULAR_EXPRESSION "retry_policy_check: OK")
# MG-373: Qt-free parallel role execution check (plan-order single writer, conflicts, shared call/token/time budget over
# workers, durable ledger under concurrency, tool-loop turns charged; mock providers only), every preset.
mg_test_program(mg_core_tests parallel_roles_core_check core_standalone/parallel_roles_check.cpp)
target_link_libraries(parallel_roles_core_check PRIVATE mg_core)
mg_apply_flags(parallel_roles_core_check)
add_test(NAME core.parallel_roles_standalone COMMAND mg_core_tests parallel_roles_core_check)
set_tests_properties(core.parallel_roles_standalone PROPERTIES PASS_REGULAR_EXPRESSION "parallel_roles_check: OK")
# MG-374: Qt-free durable critique-revision loop check (persisted rounds and stop, resume equals uninterrupted, no
# duplicate candidates, verified citations, evaluation tools under the shared budget; offline roles and mocks), every preset.
mg_test_program(mg_core_tests durable_critique_core_check core_standalone/durable_critique_check.cpp)
target_link_libraries(durable_critique_core_check PRIVATE mg_core)
mg_apply_flags(durable_critique_core_check)
add_test(NAME core.durable_critique_standalone COMMAND mg_core_tests durable_critique_core_check)
set_tests_properties(core.durable_critique_standalone PROPERTIES PASS_REGULAR_EXPRESSION "durable_critique_check: OK")
# MG-375: Qt-free full song workflow check (staged five-minute seven-track study offline, plan-only and tool-use variants
# with scripted mocks and their comparison, shared budget, real-run gate label), every preset.
mg_test_program(mg_core_tests full_song_core_check core_standalone/full_song_check.cpp)
target_link_libraries(full_song_core_check PRIVATE mg_core)
mg_apply_flags(full_song_core_check)
add_test(NAME core.full_song_standalone COMMAND mg_core_tests full_song_core_check)
set_tests_properties(core.full_song_standalone PROPERTIES PASS_REGULAR_EXPRESSION "full_song_check: OK")
# MG-376: Qt-free session integration gate (crash, recovery, provider switch and manual edit in the guided, collaborative
# and autonomous modes: exact task ids and committed versions, no request sent, no stale overwrite), every preset.
mg_test_program(mg_core_tests session_gate_core_check core_standalone/session_gate_check.cpp)
target_link_libraries(session_gate_core_check PRIVATE mg_core)
mg_apply_flags(session_gate_core_check)
add_test(NAME core.session_gate_standalone COMMAND mg_core_tests session_gate_core_check)
set_tests_properties(core.session_gate_standalone PROPERTIES PASS_REGULAR_EXPRESSION "session_gate_check: OK")
# MG-340/MG-485 integration (migration 0006): one request charged once across the journal and ledger views, also after
# crash recovery; move-only single-use DispatchPermit. Every preset.
mg_test_program(mg_core_tests workspace_budget_link_core_check core_standalone/workspace_budget_link_check.cpp)
target_link_libraries(workspace_budget_link_core_check PRIVATE mg_core)
mg_apply_flags(workspace_budget_link_core_check)
add_test(NAME core.workspace_budget_link_standalone COMMAND mg_core_tests workspace_budget_link_core_check)
set_tests_properties(core.workspace_budget_link_standalone PROPERTIES PASS_REGULAR_EXPRESSION "workspace_budget_link_check: OK")
# MG-494: Qt-free resume/retry routing check (durable tool-loop crash matrix, one charge across journal and ledger with
# an adopted reservation, budget renewal, resume overview and provider switch). Every preset.
mg_test_program(mg_core_tests resume_routing_core_check core_standalone/resume_routing_check.cpp)
target_link_libraries(resume_routing_core_check PRIVATE mg_core)
mg_apply_flags(resume_routing_core_check)
add_test(NAME core.resume_routing_standalone COMMAND mg_core_tests resume_routing_core_check)
set_tests_properties(core.resume_routing_standalone PROPERTIES PASS_REGULAR_EXPRESSION "resume_routing_check: OK")
# MG-512: Qt-free transport state check (one owner, preemption, seek/pause/stop, stale refusal), every preset.
mg_test_program(mg_core_tests transport_core_check core_standalone/transport_check.cpp)
target_link_libraries(transport_core_check PRIVATE mg_core)
mg_apply_flags(transport_core_check)
add_test(NAME core.transport_standalone COMMAND mg_core_tests transport_core_check)
set_tests_properties(core.transport_standalone PROPERTIES PASS_REGULAR_EXPRESSION "transport_check: OK")

# MG-176+: Qt-free provider operations check (budget, resilience, privacy, audit), also in the core-only preset.
mg_test_program(mg_core_tests provider_ops_check core_standalone/provider_ops_check.cpp)
target_link_libraries(provider_ops_check PRIVATE mg_core)
mg_apply_flags(provider_ops_check)
add_test(NAME core.provider_ops COMMAND mg_core_tests provider_ops_check)
set_tests_properties(core.provider_ops PROPERTIES PASS_REGULAR_EXPRESSION "provider_ops_check: OK")

# MG-298: Qt-free cloud integration regression check (smoke evidence classifier over the committed manifest and the
# real MG-128/MG-181 evidence, MCP refusals, scripted decorator chain), every preset incl. core-only. Reads files only.
mg_test_program(mg_core_tests cloud_regression_check core_standalone/cloud_regression_check.cpp)
target_link_libraries(cloud_regression_check PRIVATE mg_mcp mg_core)
target_compile_definitions(cloud_regression_check PRIVATE MG_REPO_DIR="${PROJECT_SOURCE_DIR}" MG_DOCS_DIR="${PROJECT_SOURCE_DIR}/docs")
mg_apply_flags(cloud_regression_check)
add_test(NAME core.cloud_regression COMMAND mg_core_tests cloud_regression_check)
set_tests_properties(core.cloud_regression PROPERTIES PASS_REGULAR_EXPRESSION "cloud_regression_check: OK")

# MG-285+: Qt-free evaluation check (paired statistics, human-study analysis on synthetic data), every preset.
mg_test_program(mg_core_tests evaluation_core_check core_standalone/evaluation_check.cpp)
target_link_libraries(evaluation_core_check PRIVATE mg_core)
mg_apply_flags(evaluation_core_check)
add_test(NAME core.evaluation_standalone COMMAND mg_core_tests evaluation_core_check)
set_tests_properties(core.evaluation_standalone PROPERTIES PASS_REGULAR_EXPRESSION "evaluation_check: OK")

# MG-285: human study analysis tool (owner/developer tool; Qt-free, every preset).
mg_test_program(mg_core_tests study_tool tools/study_tool.cpp)
target_link_libraries(study_tool PRIVATE mg_core)
mg_apply_flags(study_tool)

# MG-286: comparative benchmark tool (Qt-free, every preset). The committed tuning-set report is recomputed from
# its own cells and sample cells are regenerated exactly; a reduced run checks the pipeline end to end.
mg_test_program(mg_core_tests compare_tool tools/compare_tool.cpp)
target_link_libraries(compare_tool PRIVATE mg_core)
mg_apply_flags(compare_tool)
add_test(NAME benchmark.comparative_report COMMAND mg_core_tests compare_tool check "${PROJECT_SOURCE_DIR}")
set_tests_properties(benchmark.comparative_report PROPERTIES PASS_REGULAR_EXPRESSION "cells regenerated, 0 mismatches" TIMEOUT 900)
add_test(NAME benchmark.comparative_reduced COMMAND mg_core_tests compare_tool run --repo "${PROJECT_SOURCE_DIR}" --prompts 3 --seeds 7 --budget 4 --resamples 200)
set_tests_properties(benchmark.comparative_reduced PROPERTIES PASS_REGULAR_EXPRESSION "cells: 12" TIMEOUT 900)

# MG-287: metric validity tool (Qt-free, every preset); the committed no-human validity report must reproduce exactly.
mg_test_program(mg_core_tests validity_tool tools/validity_tool.cpp)
target_link_libraries(validity_tool PRIVATE mg_core)
mg_apply_flags(validity_tool)
add_test(NAME metrics.validity_report COMMAND mg_core_tests validity_tool check "${PROJECT_SOURCE_DIR}")
set_tests_properties(metrics.validity_report PROPERTIES PASS_REGULAR_EXPRESSION "validity report reproduced exactly" TIMEOUT 1200)

# MG-169/MG-172 key-file amendment: Qt-free key-file parser, precedence and failover policy, every preset.
mg_test_program(mg_core_tests key_accounts_check core_standalone/key_accounts_check.cpp)
target_link_libraries(key_accounts_check PRIVATE mg_core)
mg_apply_flags(key_accounts_check)
add_test(NAME core.key_accounts COMMAND mg_core_tests key_accounts_check)
set_tests_properties(core.key_accounts PROPERTIES PASS_REGULAR_EXPRESSION "key_accounts_check: OK")

# MG-254: Qt-free generator pipeline check (composition properties, provenance, locks, typed errors), every preset.
mg_test_program(mg_core_tests pipeline_core_check core_standalone/pipeline_check.cpp)
target_link_libraries(pipeline_core_check PRIVATE mg_core)
target_compile_definitions(pipeline_core_check PRIVATE MG_FIXTURE_DIR="${MG_FIXTURE_DIR}")
mg_apply_flags(pipeline_core_check)
add_test(NAME core.generator_pipeline COMMAND mg_core_tests pipeline_core_check)
set_tests_properties(core.generator_pipeline PROPERTIES PASS_REGULAR_EXPRESSION "pipeline_check: OK")
add_test(NAME cli.pipeline_run COMMAND midigenesis pipeline "${MG_FIXTURE_DIR}/pipeline/melody_bass.json" --out "${CMAKE_CURRENT_BINARY_DIR}/pipeline_melody_bass.mid")
set_tests_properties(cli.pipeline_run PROPERTIES PASS_REGULAR_EXPRESSION "stage both_leads op=merge.*pipeline sha256=[0-9a-f]+.*wrote")
add_test(NAME cli.pipeline_project_setup COMMAND midigenesis generate --seed 3 --out "${CMAKE_CURRENT_BINARY_DIR}/pipeline_project.mid"
         --project "${CMAKE_CURRENT_BINARY_DIR}/pipeline_project.mgproj")
set_tests_properties(cli.pipeline_project_setup PROPERTIES FIXTURES_SETUP mg_pipeline_project)
add_test(NAME cli.pipeline_project COMMAND midigenesis pipeline "${MG_FIXTURE_DIR}/pipeline/melody_bass.json"
         --project "${CMAKE_CURRENT_BINARY_DIR}/pipeline_project.mgproj" --out "${CMAKE_CURRENT_BINARY_DIR}/pipeline_project_out.mid")
set_tests_properties(cli.pipeline_project PROPERTIES FIXTURES_REQUIRED mg_pipeline_project
    PASS_REGULAR_EXPRESSION "output lead_dev track=[0-9]+ removed=[0-9]+ added=[0-9]+.*wrote")
add_test(NAME cli.pipeline_reject COMMAND midigenesis pipeline "${MG_FIXTURE_DIR}/pipeline/bad_forward_ref.json")
set_tests_properties(cli.pipeline_reject PROPERTIES WILL_FAIL TRUE)
add_test(NAME cli.pipeline_reject_code COMMAND midigenesis pipeline "${MG_FIXTURE_DIR}/pipeline/bad_forward_ref.json")
set_tests_properties(cli.pipeline_reject_code PROPERTIES PASS_REGULAR_EXPRESSION "\\[pipeline\\.unknown_layer\\]")

# MG-256: Qt-free generator browser check (query, preview, export, pins) and CLI strategies/preview, every preset.
mg_test_program(mg_core_tests strategy_browser_check core_standalone/strategy_browser_check.cpp)
target_link_libraries(strategy_browser_check PRIVATE mg_core)
target_compile_definitions(strategy_browser_check PRIVATE MG_FIXTURE_DIR="${MG_FIXTURE_DIR}")
mg_apply_flags(strategy_browser_check)
add_test(NAME core.strategy_browser COMMAND mg_core_tests strategy_browser_check)
set_tests_properties(core.strategy_browser PROPERTIES PASS_REGULAR_EXPRESSION "strategy_browser_check: OK")
add_test(NAME cli.strategies_search COMMAND midigenesis strategies --search euclid --role drums)
set_tests_properties(cli.strategies_search PROPERTIES PASS_REGULAR_EXPRESSION "euclid_drum_layers\tdrums.*[0-9]+ strategies")
add_test(NAME cli.strategies_pins COMMAND midigenesis strategies --search contour_arch --pins "${MG_FIXTURE_DIR}/pipeline/pins.json")
set_tests_properties(cli.strategies_pins PROPERTIES PASS_REGULAR_EXPRESSION "contour_arch\t[^\n]*\tpinned=42\n1 strategies")
add_test(NAME cli.strategies_filters COMMAND midigenesis strategies --category bass --seed-policy independent --include-disabled)
set_tests_properties(cli.strategies_filters PROPERTIES PASS_REGULAR_EXPRESSION "\tbass\tindependent\t.*\n[1-9][0-9]* strategies")
add_test(NAME cli.strategies_bad_policy COMMAND midigenesis strategies --seed-policy sometimes)
set_tests_properties(cli.strategies_bad_policy PROPERTIES PASS_REGULAR_EXPRESSION "\\[browser\\.bad_seed_policy\\]")
add_test(NAME cli.preview_export COMMAND midigenesis preview contour_arch --seed 3 --param density=2 --out "${CMAKE_CURRENT_BINARY_DIR}/preview_contour_arch.mid")
set_tests_properties(cli.preview_export PROPERTIES PASS_REGULAR_EXPRESSION "preview contour_arch v1 role=lead seed=3 bars=0\\+8 notes=[0-9]+ sha256=[0-9a-f]+\nwrote ")
add_test(NAME cli.preview_pins COMMAND midigenesis preview contour_arch --pins "${MG_FIXTURE_DIR}/pipeline/pins.json")
set_tests_properties(cli.preview_pins PROPERTIES PASS_REGULAR_EXPRESSION "preview contour_arch v1 role=lead seed=42 ")
add_test(NAME cli.preview_reject COMMAND midigenesis preview contour_arch --param no_such_param=1)
set_tests_properties(cli.preview_reject PROPERTIES PASS_REGULAR_EXPRESSION "\\[pipeline\\.bad_param\\]")
add_test(NAME cli.preview_pins_bad COMMAND midigenesis preview contour_arch --pins "${MG_FIXTURE_DIR}/pipeline/pins_bad.json")
set_tests_properties(cli.preview_pins_bad PROPERTIES PASS_REGULAR_EXPRESSION "\\[pins\\.unknown_strategy\\]")

# MG-296: visual feed and projectM driver (Qt-free, every preset). The driver runs against an in-process stub of
# the libprojectM entry points: a stub result, never a real-integration result.
mg_test_program(mg_core_tests visual_feed_check core_standalone/visual_feed_check.cpp)
target_link_libraries(visual_feed_check PRIVATE mg_core)
mg_apply_flags(visual_feed_check)
add_test(NAME core.visual_feed COMMAND mg_core_tests visual_feed_check)
set_tests_properties(core.visual_feed PROPERTIES PASS_REGULAR_EXPRESSION "visual_feed_check: OK")
# MG-296 timestamp alignment test: the CLI writes the package + feed of a generated piece; an independent
# standard-library oracle re-derives every frame range and cue (zero tolerance). Separate from the opt-in
# observed projectM integration (label real-projectm, below).
set(MG_FEED_WORK "${CMAKE_CURRENT_BINARY_DIR}/visual_feed_pkg")
add_test(NAME cli.av_package COMMAND ${CMAKE_COMMAND} "-DCLI=$<TARGET_FILE:midigenesis>" "-DWORK=${MG_FEED_WORK}"
         -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/av_package_test.cmake")
set_tests_properties(cli.av_package PROPERTIES FIXTURES_SETUP visual_feed_pkg PASS_REGULAR_EXPRESSION "av .* feed_frames=[0-9]+")
if(Python3_EXECUTABLE)
    add_test(NAME oracle.visual_feed_alignment COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/oracles/visual_feed_oracle.py" "${MG_FEED_WORK}/pkg")
    set_tests_properties(oracle.visual_feed_alignment PROPERTIES FIXTURES_REQUIRED visual_feed_pkg
        PASS_REGULAR_EXPRESSION "alignment ok: frames=[0-9]+ section_cues=[0-9]+ beat_cues=[0-9]+ mismatches=0")
endif()

# MG-295: production MIDI export (Qt-free, every preset). Reference export via the CLI, checked by an independent
# standard-library SMF reader written from the SMF 1.0 structure (not the product reader). The real DAW import is
# human-only (docs/production/daw-import-checklist.md) and never a CTest result.
set(MG_PROD_FIX "${MG_FIXTURE_DIR}/production")
set(MG_PROD_WORK "${CMAKE_CURRENT_BINARY_DIR}/production_midi")
mg_test_program(mg_core_tests production_midi_check core_standalone/production_midi_check.cpp)
target_link_libraries(production_midi_check PRIVATE mg_core)
mg_apply_flags(production_midi_check)
add_test(NAME core.production_midi COMMAND mg_core_tests production_midi_check)
set_tests_properties(core.production_midi PROPERTIES PASS_REGULAR_EXPRESSION "production_midi_check: OK" RUN_SERIAL TRUE)
# Research mismatch item 10 (C08): SMF v2 same-key overlap rewrites are reported to the caller (every preset).
mg_test_program(mg_core_tests smf_overlap_report_check core_standalone/smf_overlap_report_check.cpp)
target_link_libraries(smf_overlap_report_check PRIVATE mg_core)
mg_apply_flags(smf_overlap_report_check)
add_test(NAME core.smf_overlap_report COMMAND mg_core_tests smf_overlap_report_check)
set_tests_properties(core.smf_overlap_report PROPERTIES PASS_REGULAR_EXPRESSION "smf_overlap_report_check: OK")
# Research mismatch item 10 (C08): MGL MODULATE writes song key changes; notes unchanged (every preset).
mg_test_program(mg_core_tests mgl_modulate_key_check core_standalone/mgl_modulate_key_check.cpp)
target_link_libraries(mgl_modulate_key_check PRIVATE mg_core)
mg_apply_flags(mgl_modulate_key_check)
add_test(NAME core.mgl_modulate_key COMMAND mg_core_tests mgl_modulate_key_check "${MG_FIXTURE_DIR}")
set_tests_properties(core.mgl_modulate_key PROPERTIES PASS_REGULAR_EXPRESSION "mgl_modulate_key_check: OK")
add_test(NAME cli.midi_export COMMAND ${CMAKE_COMMAND} "-DCLI=$<TARGET_FILE:midigenesis>" "-DWORK=${MG_PROD_WORK}"
         "-DLANES=${MG_PROD_FIX}/lanes_expression.json" "-DMAP=${MG_PROD_FIX}/artmap_valid.json"
         -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/midi_export_test.cmake")
set_tests_properties(cli.midi_export PROPERTIES FIXTURES_SETUP production_midi_pkg
    PASS_REGULAR_EXPRESSION "midi-export .* stems=[0-9]+ excluded=[0-9]+ keyswitches=[0-9]+ lane_events=[0-9]+ song_sha256=[0-9a-f]+")
add_test(NAME cli.midi_export_usage COMMAND midigenesis midi-export)
set_tests_properties(cli.midi_export_usage PROPERTIES WILL_FAIL TRUE)
add_test(NAME cli.midi_export_missing_input COMMAND midigenesis midi-export "${CMAKE_CURRENT_BINARY_DIR}/no-such-piece.mgproj" --dir "${CMAKE_CURRENT_BINARY_DIR}")
set_tests_properties(cli.midi_export_missing_input PROPERTIES WILL_FAIL TRUE)
add_test(NAME cli.midi_export_reserved_lane COMMAND ${CMAKE_COMMAND} "-DCLI=$<TARGET_FILE:midigenesis>" "-DWORK=${MG_PROD_WORK}"
         "-DARGS=--lanes|${MG_PROD_FIX}/lanes_reserved.json" "-DEXPECT_EXIT=5" "-DEXPECT_ERR=lanes\\.reserved_controller"
         -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/midi_export_negative.cmake")
add_test(NAME cli.midi_export_bad_profile COMMAND ${CMAKE_COMMAND} "-DCLI=$<TARGET_FILE:midigenesis>" "-DWORK=${MG_PROD_WORK}"
         "-DARGS=--articulations|vendor-x" "-DEXPECT_EXIT=5" "-DEXPECT_ERR=artmap\\.unknown_profile"
         -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/midi_export_negative.cmake")
add_test(NAME cli.midi_export_bad_map COMMAND ${CMAKE_COMMAND} "-DCLI=$<TARGET_FILE:midigenesis>" "-DWORK=${MG_PROD_WORK}"
         "-DARGS=--articulations|${MG_PROD_FIX}/artmap_bad_version.json" "-DEXPECT_EXIT=5" "-DEXPECT_ERR=artmap\\.version"
         -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/midi_export_negative.cmake")
set_tests_properties(cli.midi_export_reserved_lane cli.midi_export_bad_profile cli.midi_export_bad_map PROPERTIES
    FIXTURES_REQUIRED production_midi_pkg PASS_REGULAR_EXPRESSION "midi_export_negative: OK")
if(Python3_EXECUTABLE)
    add_test(NAME oracle.production_midi COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/oracles/smf_reader_independent.py"
             "${MG_PROD_WORK}/ref/piece" --project "${MG_PROD_WORK}/piece.mgproj" --lanes "${MG_PROD_FIX}/lanes_expression.json")
    set_tests_properties(oracle.production_midi PROPERTIES FIXTURES_REQUIRED production_midi_pkg
        PASS_REGULAR_EXPRESSION "production ok: files=[0-9]+ notes=[0-9]+ keyswitches=[0-9]+ lane_events=[0-9]+ mismatches=0")
    add_test(NAME oracle.production_midi_negative COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_production_oracle_negative.py"
             "${MG_PROD_WORK}/ref/piece" "${MG_PROD_WORK}/piece.mgproj" "${MG_PROD_FIX}/lanes_expression.json")
    set_tests_properties(oracle.production_midi_negative PROPERTIES FIXTURES_REQUIRED production_midi_pkg
        PASS_REGULAR_EXPRESSION "production_oracle_negative: OK")
    add_test(NAME oracle.smf_reader_selftest COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_smf_reader_independent.py")
    set_tests_properties(oracle.smf_reader_selftest PROPERTIES PASS_REGULAR_EXPRESSION "smf_reader_selftest: OK")
endif()

if(Python3_EXECUTABLE)
    # MG-513: independent exact-fraction oracle for the tempo/meter reference fixture (with a mutation self-test).
    add_test(NAME oracle.tempo_map COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/oracles/tempo_map_oracle.py"
             "${MG_FIXTURE_DIR}/tempo_map/reference_v1.json" --self-test)
    set_tests_properties(oracle.tempo_map PROPERTIES PASS_REGULAR_EXPRESSION "tempo_map_oracle: OK cases=5 probes=35 inverse=18")
endif()

# MG-513: Qt-free exact time and musical position check, every preset.
mg_test_program(mg_core_tests tempo_position_core_check core_standalone/tempo_position_check.cpp)
target_link_libraries(tempo_position_core_check PRIVATE mg_core)
mg_apply_flags(tempo_position_core_check)
add_test(NAME core.tempo_position_standalone COMMAND mg_core_tests tempo_position_core_check)
set_tests_properties(core.tempo_position_standalone PROPERTIES PASS_REGULAR_EXPRESSION "tempo_position_check: OK")

# MG-514: Qt-free instrument source decision check, every preset.
mg_test_program(mg_core_tests instrument_source_core_check core_standalone/instrument_source_check.cpp)
target_link_libraries(instrument_source_core_check PRIVATE mg_core)
mg_apply_flags(instrument_source_core_check)
add_test(NAME core.instrument_source_standalone COMMAND mg_core_tests instrument_source_core_check)
set_tests_properties(core.instrument_source_standalone PROPERTIES PASS_REGULAR_EXPRESSION "instrument_source_check: OK")

# MG-515: Qt-free instrument browser check (GM catalogue, search, one-note audition, set rules), every preset.
mg_test_program(mg_core_tests instrument_browser_core_check core_standalone/instrument_browser_check.cpp)
target_link_libraries(instrument_browser_core_check PRIVATE mg_core)
mg_apply_flags(instrument_browser_core_check)
add_test(NAME core.instrument_browser_standalone COMMAND mg_core_tests instrument_browser_core_check)
set_tests_properties(core.instrument_browser_standalone PROPERTIES PASS_REGULAR_EXPRESSION "instrument_browser_check: OK")

# MG-516: Qt-free track mixer check (solo/mute rule, CC7/CC10 song values, preview-only mix), every preset.
mg_test_program(mg_core_tests mixer_core_check core_standalone/mixer_check.cpp)
target_link_libraries(mixer_core_check PRIVATE mg_core)
mg_apply_flags(mixer_core_check)
add_test(NAME core.mixer_standalone COMMAND mg_core_tests mixer_core_check)
set_tests_properties(core.mixer_standalone PROPERTIES PASS_REGULAR_EXPRESSION "mixer_check: OK")
# MG-517: Qt-free per-track meter check (observed stem levels, inactive tracks, logical label), every preset.
mg_test_program(mg_core_tests meters_core_check core_standalone/meters_check.cpp)
target_link_libraries(meters_core_check PRIVATE mg_core)
mg_apply_flags(meters_core_check)
add_test(NAME core.meters_standalone COMMAND mg_core_tests meters_core_check)
set_tests_properties(core.meters_standalone PROPERTIES PASS_REGULAR_EXPRESSION "meters_check: OK")
# MG-518: Qt-free render cache check (content keys, hit/miss, invalidation), every preset.
mg_test_program(mg_core_tests render_cache_core_check core_standalone/render_cache_check.cpp)
target_link_libraries(render_cache_core_check PRIVATE mg_core)
mg_apply_flags(render_cache_core_check)
add_test(NAME core.render_cache_standalone COMMAND mg_core_tests render_cache_core_check)
set_tests_properties(core.render_cache_standalone PROPERTIES PASS_REGULAR_EXPRESSION "render_cache_check: OK")
# MG-521: Qt-free MIDI short-message codec check (decode/pack round trip, system messages dropped), every preset.
mg_test_program(mg_core_tests midi_live_core_check core_standalone/midi_live_check.cpp)
target_link_libraries(midi_live_core_check PRIVATE mg_core)
mg_apply_flags(midi_live_core_check)
add_test(NAME core.midi_live_standalone COMMAND mg_core_tests midi_live_core_check)
set_tests_properties(core.midi_live_standalone PROPERTIES PASS_REGULAR_EXPRESSION "midi_live_check: OK")
# MG-522: Qt-free MIDI recording check (capture, tempo-map placement, quantize preview oracle, additive lock-checked take).
mg_test_program(mg_core_tests midi_recording_core_check core_standalone/midi_recording_check.cpp)
target_link_libraries(midi_recording_core_check PRIVATE mg_core)
mg_apply_flags(midi_recording_core_check)
add_test(NAME core.midi_recording_standalone COMMAND mg_core_tests midi_recording_core_check)
set_tests_properties(core.midi_recording_standalone PROPERTIES PASS_REGULAR_EXPRESSION "midi_recording_check: OK")
# MG-523: Qt-free external MIDI output schedule and safe reset check, every preset.
mg_test_program(mg_core_tests midi_output_core_check core_standalone/midi_output_check.cpp)
target_link_libraries(midi_output_core_check PRIVATE mg_core)
mg_apply_flags(midi_output_core_check)
add_test(NAME core.midi_output_standalone COMMAND mg_core_tests midi_output_core_check)
set_tests_properties(core.midi_output_standalone PROPERTIES PASS_REGULAR_EXPRESSION "midi_output_check: OK")
# MG-524: Qt-free export assistant check (plan, byte identity with MG-295, explicit overwrite, staging clean-up), every preset.
mg_test_program(mg_core_tests export_assistant_core_check core_standalone/export_assistant_check.cpp)
target_link_libraries(export_assistant_core_check PRIVATE mg_core)
mg_apply_flags(export_assistant_core_check)
add_test(NAME core.export_assistant_standalone COMMAND mg_core_tests export_assistant_core_check)
set_tests_properties(core.export_assistant_standalone PROPERTIES PASS_REGULAR_EXPRESSION "export_assistant_check: OK")
# MG-519: Qt-free streaming check (chunked worker stream equals the whole render), every preset.
mg_test_program(mg_core_tests streaming_core_check core_standalone/streaming_check.cpp)
target_link_libraries(streaming_core_check PRIVATE mg_core)
mg_apply_flags(streaming_core_check)
add_test(NAME core.streaming_standalone COMMAND mg_core_tests streaming_core_check)
set_tests_properties(core.streaming_standalone PROPERTIES PASS_REGULAR_EXPRESSION "streaming_check: OK")
# MG-526: audio integration gate, Qt-free part (tempo-map oracle, actual render fingerprints, transport rules,
# streaming, guided export, MIDI schedule and safe reset), every preset including core-only. Writes a temp folder.
mg_test_program(mg_core_tests audio_integration_check core_standalone/audio_integration_check.cpp)
target_link_libraries(audio_integration_check PRIVATE mg_core)
mg_apply_flags(audio_integration_check)
add_test(NAME core.audio_integration COMMAND mg_core_tests audio_integration_check)
set_tests_properties(core.audio_integration PROPERTIES PASS_REGULAR_EXPRESSION "audio_integration_check: OK" TIMEOUT 300)

add_test(NAME cli.version COMMAND midigenesis --version)
set_tests_properties(cli.version PROPERTIES PASS_REGULAR_EXPRESSION "midigenesis ${PROJECT_VERSION}")

# MG-645 (R6-003): build provenance. core.r6_revision_provenance: every revision written by the workspace service
# records compiler, /fp mode, build type and engine version; two-build fixture; pre-change revisions read `unknown`.
mg_test_program(mg_core_tests r6_revision_provenance_core_check core_standalone/r6_revision_provenance_check.cpp)
target_link_libraries(r6_revision_provenance_core_check PRIVATE mg_core)
mg_apply_flags(r6_revision_provenance_core_check)
add_test(NAME core.r6_revision_provenance COMMAND mg_core_tests r6_revision_provenance_core_check)
set_tests_properties(core.r6_revision_provenance PROPERTIES PASS_REGULAR_EXPRESSION "r6_revision_provenance_check: OK")
# cli.r6_version_json: `--version --json` of midigenesis (and midigenesis_ws, midigenesis_ws_mcp in Qt trees), the
# configure-time source commit capture (clean, -dirty, outside git) and the reproducibility manifest's build object.
if(Python3_EXECUTABLE)
    set(_mg_r6vj_args $<TARGET_FILE:midigenesis> "${CMAKE_COMMAND}" "${PROJECT_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/r6_version_json")
    if(MIDIGENESIS_BUILD_QT)
        list(APPEND _mg_r6vj_args $<TARGET_FILE:midigenesis_ws> $<TARGET_FILE:midigenesis_ws_mcp>)
    endif()
    add_test(NAME cli.r6_version_json
        COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/r6_version_json_check.py" ${_mg_r6vj_args})
    set_tests_properties(cli.r6_version_json PROPERTIES PASS_REGULAR_EXPRESSION "r6_version_json_check: OK" TIMEOUT 300)
    find_package(Git QUIET)
    if(MIDIGENESIS_BUILD_QT)
        set_tests_properties(cli.r6_version_json PROPERTIES
            ENVIRONMENT "PATH=${MG_QT_BIN_DIR}\;$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endif()
    if(GIT_EXECUTABLE)
        set_property(TEST cli.r6_version_json APPEND PROPERTY ENVIRONMENT "MG_GIT=${GIT_EXECUTABLE}")
    endif()
endif()
add_test(NAME cli.usage_exit_code COMMAND midigenesis)
set_tests_properties(cli.usage_exit_code PROPERTIES WILL_FAIL TRUE)

# MG-362: Qt-free structured result ingestion check (every preset incl. core-only).
mg_test_program(mg_core_tests result_ingestion_check core_standalone/result_ingestion_check.cpp)
target_link_libraries(result_ingestion_check PRIVATE mg_core)
mg_apply_flags(result_ingestion_check)
add_test(NAME core.result_ingestion COMMAND mg_core_tests result_ingestion_check)
set_tests_properties(core.result_ingestion PROPERTIES PASS_REGULAR_EXPRESSION "result_ingestion_check: OK")

# MG-363: Qt-free candidate storage check (every preset incl. core-only).
mg_test_program(mg_core_tests candidate_store_check core_standalone/candidate_store_check.cpp)
target_link_libraries(candidate_store_check PRIVATE mg_core)
mg_apply_flags(candidate_store_check)
add_test(NAME core.candidate_store COMMAND mg_core_tests candidate_store_check)
set_tests_properties(core.candidate_store PROPERTIES PASS_REGULAR_EXPRESSION "candidate_store_check: OK")

# MG-364: Qt-free dependency invalidation check (every preset incl. core-only).
mg_test_program(mg_core_tests dependency_invalidation_check core_standalone/dependency_invalidation_check.cpp)
target_link_libraries(dependency_invalidation_check PRIVATE mg_core)
mg_apply_flags(dependency_invalidation_check)
add_test(NAME core.dependency_invalidation COMMAND mg_core_tests dependency_invalidation_check)
set_tests_properties(core.dependency_invalidation PROPERTIES PASS_REGULAR_EXPRESSION "dependency_invalidation_check: OK")

# MG-365: Qt-free conflict resolution check (every preset incl. core-only).
mg_test_program(mg_core_tests conflict_resolution_check core_standalone/conflict_resolution_check.cpp)
target_link_libraries(conflict_resolution_check PRIVATE mg_core)
mg_apply_flags(conflict_resolution_check)
add_test(NAME core.conflict_resolution COMMAND mg_core_tests conflict_resolution_check)
set_tests_properties(core.conflict_resolution PROPERTIES PASS_REGULAR_EXPRESSION "conflict_resolution_check: OK")

# MG-366: Qt-free manual edit synchronization check (every preset incl. core-only).
mg_test_program(mg_core_tests edit_sync_check core_standalone/edit_sync_check.cpp)
target_link_libraries(edit_sync_check PRIVATE mg_core)
mg_apply_flags(edit_sync_check)
add_test(NAME core.edit_sync COMMAND mg_core_tests edit_sync_check)
set_tests_properties(core.edit_sync PROPERTIES PASS_REGULAR_EXPRESSION "edit_sync_check: OK")

# MG-368: Qt-free collaborative mode check (every preset incl. core-only).
mg_test_program(mg_core_tests collaborative_mode_check core_standalone/collaborative_mode_check.cpp)
target_link_libraries(collaborative_mode_check PRIVATE mg_core)
mg_apply_flags(collaborative_mode_check)
add_test(NAME core.collaborative_mode COMMAND mg_core_tests collaborative_mode_check)
set_tests_properties(core.collaborative_mode PROPERTIES PASS_REGULAR_EXPRESSION "collaborative_mode_check: OK")

# MG-369: Qt-free autonomous mode check (every preset incl. core-only).
mg_test_program(mg_core_tests autonomous_mode_check core_standalone/autonomous_mode_check.cpp)
target_link_libraries(autonomous_mode_check PRIVATE mg_core)
mg_apply_flags(autonomous_mode_check)
add_test(NAME core.autonomous_mode COMMAND mg_core_tests autonomous_mode_check)
set_tests_properties(core.autonomous_mode PROPERTIES PASS_REGULAR_EXPRESSION "autonomous_mode_check: OK")

# MG-370: Qt-free pause and resume check (every preset incl. core-only).
mg_test_program(mg_core_tests pause_resume_check core_standalone/pause_resume_check.cpp)
target_link_libraries(pause_resume_check PRIVATE mg_core)
mg_apply_flags(pause_resume_check)
add_test(NAME core.pause_resume COMMAND mg_core_tests pause_resume_check)
set_tests_properties(core.pause_resume PROPERTIES PASS_REGULAR_EXPRESSION "pause_resume_check: OK")

# MG-371: Qt-free cancellation check (every preset incl. core-only).
mg_test_program(mg_core_tests cancellation_check core_standalone/cancellation_check.cpp)
target_link_libraries(cancellation_check PRIVATE mg_core)
mg_apply_flags(cancellation_check)
add_test(NAME core.cancellation COMMAND mg_core_tests cancellation_check)
set_tests_properties(core.cancellation PROPERTIES PASS_REGULAR_EXPRESSION "cancellation_check: OK")

# MG-367: Qt-free guided mode check (every preset incl. core-only).
mg_test_program(mg_core_tests guided_mode_check core_standalone/guided_mode_check.cpp)
target_link_libraries(guided_mode_check PRIVATE mg_core)
mg_apply_flags(guided_mode_check)
add_test(NAME core.guided_mode COMMAND mg_core_tests guided_mode_check)
set_tests_properties(core.guided_mode PROPERTIES PASS_REGULAR_EXPRESSION "guided_mode_check: OK")

# MG-590: Qt-free AI connection status state machine (every preset incl. core-only).
mg_test_program(mg_core_tests connection_status_check core_standalone/connection_status_check.cpp)
target_link_libraries(connection_status_check PRIVATE mg_core)
mg_apply_flags(connection_status_check)
add_test(NAME core.connection_status COMMAND mg_core_tests connection_status_check)
set_tests_properties(core.connection_status PROPERTIES PASS_REGULAR_EXPRESSION "connection_status_check: OK")

# MG-591: Qt-free "what is sent and to whom" generator checked against the request builder (every preset incl. core-only).
mg_test_program(mg_core_tests privacy_summary_check core_standalone/privacy_summary_check.cpp)
target_link_libraries(privacy_summary_check PRIVATE mg_core)
mg_apply_flags(privacy_summary_check)
add_test(NAME core.privacy_summary COMMAND mg_core_tests privacy_summary_check)
set_tests_properties(core.privacy_summary PROPERTIES PASS_REGULAR_EXPRESSION "privacy_summary_check: OK")

if(MIDIGENESIS_BUILD_QT)
    function(mg_add_qtest runner name)
        mg_test_program(${runner} ${name} ${ARGN})
        target_link_libraries(${name} PRIVATE mg_core Qt6::Test Qt6::Core)
        target_compile_definitions(${name} PRIVATE MG_FIXTURE_DIR="${MG_FIXTURE_DIR}" MG_ARTIFACT_DIR="${CMAKE_BINARY_DIR}/artifacts")
        set_target_properties(${name} PROPERTIES AUTOMOC ON)
        mg_apply_flags(${name})
        add_test(NAME ${name} COMMAND ${runner} ${name})
        set_tests_properties(${name} PROPERTIES ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}\;$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endfunction()

    file(GLOB _unit_tests CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/unit/test_*.cpp")
    foreach(src IN LISTS _unit_tests)
        get_filename_component(n ${src} NAME_WE)
        mg_add_qtest(mg_qt_tests ${n} ${src})
        if(n MATCHES "^test_mcp_")
            target_link_libraries(${n} PRIVATE mg_mcp)
            target_compile_definitions(${n} PRIVATE MG_DOCS_DIR="${PROJECT_SOURCE_DIR}/docs")
        endif()
    endforeach()

    mg_test_program(mg_core_tests mock_worker tools/mock_worker.cpp)
    mg_apply_flags(mock_worker)
    mg_test_program(mg_core_tests adversarial_worker tools/adversarial_worker.cpp)
    mg_apply_flags(adversarial_worker)

    file(GLOB _qt_tests CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/qt/test_*.cpp")
    foreach(src IN LISTS _qt_tests)
        get_filename_component(n ${src} NAME_WE)
        mg_add_qtest(mg_qt_tests ${n} ${src})
        target_link_libraries(${n} PRIVATE mg_qtsupport Qt6::Network Qt6::Sql Qt6::Multimedia)
        target_compile_definitions(${n} PRIVATE MG_MOCK_WORKER="$<TARGET_FILE:mg_core_tests>" MG_MOCK_WORKER_PROGRAM="mock_worker" MG_ADVERSARIAL_WORKER="$<TARGET_FILE:mg_core_tests>" MG_ADVERSARIAL_WORKER_PROGRAM="adversarial_worker" MG_SAMPLE_EXTENSION="$<TARGET_FILE:sample_extension>")
    endforeach()

    # MG-323: SQLite workspace adapter (mg_workspace_qt) through the workspace service on real files, and the fixture
    # writer for the independent Python sqlite3 oracle (governance.workspace_sqlite_oracle).
    mg_add_qtest(mg_qt_tests test_workspace_sqlite workspace_qt/test_workspace_sqlite.cpp)
    target_link_libraries(test_workspace_sqlite PRIVATE mg_workspace_qt Qt6::Sql)
    # MG-359: orchestration sessions on a real SQLite file across close/reopen and crash recovery (no provider calls).
    mg_add_qtest(mg_qt_tests test_session_sqlite workspace_qt/test_session_sqlite.cpp)
    target_link_libraries(test_session_sqlite PRIVATE mg_workspace_qt)
    # MG-324: single writer queue over the SQLite store (writer-thread connection, per-thread readers).
    mg_add_qtest(mg_qt_tests test_workspace_writer workspace_qt/test_workspace_writer.cpp)
    target_link_libraries(test_workspace_writer PRIVATE mg_workspace_qt)
    # MG-377..MG-381: persistent versions on real files (head-advance guard, metadata, undo after reopen, names, branches).
    mg_add_qtest(mg_qt_tests test_workspace_versions workspace_qt/test_workspace_versions.cpp)
    target_link_libraries(test_workspace_versions PRIVATE mg_workspace_qt Qt6::Sql)
    # MG-337: durability policy on real files (recorded modes, refusal, explicit fallback, statement hook at COMMIT).
    mg_add_qtest(mg_qt_tests test_workspace_durability workspace_qt/test_workspace_durability.cpp)
    target_link_libraries(test_workspace_durability PRIVATE mg_workspace_qt)
    # MG-338: atomic revision commit on files; the full statement fault matrix runs in governance.workspace_fault_oracle.
    mg_add_qtest(mg_qt_tests test_workspace_atomic workspace_qt/test_workspace_atomic.cpp)
    target_link_libraries(test_workspace_atomic PRIVATE mg_workspace_qt)
    # MG-339: crash tests - a child process is killed with TerminateProcess at exact points and the file is reopened.
    mg_test_program(mg_qt_tests workspace_crash_child tools/workspace_crash_child.cpp)
    target_link_libraries(workspace_crash_child PRIVATE mg_workspace_qt)
    mg_apply_flags(workspace_crash_child)
    mg_add_qtest(mg_qt_tests test_workspace_crash workspace_qt/test_workspace_crash.cpp)
    target_link_libraries(test_workspace_crash PRIVATE mg_workspace_qt)
    target_compile_definitions(test_workspace_crash PRIVATE MG_CRASH_CHILD="$<TARGET_FILE:mg_qt_tests>" MG_CRASH_CHILD_PROGRAM="workspace_crash_child")
    mg_test_program(mg_qt_tests workspace_fault_fixture tools/workspace_fault_fixture.cpp)
    target_link_libraries(workspace_fault_fixture PRIVATE mg_workspace_qt)
    mg_apply_flags(workspace_fault_fixture)
    if(Python3_EXECUTABLE)
        add_test(NAME governance.workspace_fault_oracle COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_workspace_fault_oracle.py"
                 $<TARGET_FILE:mg_qt_tests> --program workspace_fault_fixture "${CMAKE_CURRENT_BINARY_DIR}/workspace_fault_oracle")
        set_tests_properties(governance.workspace_fault_oracle PROPERTIES PASS_REGULAR_EXPRESSION "workspace_fault_oracle: OK"
            ENVIRONMENT "PATH=${MG_QT_BIN_DIR}\;$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endif()
    # MG-485: provider budget ledger on real files (restart, recovery, two handles, v1 upgrade).
    mg_add_qtest(mg_qt_tests test_provider_budget_sqlite workspace_qt/test_provider_budget_sqlite.cpp)
    target_link_libraries(test_provider_budget_sqlite PRIVATE mg_workspace_qt Qt6::Sql)
    # MG-340/MG-485 integration on real files (link column, both recoveries after reopen, single accounted total).
    mg_add_qtest(mg_qt_tests test_budget_link_sqlite workspace_qt/test_budget_link_sqlite.cpp)
    target_link_libraries(test_budget_link_sqlite PRIVATE mg_workspace_qt Qt6::Sql)
    # MG-494: interrupted durable tool loops and linked reservations on real files (close/reopen at every point).
    mg_add_qtest(mg_qt_tests test_resume_routing_sqlite workspace_qt/test_resume_routing_sqlite.cpp)
    target_link_libraries(test_resume_routing_sqlite PRIVATE mg_workspace_qt Qt6::Sql)
    # MG-372: retry policy on real files (chains, numbers, decisions and journal totals identical after reopen).
    mg_add_qtest(mg_qt_tests test_retry_policy_sqlite workspace_qt/test_retry_policy_sqlite.cpp)
    target_link_libraries(test_retry_policy_sqlite PRIVATE mg_workspace_qt)
    # MG-376: session integration gate on real files (three modes, real close and reopen, read-only second instance).
    mg_add_qtest(mg_qt_tests test_session_gate_sqlite workspace_qt/test_session_gate_sqlite.cpp)
    target_link_libraries(test_session_gate_sqlite PRIVATE mg_workspace_qt)
    # MG-490: provider audit on real files (restart, exact result link, candidate link, no text, v2 upgrade).
    mg_add_qtest(mg_qt_tests test_provider_audit_sqlite workspace_qt/test_provider_audit_sqlite.cpp)
    target_link_libraries(test_provider_audit_sqlite PRIVATE mg_workspace_qt Qt6::Sql)
    # MG-363: candidate storage on real files (close, reopen, list, load, approve; transcripts disabled).
    mg_add_qtest(mg_qt_tests test_candidate_store_sqlite workspace_qt/test_candidate_store_sqlite.cpp)
    target_link_libraries(test_candidate_store_sqlite PRIVATE mg_workspace_qt)
    # MG-368: collaborative mode on real files across close and reopen.
    mg_add_qtest(mg_qt_tests test_collaborative_sqlite workspace_qt/test_collaborative_sqlite.cpp)
    target_link_libraries(test_collaborative_sqlite PRIVATE mg_workspace_qt)
    # MG-369: autonomous mode on real files across close and reopen.
    mg_add_qtest(mg_qt_tests test_autonomous_sqlite workspace_qt/test_autonomous_sqlite.cpp)
    target_link_libraries(test_autonomous_sqlite PRIVATE mg_workspace_qt)
    # MG-370: pause and resume on real files across close and reopen.
    mg_add_qtest(mg_qt_tests test_pause_resume_sqlite workspace_qt/test_pause_resume_sqlite.cpp)
    target_link_libraries(test_pause_resume_sqlite PRIVATE mg_workspace_qt)
    # MG-371: cancellation on real files across close and reopen.
    mg_add_qtest(mg_qt_tests test_cancellation_sqlite workspace_qt/test_cancellation_sqlite.cpp)
    target_link_libraries(test_cancellation_sqlite PRIVATE mg_workspace_qt)
    # MG-367: guided-mode decisions and plan approval on real files across close and reopen.
    mg_add_qtest(mg_qt_tests test_guided_sqlite workspace_qt/test_guided_sqlite.cpp)
    target_link_libraries(test_guided_sqlite PRIVATE mg_workspace_qt)
    # MG-496: provider integration gate over a real project file with the curated MCP role tools (tests/qt glob adds it).
    target_link_libraries(test_provider_integration_gate PRIVATE mg_workspace_qt mg_mcp)
    # MG-491: Windows DPAPI transcript cipher and the vault on real workspace files (tests/qt glob adds the target).
    target_link_libraries(test_transcript_dpapi PRIVATE mg_workspace_qt)
    # MG-325: per-project lock with two real processes (workspace_lock_holder is the other app instance).
    mg_test_program(mg_qt_tests workspace_lock_holder tools/workspace_lock_holder.cpp)
    target_link_libraries(workspace_lock_holder PRIVATE mg_workspace_qt)
    mg_apply_flags(workspace_lock_holder)
    mg_add_qtest(mg_qt_tests test_workspace_lock workspace_qt/test_workspace_lock.cpp)
    target_link_libraries(test_workspace_lock PRIVATE mg_workspace_qt)
    target_compile_definitions(test_workspace_lock PRIVATE MG_LOCK_HOLDER="$<TARGET_FILE:mg_qt_tests>" MG_LOCK_HOLDER_PROGRAM="workspace_lock_holder")
    set_tests_properties(test_workspace_lock PROPERTIES RUN_SERIAL TRUE)
    # MG-332: workspace command line and workspace MCP host (needs workspace_lock_holder above).
    include(${CMAKE_CURRENT_SOURCE_DIR}/workspace_cli.cmake)
    mg_test_program(mg_qt_tests workspace_sqlite_fixture tools/workspace_sqlite_fixture.cpp)
    target_link_libraries(workspace_sqlite_fixture PRIVATE mg_workspace_qt)
    mg_apply_flags(workspace_sqlite_fixture)
    if(Python3_EXECUTABLE)
        add_test(NAME governance.workspace_sqlite_oracle COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_workspace_sqlite_oracle.py"
                 $<TARGET_FILE:mg_qt_tests> --program workspace_sqlite_fixture "${CMAKE_CURRENT_BINARY_DIR}/workspace_sqlite_oracle")
        set_tests_properties(governance.workspace_sqlite_oracle PROPERTIES PASS_REGULAR_EXPRESSION "workspace_sqlite_oracle: OK"
            ENVIRONMENT "PATH=${MG_QT_BIN_DIR}\;$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endif()

    # MG-128: hybrid composition harness. hybrid_run needs a live local server and an owner-chosen model, so it is
    # never run by CTest; its evidence writer/parser is covered by test_hybrid_run against the 127.0.0.1 mock.
    add_library(mg_hybrid_run STATIC tools/hybrid_run_lib.cpp tools/hybrid_run_lib.h)
    target_link_libraries(mg_hybrid_run PUBLIC mg_qtsupport mg_core Qt6::Core Qt6::Network)
    mg_apply_flags(mg_hybrid_run)
    mg_test_program(mg_qt_tests hybrid_run tools/hybrid_run.cpp)
    target_link_libraries(hybrid_run PRIVATE mg_hybrid_run)
    mg_apply_flags(hybrid_run)
    target_link_libraries(test_hybrid_run PRIVATE mg_hybrid_run)

    # MG-181: real provider smoke (owner-approved Claude request + local model). provider_smoke contacts real
    # providers, so it is never run by CTest; its guard rails are covered by test_provider_smoke on loopback mocks.
    add_library(mg_provider_smoke STATIC tools/provider_smoke_lib.cpp tools/provider_smoke_lib.h)
    target_link_libraries(mg_provider_smoke PUBLIC mg_hybrid_run mg_qtsupport mg_core Qt6::Core Qt6::Network)
    mg_apply_flags(mg_provider_smoke)
    mg_test_program(mg_qt_tests provider_smoke tools/provider_smoke.cpp)
    target_link_libraries(provider_smoke PRIVATE mg_provider_smoke)
    mg_apply_flags(provider_smoke)
    target_link_libraries(test_provider_smoke PRIVATE mg_provider_smoke)

    # Owner-approved real-provider validation runs (2026-12-01: MG-494 crash-resume, MG-375 full song). Contacts LM Studio
    # on loopback and, when asked, the Claude API under a hard spend cap, so it is never run by CTest.
    # MG-607: the commands live in a library so the mock-only test drives the same code in process (connect, aisong).
    add_library(mg_real_validation STATIC tools/real_validation.cpp tools/real_validation.h)
    target_link_libraries(mg_real_validation PUBLIC mg_provider_smoke mg_workspace_qt mg_mcp Qt6::Core Qt6::Network)
    mg_apply_flags(mg_real_validation)
    mg_test_program(mg_qt_tests real_validation tools/real_validation_main.cpp)
    target_link_libraries(real_validation PRIVATE mg_real_validation)
    mg_apply_flags(real_validation)
    target_link_libraries(test_real_validation_connect PRIVATE mg_real_validation)
    # Uses the real Windows Credential Manager (unique test target) and the shared tool code: serial.
    set_tests_properties(test_real_validation_connect PROPERTIES RUN_SERIAL TRUE TIMEOUT 300)
    # MG-642: the real song production mode of the same tool, mock adapters only (shares the tool code: serial).
    target_link_libraries(test_real_song_production PRIVATE mg_real_validation)
    set_tests_properties(test_real_song_production PROPERTIES RUN_SERIAL TRUE TIMEOUT 300)
    # RP-173 integrity (MG-642 FR-015): resuming a real song production run commits the selected song exactly once.
    # Same tool code with mock adapters only (serial, like test_real_song_production).
    mg_test_program(mg_qt_tests real_song_resume_commits_once integrity/real_song_resume_commits_once.cpp)
    target_link_libraries(real_song_resume_commits_once PRIVATE mg_real_validation mg_core Qt6::Test Qt6::Core)
    target_compile_definitions(real_song_resume_commits_once PRIVATE MG_FIXTURE_DIR="${MG_FIXTURE_DIR}" MG_ARTIFACT_DIR="${CMAKE_BINARY_DIR}/artifacts")
    set_target_properties(real_song_resume_commits_once PROPERTIES AUTOMOC ON)
    mg_apply_flags(real_song_resume_commits_once)
    add_test(NAME qt.real_song_resume_commits_once COMMAND mg_qt_tests real_song_resume_commits_once)
    set_tests_properties(qt.real_song_resume_commits_once PROPERTIES RUN_SERIAL TRUE TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}\;$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")

    file(GLOB _gui_tests CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/gui/test_*.cpp")
    foreach(src IN LISTS _gui_tests)
        get_filename_component(n ${src} NAME_WE)
        mg_add_qtest(mg_studio_tests ${n} ${src})
        target_link_libraries(${n} PRIVATE mg_gui Qt6::Widgets Qt6::Network)
        target_compile_definitions(${n} PRIVATE MG_SAMPLE_EXTENSION="$<TARGET_FILE:sample_extension>")
    endforeach()
    # MG-530/MG-537: these suites turn accessibility on through the platform accessibility object (as Qt's own
    # accessibility tests do); QAccessible::setActive(true) does not make QAccessible::isActive() true in Qt 6.8.
    # Qt 6.8 defines Qt6::GuiPrivate with Qt6::Gui; newer Qt (6.11) ships it as a separate package.
    if(NOT TARGET Qt6::GuiPrivate)
        set(QT_NO_PRIVATE_MODULE_WARNING ON)  # test-only use; the Qt version is pinned per build
        find_package(Qt6 QUIET COMPONENTS GuiPrivate)
    endif()
    if(NOT TARGET Qt6::GuiPrivate)
        message(FATAL_ERROR "Qt6::GuiPrivate (private Qt GUI headers) is required by the accessibility tests")
    endif()
    target_link_libraries(test_accessible_alerts PRIVATE Qt6::GuiPrivate)
    target_link_libraries(test_layered_roll_accessibility PRIVATE Qt6::GuiPrivate)
    # MG-512: suites that start the studio window and drive its single transport run serially.
    set_tests_properties(test_studio test_composer_workbench test_instrument_preview test_instrument_browser_panel test_track_mixer test_key_audition test_layered_roll_audition_bridge PROPERTIES RUN_SERIAL TRUE)

    set_tests_properties(test_studio test_composer_workbench test_instrument_preview test_instrument_browser_panel test_track_mixer test_key_audition test_midi_input test_midi_recording test_midi_output test_export_assistant test_playback_accessibility PROPERTIES RUN_SERIAL TRUE)

    # MG-521/523: real-port MIDI probe for the owner's virtual-port and physical-device runs (scripts/owner). CTest
    # runs only the MOCK loopback self-check (comparison logic) and the API enumeration; neither is device evidence.
    mg_test_program(mg_qt_tests midi_roundtrip_probe tools/midi_roundtrip_probe.cpp)
    target_link_libraries(midi_roundtrip_probe PRIVATE mg_qtsupport mg_core Qt6::Core)
    mg_apply_flags(midi_roundtrip_probe)
    add_test(NAME midi.roundtrip_probe_self_check COMMAND mg_qt_tests midi_roundtrip_probe --self-check)
    add_test(NAME midi.roundtrip_probe_self_check_drop COMMAND mg_qt_tests midi_roundtrip_probe --self-check-drop)
    add_test(NAME midi.roundtrip_probe_list COMMAND mg_qt_tests midi_roundtrip_probe --list)
    set_tests_properties(midi.roundtrip_probe_self_check midi.roundtrip_probe_self_check_drop midi.roundtrip_probe_list PROPERTIES
        PASS_REGULAR_EXPRESSION "midi_roundtrip_probe: done"
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}\;$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")

    # MG-526: the audio integration gate starts studio windows (transport, mock MIDI devices, guided export).
    set_tests_properties(test_audio_integration PROPERTIES RUN_SERIAL TRUE TIMEOUT 600)
    # MG-531: arrangement timeline views and the overlay panel over an on-disk workspace (one window activates focus).
    set_tests_properties(test_accessible_arrangement PROPERTIES RUN_SERIAL TRUE TIMEOUT 180)
    # MG-533: studio windows switch themes and audit the live palette.
    set_tests_properties(test_contrast_audit PROPERTIES RUN_SERIAL TRUE TIMEOUT 180)
    # MG-534: the DPI suite runs once per display scale (toolkit scale factor on the offscreen platform); the glob's
    # plain registration is the 100% run.
    set_tests_properties(test_dpi_scaling PROPERTIES RUN_SERIAL TRUE TIMEOUT 300 ENVIRONMENT_MODIFICATION "QT_SCALE_FACTOR=set:1")
    foreach(_scale "125;1.25" "150;1.5" "200;2")
        list(GET _scale 0 _pct)
        list(GET _scale 1 _factor)
        add_test(NAME test_dpi_scaling_${_pct} COMMAND mg_studio_tests test_dpi_scaling)
        set_tests_properties(test_dpi_scaling_${_pct} PROPERTIES RUN_SERIAL TRUE TIMEOUT 300
            ENVIRONMENT "PATH=${MG_QT_BIN_DIR}\;$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins"
            ENVIRONMENT_MODIFICATION "QT_SCALE_FACTOR=set:${_factor}")
    endforeach()

    # MG-527: builds and activates the studio window and drives menus with key events; must not share focus with others.
    set_tests_properties(test_keyboard_action_map PROPERTIES RUN_SERIAL TRUE TIMEOUT 120)
    # MG-528: activates the studio window and its dialogs and drives Tab/F6 through every control.
    set_tests_properties(test_focus_traversal PROPERTIES RUN_SERIAL TRUE TIMEOUT 180)
    # MG-529: builds the studio window and its dialogs and scans every widget's accessible name.
    set_tests_properties(test_accessible_naming PROPERTIES RUN_SERIAL TRUE TIMEOUT 180)
    # Host-independent system preferences: builds studio windows and changes the application font.
    set_tests_properties(test_system_prefs PROPERTIES RUN_SERIAL TRUE TIMEOUT 120)
    # MG-535: starts the studio window and changes the application font (text size).
    set_tests_properties(test_text_scale PROPERTIES RUN_SERIAL TRUE TIMEOUT 180)
    # MG-536: starts studio windows and changes application-wide widget effects.
    set_tests_properties(test_reduced_motion PROPERTIES RUN_SERIAL TRUE TIMEOUT 180)
    # MG-537: starts studio windows (real workspace, offline composer session) and installs an accessibility handler.
    set_tests_properties(test_accessible_alerts PROPERTIES RUN_SERIAL TRUE TIMEOUT 300)
    # MG-538: starts studio windows and installs a Qt translator (application-wide).
    set_tests_properties(test_shortcut_help PROPERTIES RUN_SERIAL TRUE TIMEOUT 180)
    # MG-387: the history search test starts the studio window (Edit > Search history).
    set_tests_properties(test_studio_history_search PROPERTIES RUN_SERIAL TRUE TIMEOUT 180)
    # MG-388: the promotion test starts the studio window (Edit > Promote candidate).
    set_tests_properties(test_studio_promotion PROPERTIES RUN_SERIAL TRUE TIMEOUT 180)
    # MG-389: the storage test starts the studio window (Tools > Storage and cleanup).
    set_tests_properties(test_studio_storage PROPERTIES RUN_SERIAL TRUE TIMEOUT 180)
    # MG-539: activates studio windows and drives the first-song journey with key events only.
    set_tests_properties(test_first_run_accessibility PROPERTIES RUN_SERIAL TRUE TIMEOUT 300)
    # MG-540: builds both shells and compares the review document's expected announcements with the live studio.
    set_tests_properties(test_accessibility_review PROPERTIES RUN_SERIAL TRUE TIMEOUT 180)
    # MG-541: activates both shells and drives Tab, Shift+Tab and Space through every control.
    set_tests_properties(test_accessibility_gate PROPERTIES RUN_SERIAL TRUE TIMEOUT 600)
    # MG-608: Round 4 accessibility gate over every new or moved Round 4 surface (MOCK providers; offscreen).
    set_tests_properties(test_round4_accessibility_gate PROPERTIES RUN_SERIAL TRUE TIMEOUT 600)
    target_compile_definitions(test_accessibility_review PRIVATE MG_DOCS_DIR="${PROJECT_SOURCE_DIR}/docs")
    # MG-568: drives the W7 keyboard-only journey in both shells and compares failures with the document's register.
    set_tests_properties(test_keyboard_journey PROPERTIES RUN_SERIAL TRUE TIMEOUT 400)
    target_compile_definitions(test_keyboard_journey PRIVATE MG_DOCS_DIR="${PROJECT_SOURCE_DIR}/docs")

    # MG-492: transcript controls dialog over a real SQLite workspace (tests/gui glob adds the target).
    target_link_libraries(test_transcript_controls PRIVATE mg_workspace_qt Qt6::Sql)

    # MG-418: the layered roll navigation test again at emulated Qt display scale factors 1.25, 1.5 and 2.
    foreach(_mg_scale IN ITEMS "125=1.25" "150=1.5" "200=2")
        string(REPLACE "=" ";" _mg_pair "${_mg_scale}")
        list(GET _mg_pair 0 _mg_tag)
        list(GET _mg_pair 1 _mg_factor)
        add_test(NAME test_layered_roll_navigation_scale${_mg_tag} COMMAND mg_studio_tests test_layered_roll_navigation)
        set_tests_properties(test_layered_roll_navigation_scale${_mg_tag} PROPERTIES ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}\;$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins;QT_SCALE_FACTOR=${_mg_factor}")
    endforeach()

    # MG-296: test-only stand-ins for libprojectM, loaded through the real runtime loader (never reported as projectM).
    if(WIN32)
        add_library(projectm_stub SHARED stubs/projectm_stub.cpp)
        add_library(projectm_stub_incomplete SHARED stubs/projectm_stub.cpp)
        target_compile_definitions(projectm_stub_incomplete PRIVATE MG_STUB_INCOMPLETE)
        mg_apply_flags(projectm_stub)
        mg_apply_flags(projectm_stub_incomplete)
        target_compile_definitions(test_projectm_loader PRIVATE MG_PROJECTM_STUB="$<TARGET_FILE:projectm_stub>"
            MG_PROJECTM_STUB_INCOMPLETE="$<TARGET_FILE:projectm_stub_incomplete>")
        add_dependencies(test_projectm_loader projectm_stub projectm_stub_incomplete)
        # Must never block on UI: the loader validates files and suppresses system error dialogs.
        set_tests_properties(test_projectm_loader PROPERTIES TIMEOUT 60)
    endif()
    set(_mg_qt_env "PATH=${MG_QT_BIN_DIR}\;$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    add_test(NAME visualhost.probe_refuses_relative COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis_visualhost>"
             "-DARGS=probe|--projectm|projectM-4.dll" "-DEXPECT=2" "-DREGEX=absolute" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/mgl_expect.cmake")
    set_tests_properties(visualhost.probe_refuses_relative PROPERTIES ENVIRONMENT "${_mg_qt_env}")
    add_test(NAME visualhost.render_missing_package COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis_visualhost>"
             "-DARGS=render|--projectm|$<TARGET_FILE:projectm_stub>|--package|${CMAKE_CURRENT_BINARY_DIR}/no-such-package|--report|${CMAKE_CURRENT_BINARY_DIR}/never-report.json"
             "-DEXPECT=4" "-DABSENT=${CMAKE_CURRENT_BINARY_DIR}/never-report.json" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/mgl_expect.cmake")
    set_tests_properties(visualhost.render_missing_package PROPERTIES ENVIRONMENT "${_mg_qt_env}")

    # MG-296 / MG-130 observed real projectM integration: opt-in only. Registered when the owner points
    # MIDIGENESIS_PROJECTM_LIBRARY at a locally installed libprojectM (never downloaded or shipped by MidiGenesis).
    set(MIDIGENESIS_PROJECTM_LIBRARY "" CACHE FILEPATH "Absolute path of a user-installed libprojectM 4.x (opt-in real-projectm tests)")
    set(MIDIGENESIS_PROJECTM_PRESETS "" CACHE PATH "Optional directory of .milk presets for the real-projectm test")
    if(MIDIGENESIS_PROJECTM_LIBRARY)
        set(_mg_real_work "${CMAKE_CURRENT_BINARY_DIR}/real_projectm")
        add_test(NAME real_projectm.package COMMAND ${CMAKE_COMMAND} "-DCLI=$<TARGET_FILE:midigenesis>" "-DWORK=${_mg_real_work}"
                 -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/av_package_test.cmake")
        set_tests_properties(real_projectm.package PROPERTIES LABELS real-projectm FIXTURES_SETUP real_projectm_pkg)
        set(_mg_real_args render --projectm "${MIDIGENESIS_PROJECTM_LIBRARY}" --package "${_mg_real_work}/pkg"
            --frames 100000 --sample-every 30 --report "${_mg_real_work}/projectm_run_report.json")
        if(MIDIGENESIS_PROJECTM_PRESETS)
            list(APPEND _mg_real_args --preset-dir "${MIDIGENESIS_PROJECTM_PRESETS}")
        endif()
        add_test(NAME real_projectm.render COMMAND midigenesis_visualhost ${_mg_real_args})
        set_tests_properties(real_projectm.render PROPERTIES LABELS real-projectm FIXTURES_REQUIRED real_projectm_pkg
            TIMEOUT 600 RUN_SERIAL TRUE ENVIRONMENT "${_mg_qt_env}"
            PASS_REGULAR_EXPRESSION "render ok: frames=[0-9]+ ")
    endif()

    # MG-302: baseline UX inventory. ux_inventory enumerates the live studio window offscreen (never shown, no
    # network, temporary settings); scripts/ux_inventory.py regenerates docs/lab/engineering/rounds/round3/ux/inventory.* and fails on drift.
    mg_test_program(mg_studio_tests ux_inventory tools/ux_inventory.cpp)
    target_link_libraries(ux_inventory PRIVATE mg_gui Qt6::Widgets Qt6::Network)
    set_target_properties(ux_inventory PROPERTIES AUTOMOC ON)
    mg_apply_flags(ux_inventory)
    # MG-302/MG-431: native on-screen screenshot inventory (shows real windows; run by a person on purpose through
    # scripts/screenshot_inventory.py capture, never as a CTest). governance.screenshot_inventory checks the committed
    # manifest (completeness against inventory.json, hashes of the committed PNGs) without a display.
    mg_test_program(mg_studio_tests screenshot_inventory tools/screenshot_inventory.cpp)
    target_link_libraries(screenshot_inventory PRIVATE mg_gui Qt6::Widgets Qt6::Network)
    set_target_properties(screenshot_inventory PROPERTIES AUTOMOC ON)
    mg_apply_flags(screenshot_inventory)
    find_package(Python3 3.10 COMPONENTS Interpreter)
    if(Python3_EXECUTABLE)
        add_test(NAME governance.screenshot_inventory COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/screenshot_inventory.py" check)
        set_tests_properties(governance.screenshot_inventory PROPERTIES TIMEOUT 60 PASS_REGULAR_EXPRESSION "screenshot_inventory: OK")
        # MG-609: synthetic MG-609 manifests (built by the script) pass the check; each injected defect fails it.
        add_test(NAME governance.screenshot_inventory_selftest COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/screenshot_inventory.py" self-test)
        set_tests_properties(governance.screenshot_inventory_selftest PROPERTIES TIMEOUT 120
            PASS_REGULAR_EXPRESSION "screenshot_inventory selftest: all [0-9]+ defects detected")
        # MG-609: the tool's dry-run (forces the offscreen platform before the application starts; never shows a window,
        # writes plan.json and no image) over the Round 4 pass, then plan-check. The native capture is never a CTest.
        add_test(NAME ux.screenshot_inventory_plan COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/screenshot_inventory.py" plan-run
                 --tool $<TARGET_FILE:mg_studio_tests> --program screenshot_inventory --out "${CMAKE_CURRENT_BINARY_DIR}/screenshot-plan")
        set_tests_properties(ux.screenshot_inventory_plan PROPERTIES RUN_SERIAL TRUE TIMEOUT 600 PASS_REGULAR_EXPRESSION "screenshot plan: OK"
            ENVIRONMENT "PATH=${MG_QT_BIN_DIR}\;$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endif()
    if(Python3_EXECUTABLE)
        add_test(NAME ux.inventory_negative COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_ux_inventory.py")
        add_test(NAME ux.inventory_drift COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/ux_inventory.py" check
                 --tool $<TARGET_FILE:mg_studio_tests> --program ux_inventory)
        set_tests_properties(ux.inventory_drift PROPERTIES RUN_SERIAL TRUE TIMEOUT 120 ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}\;$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endif()

    # MG-314: usability baseline (automated measurement, not user research). ux_baseline replays the MG-303 journeys on
    # the real studio window offscreen with QTest input; scripts/ux_baseline.py checks counts against the committed
    # docs/lab/engineering/rounds/round3/ux/usability-baseline.json (timings only against ceilings). RUN_SERIAL: it starts studio windows.
    mg_test_program(mg_studio_tests ux_baseline tools/ux_baseline.cpp)
    target_link_libraries(ux_baseline PRIVATE mg_gui Qt6::Widgets Qt6::Network Qt6::Test)
    set_target_properties(ux_baseline PROPERTIES AUTOMOC ON)
    mg_apply_flags(ux_baseline)
    if(Python3_EXECUTABLE)
        add_test(NAME ux.usability_baseline COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/ux_baseline.py" check
                 --tool $<TARGET_FILE:mg_studio_tests> --program ux_baseline --plan "${CMAKE_CURRENT_SOURCE_DIR}/fixtures/mgl/workbench/plan.mgl" --runs 3)
        set_tests_properties(ux.usability_baseline PROPERTIES RUN_SERIAL TRUE TIMEOUT 300
            PASS_REGULAR_EXPRESSION "usability baseline: 12 plans, 5 probes, 3 runs, 0 defects" ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}\;$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endif()
    # MG-394: Studio 2.0 first-song journey (Simple mode) after project setup, <= 3 primary actions, 3 stable runs.
    # Separate tool mode so the committed classic baseline above is unchanged. Automated measurement, not user research.
    add_test(NAME ux.studio2_first_song COMMAND mg_studio_tests ux_baseline --plan "${CMAKE_CURRENT_SOURCE_DIR}/fixtures/mgl/workbench/plan.mgl"
             --runs 3 --shell studio2)
    set_tests_properties(ux.studio2_first_song PROPERTIES RUN_SERIAL TRUE TIMEOUT 300
        PASS_REGULAR_EXPRESSION "first song \\(studio2 simple\\): primary=[0-3] outcome=completed runs=3 stable=yes" ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}\;$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")

    add_test(NAME studio.startup COMMAND midigenesis_studio --smoke-test)
    set_tests_properties(studio.startup PROPERTIES TIMEOUT 60 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}\;$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-406: the default shell is Studio 2.0; the classic studio still starts behind --shell=classic.
    add_test(NAME studio.startup_classic COMMAND midigenesis_studio --smoke-test --shell=classic)
    set_tests_properties(studio.startup_classic PROPERTIES TIMEOUT 60 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}\;$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # An unknown shell name starts the default shell (with a status message) instead of failing.
    add_test(NAME studio.startup_unknown_shell COMMAND midigenesis_studio --smoke-test --shell=unknown)
    set_tests_properties(studio.startup_unknown_shell PROPERTIES TIMEOUT 60 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}\;$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()

# Build-policy tests in CMake script mode (no Qt, no Python).
add_test(NAME policy.qt_abi COMMAND ${CMAKE_COMMAND} -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/abi_check_test.cmake")
add_test(NAME policy.repo_hygiene COMMAND ${CMAKE_COMMAND} -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/repo_hygiene_test.cmake")
# MG-169 key-file amendment: the secret scan must reject a real-looking key and a tracked key file, and accept fakes.
add_test(NAME policy.secret_scan_negative COMMAND ${CMAKE_COMMAND} -DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR}/secret_scan_negative
         -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/secret_scan_negative_test.cmake")
set_tests_properties(policy.secret_scan_negative PROPERTIES PASS_REGULAR_EXPRESSION "secret_scan_negative: OK")

# Governance tooling tests (MG-006 ledger validator, MG-133 SBOM). Python is a development
# tool here, never a product requirement; if absent these tests are reported as not run.
find_package(Python3 3.10 COMPONENTS Interpreter)
if(Python3_FOUND)
    add_test(NAME governance.ledger_validator COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_ledger.py")
    # Owner 2026-12-04 (process speed-up item 4): wording notes for spec/plan edits after the gate (private temp git repo).
    add_test(NAME governance.ledger_wording COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_ledger_wording.py")
    # Owner 2026-12-04 (process speed-up item 1): run-gates.ps1 gate worktree mode on a private temporary repository.
    add_test(NAME governance.run_gates_worktree COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_run_gates_worktree.py")
    set_tests_properties(governance.run_gates_worktree PROPERTIES TIMEOUT 600)
    add_test(NAME governance.sbom COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_sbom.py")
    # MG-299: distribution claim register, bundled optional assets, license texts, LGPL relinking/source text, SBOM
    add_test(NAME governance.distribution COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_distribution_check.py")
    # OD-3 (owner decision 2026-12-01, "Generate full page"): generated Qt third-party attribution page covers every
    # shipped Qt DLL and plugin; the package ships midigenesis_ws and midigenesis_mcp ("Add both tools, keep DLLs").
    add_test(NAME governance.qt_attribution COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_qt_attribution.py")
    # MG-137: round-1 history immutability (negative paths on temp copies; integrity check on the live repo)
    add_test(NAME governance.baseline_negative COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_baseline_check.py")
    add_test(NAME governance.baseline_integrity COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/baseline_check.py" check)
    # MG-138: removed specialized neural-model scope must not reappear in active paths
    add_test(NAME governance.active_scope_negative COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_scope_check.py")
    add_test(NAME governance.active_scope COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/scope_check.py")
    # MG-142: hosted CI run evidence recorder (refuses unfinished, failed or mismatched runs)
    add_test(NAME governance.ci_evidence COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_ci_evidence.py")
    # MG-568: keyboard-only journey document (register, owner checks pending, evidence classes, claims)
    add_test(NAME governance.keyboard_journey COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/keyboard_journey_check.py")
    set_tests_properties(governance.keyboard_journey PROPERTIES PASS_REGULAR_EXPRESSION "keyboard_journey_check: OK")
    add_test(NAME governance.keyboard_journey_negative COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/keyboard_journey_check.py" --self-test)
    set_tests_properties(governance.keyboard_journey_negative PROPERTIES PASS_REGULAR_EXPRESSION "self-test: OK")
    # MG-569: owner walkthrough checklist (items pending, references exist, feedback dated and sourced, wording)
    add_test(NAME governance.owner_walkthrough COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/owner_walkthrough_check.py")
    set_tests_properties(governance.owner_walkthrough PROPERTIES PASS_REGULAR_EXPRESSION "owner_walkthrough_check: OK")
    add_test(NAME governance.owner_walkthrough_negative COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/owner_walkthrough_check.py" --self-test)
    set_tests_properties(governance.owner_walkthrough_negative PROPERTIES PASS_REGULAR_EXPRESSION "self-test: OK")
    # CI fix (Qt 6.8): no elaborated 'class QXxx*' inside a namespace (it declares a namespace-local QXxx when no Qt
    # header pre-declared ::QXxx); the self-test runs the planted and clean fixtures of tests/fixtures/qt_forward_decl
    add_test(NAME governance.qt_forward_decl COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/qt_forward_decl_check.py")
    set_tests_properties(governance.qt_forward_decl PROPERTIES PASS_REGULAR_EXPRESSION "qt_forward_decl_check: OK")
    add_test(NAME governance.qt_forward_decl_negative COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/qt_forward_decl_check.py" --self-test)
    set_tests_properties(governance.qt_forward_decl_negative PROPERTIES PASS_REGULAR_EXPRESSION "self-test: OK")
    # MG-570: recorded gate evidence (exact commit, clean tree, log hashes, Release + Qt-free core steps, complete test
    # logs) for the latest recorded gate, offline; the self-test plants every refusal class including missing tests and
    # hosted-CI failures. The full verify (same-commit ctest -N list and hosted CI) is a lead step, not run here.
    add_test(NAME governance.gate_evidence COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/gate_evidence_check.py" manifests)
    set_tests_properties(governance.gate_evidence PROPERTIES PASS_REGULAR_EXPRESSION "gate_evidence_check manifests: OK")
    add_test(NAME governance.gate_evidence_negative COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/gate_evidence_check.py" --self-test)
    set_tests_properties(governance.gate_evidence_negative PROPERTIES PASS_REGULAR_EXPRESSION "self-test: OK")
    # MG-143: module boundaries (include and link rules with ADR traceability)
    add_test(NAME governance.architecture_negative COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_arch_check.py")
    add_test(NAME governance.architecture COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/arch_check.py")
    # B6: no Qt or network header in any mg_core source or header (worktrees no longer build the core tree; the
    # self-test injects each include class into a temporary copy and expects a refusal).
    add_test(NAME governance.qt_free_core COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/qt_free_core_check.py")
    set_tests_properties(governance.qt_free_core PROPERTIES PASS_REGULAR_EXPRESSION "qt_free_core_check: OK")
    add_test(NAME governance.qt_free_core_selftest COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/qt_free_core_check.py" --self-test)
    set_tests_properties(governance.qt_free_core_selftest PROPERTIES PASS_REGULAR_EXPRESSION "self-test: OK")
    # MG-336: every edit path is listed and ends in the workspace service (inventory checked against the tree).
    add_test(NAME governance.edit_paths_negative COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_edit_paths_check.py")
    add_test(NAME governance.edit_paths COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/edit_paths_check.py")
    set_tests_properties(governance.edit_paths PROPERTIES PASS_REGULAR_EXPRESSION "edit_paths_check: OK")
    # MG-144: threat register traceability, generated threat model and tool-surface policy
    add_test(NAME governance.threat_model_negative COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_threat_check.py")
    add_test(NAME governance.threat_model COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/threat_check.py")
    # MG-145: frozen preregistration, sealed holdout, reproducibility manifest and pending human evidence
    add_test(NAME governance.protocol_negative COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_protocol_check.py")
    add_test(NAME governance.protocol COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/protocol_check.py" check)
    # MG-146: round-2 gate audit (fabricated/stale passes, spec completeness, dependency chain) and owner review
    add_test(NAME governance.round2_audit COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/mg_unittest_parallel.py" "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_round2_audit.py")
    add_test(NAME governance.owner_review COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/ledger.py" owner-review --check)
    # MG-104/MG-295/MG-526: committed REAPER import reports vs the independent SMF reader (no REAPER needed)
    add_test(NAME governance.daw_reaper_reports COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/daw/reaper_report_compare.py"
             "${PROJECT_SOURCE_DIR}/.autonomy/evidence/MG-104")
    set_tests_properties(governance.daw_reaper_reports PROPERTIES PASS_REGULAR_EXPRESSION "daw_reaper_reports: OK")
    # MG-295/MG-104/MG-526: committed Ableton Live import reports vs the independent SMF reader (no Live needed;
    # runs without reports are reported as pending, never as agreement)
    add_test(NAME governance.daw_ableton_reports COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/daw/ableton_report_compare.py"
             "${PROJECT_SOURCE_DIR}/.autonomy/evidence/MG-295")
    set_tests_properties(governance.daw_ableton_reports PROPERTIES PASS_REGULAR_EXPRESSION "daw_ableton_reports: OK")
    # Owner validation scripts (scripts/owner): PowerShell parse, safety rules and side-effect-free dry runs.
    add_test(NAME governance.owner_scripts COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/owner_scripts_check.py")
    set_tests_properties(governance.owner_scripts PROPERTIES PASS_REGULAR_EXPRESSION "owner_scripts_check: OK" TIMEOUT 600)
    add_test(NAME governance.owner_scripts_selftest COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/owner_scripts_check.py" --self-test)
    add_test(NAME governance.baseline_report COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/baseline_check.py" report --check-stale)
    # MG-578: Round 3 migration audit (contiguous 581 IDs, MG-001..301 preserved vs c8955b1 with no status reset,
    # MG-302..581 equal the append manifest and plan; also runs baseline_check and ledger validate) and its negative tests
    add_test(NAME governance.round3_migration COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/round3_migration_check.py" check)
    set_tests_properties(governance.round3_migration PROPERTIES PASS_REGULAR_EXPRESSION "round3 migration: OK" TIMEOUT 300)
    add_test(NAME governance.round3_migration_negative COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/mg_unittest_parallel.py" "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_round3_migration.py")
    # MG-582: Round 4 migration audit (Round 3 plan archived byte-identical, 29 active entries equal the owner plan,
    # manifest equals the plan, ledger pre-extend 581 or extended 610 with prior records unchanged vs round4 baseline)
    # and the negative suites of the audit and of `ledger.py extend --round 4` (temporary copies only)
    add_test(NAME governance.round4_migration COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/round4_migration_check.py" check)
    set_tests_properties(governance.round4_migration PROPERTIES PASS_REGULAR_EXPRESSION "round4 migration: OK" TIMEOUT 300)
    add_test(NAME governance.round4_migration_negative COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/mg_unittest_parallel.py" "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_round4_migration.py")
    set_tests_properties(governance.round4_migration_negative PROPERTIES TIMEOUT 600)
    add_test(NAME governance.ledger_extend_negative COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/mg_unittest_parallel.py" "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_ledger_extend.py")
    set_tests_properties(governance.ledger_extend_negative PROPERTIES TIMEOUT 600)
    # MG-612: Round 5 migration audit (Round 4 plan archived byte-identical, 32 active entries equal the owner plan,
    # manifest equals the plan, ledger pre-extend 611 or extended 643 with prior records unchanged vs round5 baseline)
    # and the negative suites of the audit and of `ledger.py extend --round 5` (temporary copies only)
    add_test(NAME governance.round5_migration COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/round5_migration_check.py" check)
    set_tests_properties(governance.round5_migration PROPERTIES PASS_REGULAR_EXPRESSION "round5 migration: OK" TIMEOUT 300)
    add_test(NAME governance.round5_migration_negative COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/mg_unittest_parallel.py" "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_round5_migration.py")
    set_tests_properties(governance.round5_migration_negative PROPERTIES TIMEOUT 600)
    add_test(NAME governance.ledger_extend_round5_negative COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/mg_unittest_parallel.py" "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_ledger_extend_round5.py")
    set_tests_properties(governance.ledger_extend_round5_negative PROPERTIES TIMEOUT 600)
    # Round 6 bootstrap preparation: R6 -> MG ids in the proposal mg_order (R6-number order refused), plan entries
    # parse back to the same records, dry-run extend on temporary ledger/plan copies validates (synthetic proposals)
    add_test(NAME governance.round6_bootstrap COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_round6_bootstrap.py")
    set_tests_properties(governance.round6_bootstrap PROPERTIES TIMEOUT 300)
    # MG-644: Round 6 tooling bootstrap - extend --round 6 on ledger copies (643 -> 827, prior records unchanged, refusals)
    # and the Round 6 migration audit (Round 5 archive, active plan, id map, manifest, ledger states, path rules)
    add_test(NAME governance.ledger_extend_round6 COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/mg_unittest_parallel.py" "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_ledger_extend_round6.py")
    set_tests_properties(governance.ledger_extend_round6 PROPERTIES TIMEOUT 600)
    add_test(NAME governance.round6_migration COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/mg_unittest_parallel.py" "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_round6_migration.py")
    set_tests_properties(governance.round6_migration PROPERTIES TIMEOUT 600)
    # MG-649 (R6-245): sealed holdout hash file (72 files + set hash), brief-target schema, no holdout file in the
    # repository, authoring record without instrument paths, R6-245 before batch 5; negative self-tests first
    add_test(NAME governance.r6_holdout_sealed COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/r6/holdout_sealed/check_holdout_sealed.py" --all)
    set_tests_properties(governance.r6_holdout_sealed PROPERTIES LABELS governance PASS_REGULAR_EXPRESSION "holdout sealed: OK" TIMEOUT 300)
    # MG-140: research source register (offline structural check + negative cases on temp copies)
    add_test(NAME governance.research_register COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_research_check.py")
    # RP-174: one-file-per-entry source register (register/), duplicate and union-merge-damage validator, shim,
    # migration round trip and temp-repo merge cases.
    add_test(NAME governance.source_register_duplicates COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/source_register_check.py")
    set_tests_properties(governance.source_register_duplicates PROPERTIES LABELS governance PASS_REGULAR_EXPRESSION "source register: 0 errors, [0-9]+ warnings")
    add_test(NAME governance.source_register_negative COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_source_register_check.py")
    set_tests_properties(governance.source_register_negative PROPERTIES LABELS governance TIMEOUT 300)
    # MG-303 task analysis: every journey step resolves to a committed MG-302 inventory id (Qt-free, both presets).
    add_test(NAME ux.task_analysis COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/task_analysis_check.py")
    add_test(NAME ux.task_analysis_negative COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_task_analysis_check.py")
    # MG-290: research backlog (items, evidence, sources, before/after measurements against the committed reports)
    add_test(NAME governance.research_backlog COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/research_backlog.py" check)
    set_tests_properties(governance.research_backlog PROPERTIES PASS_REGULAR_EXPRESSION "research backlog: OK")
    add_test(NAME governance.research_backlog_negative COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_research_backlog.py")
    # MG-317: Round 3 workspace ADR (alternatives, single authority, ownership table, rules) and its negative fixture.
    add_test(NAME governance.workspace_adr COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/workspace_adr_check.py")
    set_tests_properties(governance.workspace_adr PROPERTIES PASS_REGULAR_EXPRESSION "workspace_adr_check: OK")
    add_test(NAME governance.workspace_adr_negative COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/workspace_adr_check.py"
             --adr "${MG_FIXTURE_DIR}/workspace/adr_negative.md")
    set_tests_properties(governance.workspace_adr_negative PROPERTIES WILL_FAIL TRUE)
    # MG-319: independent SQLite oracle (Python sqlite3, test-time only) executes the schema, seed and negative fixtures.
    add_test(NAME governance.workspace_schema_oracle COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_workspace_schema.py")
    set_tests_properties(governance.workspace_schema_oracle PROPERTIES PASS_REGULAR_EXPRESSION "workspace_schema_oracle: OK")
    # MG-320: independent hash oracle (Python hashlib) over the envelope components dumped by the core check.
    add_test(NAME governance.workspace_envelope_oracle COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_workspace_envelope.py"
             $<TARGET_FILE:mg_core_tests> --program workspace_envelope_core_check "${CMAKE_CURRENT_BINARY_DIR}/workspace_envelope_oracle")
    set_tests_properties(governance.workspace_envelope_oracle PROPERTIES PASS_REGULAR_EXPRESSION "workspace_envelope_oracle: OK")
    # MG-322: no direct database access outside the storage adapter; every contract command implemented.
    add_test(NAME governance.workspace_access COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/workspace_access_check.py")
    set_tests_properties(governance.workspace_access PROPERTIES PASS_REGULAR_EXPRESSION "workspace_access_check: OK")
    add_test(NAME governance.workspace_access_negative COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/workspace_access_check.py"
             --root "${MG_FIXTURE_DIR}/workspace/access_negative")
    set_tests_properties(governance.workspace_access_negative PROPERTIES WILL_FAIL TRUE)
    # MG-323: values spliced into adapter SQL text are reported (both call sites of the fixture).
    add_test(NAME governance.workspace_access_negative_sql COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/workspace_access_check.py"
             --root "${MG_FIXTURE_DIR}/workspace/access_negative_sql")
    set_tests_properties(governance.workspace_access_negative_sql PROPERTIES
        PASS_REGULAR_EXPRESSION "spliced.cpp:4 .*\n.*spliced.cpp:6 ")

    # MG-315: Round 3 evaluation protocol (owner walkthroughs, optional consenting sessions, accessibility, local
    # instrumentation); rejects automation or owner walkthroughs presented as participant research.
    add_test(NAME governance.evaluation_protocol COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/evaluation_protocol_check.py")
    set_tests_properties(governance.evaluation_protocol PROPERTIES PASS_REGULAR_EXPRESSION "evaluation protocol: OK")
    add_test(NAME governance.evaluation_protocol_negative COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_evaluation_protocol_check.py")
    set_tests_properties(governance.evaluation_protocol_negative PROPERTIES PASS_REGULAR_EXPRESSION "evaluation protocol selftest: all [0-9]+ defects detected")
    # MG-540: owner Narrator and high-contrast walkthrough (scripts, records, limitations; results only when recorded).
    add_test(NAME governance.accessibility_review COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/accessibility_review_check.py")
    set_tests_properties(governance.accessibility_review PROPERTIES PASS_REGULAR_EXPRESSION "accessibility review: OK")
    add_test(NAME governance.accessibility_review_negative COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/accessibility_review_check.py" --self-test)
    set_tests_properties(governance.accessibility_review_negative PROPERTIES PASS_REGULAR_EXPRESSION "accessibility review selftest: all [0-9]+ defects detected")
    # MG-541: no unsupported accessibility claim in docs, accessibility specs or user-visible studio strings.
    add_test(NAME governance.accessibility_claims COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/accessibility_claims_check.py")
    set_tests_properties(governance.accessibility_claims PROPERTIES PASS_REGULAR_EXPRESSION "accessibility claims: OK")
    add_test(NAME governance.accessibility_claims_negative COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/accessibility_claims_check.py" --self-test)
    set_tests_properties(governance.accessibility_claims_negative PROPERTIES PASS_REGULAR_EXPRESSION "accessibility claims selftest: all [0-9]+ claims detected")
    # MG-608: Round 4 accessibility gate report (surfaces from the gate test, owner rows pending, no unsupported claims).
    add_test(NAME governance.round4_accessibility_gate COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/round4_accessibility_gate_check.py")
    set_tests_properties(governance.round4_accessibility_gate PROPERTIES PASS_REGULAR_EXPRESSION "round4 accessibility gate: OK surfaces=18")
    add_test(NAME governance.round4_accessibility_gate_negative COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/round4_accessibility_gate_check.py" --self-test)
    set_tests_properties(governance.round4_accessibility_gate_negative PROPERTIES PASS_REGULAR_EXPRESSION "round4 accessibility gate selftest: all 6 defects detected")
    # MG-495: provider privacy notice and review (recipients, unknown retention, no unattributed blanket privacy or
    # zero-retention claims) and its negative self-test.
    add_test(NAME governance.provider_privacy COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/provider_privacy_check.py")
    set_tests_properties(governance.provider_privacy PROPERTIES PASS_REGULAR_EXPRESSION "provider privacy: OK")
    add_test(NAME governance.provider_privacy_negative COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_provider_privacy_check.py")
    set_tests_properties(governance.provider_privacy_negative PROPERTIES PASS_REGULAR_EXPRESSION "provider privacy selftest: all [0-9]+ defects detected")
    # MG-301: final reconciliation (negative suite on synthetic temp repositories; live integrity verify, where
    # pending features are listed as next actions and only integrity errors fail)
    add_test(NAME governance.final_reconcile_negative COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/mg_unittest_parallel.py" "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_final_reconcile.py")
    set_tests_properties(governance.final_reconcile_negative PROPERTIES TIMEOUT 600)
    add_test(NAME governance.final_reconcile COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/final_reconcile.py" verify)
    set_tests_properties(governance.final_reconcile PROPERTIES PASS_REGULAR_EXPRESSION "final reconciliation: (incomplete|complete)" TIMEOUT 300)
    # MG-580: final reconciliation over all 581 IDs when the ledger declares the Round 3 extension (synthetic 581-ID
    # repositories; the MG-301 suite above stays unchanged)
    add_test(NAME governance.final_reconcile_round3_negative COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/mg_unittest_parallel.py" "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_final_reconcile_round3.py")
    set_tests_properties(governance.final_reconcile_round3_negative PROPERTIES TIMEOUT 900)
    # MG-610: Round 4 summary of the final reconciliation (611-ID synthetic repositories: incomplete while MG-607/609/610
    # are pending, complete once they pass, owner checks never counted as passed, R13)
    add_test(NAME governance.final_reconcile_round4_negative COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_final_reconcile_round4.py")
    set_tests_properties(governance.final_reconcile_round4_negative PROPERTIES TIMEOUT 900)
    # MG-584: Round 4 information-architecture catalogue covers every inventory menu, action, dock, dialog and Studio 2.0
    # dock tab; no primary item homed only in the View menu, Panels tab or palette; negative self-test on temp repos.
    add_test(NAME governance.ia_catalogue COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/ia_catalogue_check.py")
    set_tests_properties(governance.ia_catalogue PROPERTIES PASS_REGULAR_EXPRESSION "ia catalogue: [0-9]+ items, [0-9]+ inventory ids covered, 0 orphans, 0 defects")
    add_test(NAME governance.ia_catalogue_negative COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_ia_catalogue_check.py")
    set_tests_properties(governance.ia_catalogue_negative PROPERTIES PASS_REGULAR_EXPRESSION "ia catalogue selftest: all [0-9]+ defects detected")
    # MG-571: release readiness gate (negative suite on synthetic temp repositories; live verify: one status per area,
    # owner-pending listed, release always HOLD; only integrity errors fail)
    add_test(NAME governance.release_readiness_negative COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/mg_unittest_parallel.py" "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_release_readiness.py")
    set_tests_properties(governance.release_readiness_negative PROPERTIES TIMEOUT 600)
    add_test(NAME governance.release_readiness COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/release_readiness.py" verify)
    set_tests_properties(governance.release_readiness PROPERTIES PASS_REGULAR_EXPRESSION "release readiness integrity: OK[\r\n]+release readiness: (go|pending|no-go). release: HOLD \\(OD-4\\)" TIMEOUT 300)
    # RP-173 integrity (MG-643 FR-010, MG-619 FR-016): final_reconcile, release_readiness and the Round 5 handoff and
    # migration checks run under a guard that refuses sockets, ref-writing git commands and writes outside temp; tags
    # and the ledger byte-identical afterwards; the plan lint sources use no file or network API.
    add_test(NAME governance.reconcile_no_side_effects COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_reconcile_no_side_effects.py")
    set_tests_properties(governance.reconcile_no_side_effects PROPERTIES PASS_REGULAR_EXPRESSION "reconcile no side effects: OK" TIMEOUT 600)
    # MG-581: Round 3 handoff (open work and owner actions complete against the live ledger, limitations cite evidence,
    # checkpoint current)
    add_test(NAME governance.handoff COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/handoff_check.py")
    set_tests_properties(governance.handoff PROPERTIES PASS_REGULAR_EXPRESSION "handoff: OK")
    add_test(NAME governance.handoff_negative COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/handoff_check.py" --self-test)
    set_tests_properties(governance.handoff_negative PROPERTIES PASS_REGULAR_EXPRESSION "handoff selftest: all [0-9]+ defects detected" TIMEOUT 300)
    # MG-579: release and packaging documentation (Qt modules equal the build, owner decisions, owner-only checks
    # separated, README accuracy, no publication claim)
    add_test(NAME governance.release_docs COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/release_docs_check.py")
    set_tests_properties(governance.release_docs PROPERTIES PASS_REGULAR_EXPRESSION "release docs: OK")
    add_test(NAME governance.release_docs_negative COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/release_docs_check.py" --self-test)
    set_tests_properties(governance.release_docs_negative PROPERTIES PASS_REGULAR_EXPRESSION "release docs selftest: all [0-9]+ defects detected" TIMEOUT 300)

    # MG-304..MG-308: Round 3 human-factors research notes (structure, sources, traceability, no observed-user claims)
    add_test(NAME research.round3_mg304 COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/round3_research_check.py" --feature MG-304)
    set_tests_properties(research.round3_mg304 PROPERTIES PASS_REGULAR_EXPRESSION "round3 research MG-304: OK \\(18/18 guidelines traced")
    add_test(NAME research.round3_mg305 COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/round3_research_check.py" --feature MG-305)
    set_tests_properties(research.round3_mg305 PROPERTIES PASS_REGULAR_EXPRESSION "round3 research MG-305: OK \\([0-9]+ findings, 18/18 heuristics assessed")
    add_test(NAME research.round3_mg306 COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/round3_research_check.py" --feature MG-306)
    set_tests_properties(research.round3_mg306 PROPERTIES PASS_REGULAR_EXPRESSION "round3 research MG-306: OK \\([0-9]+ conventions, [4-5] verified DAWs")
    add_test(NAME research.round3_mg307 COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/round3_research_check.py" --feature MG-307)
    set_tests_properties(research.round3_mg307 PROPERTIES PASS_REGULAR_EXPRESSION "round3 research MG-307: OK \\(([5-9]|[1-9][0-9]+) primary studies")
    add_test(NAME research.round3_mg308 COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/round3_research_check.py" --feature MG-308)
    set_tests_properties(research.round3_mg308 PROPERTIES PASS_REGULAR_EXPRESSION "round3 research MG-308: OK \\([0-9]+ checklist items, 17/17 required criteria")
    add_test(NAME research.round3_negative COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/mg_unittest_parallel.py" "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_round3_research_check.py")
    # MG-300: documentation checker driven by the built tools (verified examples, count markers, generated MGL pages,
    # removed-model rule, internal links, sample compositions) and its negative self-test.
    # midigenesis_ws needs Qt (mg_workspace_qt): the Qt-free core preset has no such target and skips the CLI examples.
    set(_mg_docs_ws_args)
    if(TARGET midigenesis_ws)
        set(_mg_docs_ws_args --ws $<TARGET_FILE:midigenesis_ws>)
    endif()
    add_test(NAME docs.check COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/docs_check.py"
        --midigenesis $<TARGET_FILE:midigenesis> --mcp $<TARGET_FILE:midigenesis_mcp> --metric-tool $<TARGET_FILE:mg_core_tests> --program metric_tool
        ${_mg_docs_ws_args})
    set_tests_properties(docs.check PROPERTIES TIMEOUT 900 PASS_REGULAR_EXPRESSION "docs check: [0-9]+ blocks/[0-9]+ commands verified, .*[^0-9] 0 defects")
    # MG-572: midigenesis_ws (mg_workspace_qt) needs the Qt runtime and its SQL driver plugin, as workspace.ws_cli_process.
    set_tests_properties(docs.check PROPERTIES ENVIRONMENT "PATH=${MG_QT_BIN_DIR}\;$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-149 follow-up: docs/mgl/grammar.md names every lexer keyword (src/mgl/lexer.cpp) and every mgl example in it
    # validates with the built CLI; negative self-test injects one defect per rule.
    add_test(NAME docs.mgl_grammar_complete COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/check_mgl_grammar_doc.py"
        --midigenesis $<TARGET_FILE:midigenesis>)
    set_tests_properties(docs.mgl_grammar_complete PROPERTIES TIMEOUT 300
        PASS_REGULAR_EXPRESSION "mgl grammar doc: OK keywords=[0-9]+ examples=[0-9]+ validated=[1-9]")
    add_test(NAME docs.mgl_grammar_complete_negative COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/check_mgl_grammar_doc.py"
        --midigenesis $<TARGET_FILE:midigenesis> --self-test)
    set_tests_properties(docs.mgl_grammar_complete_negative PROPERTIES TIMEOUT 300
        PASS_REGULAR_EXPRESSION "mgl grammar doc selftest: all [0-9]+ defects detected")
    # MG-572..MG-574: Round 3 user guides - schema tables and migration numbers, menu paths and keys, cited tests
    # (registered names from ctest itself), workflow traceability, native screenshots and links; negative self-test.
    foreach(_guide_feature 572 573 574)
        add_test(NAME docs.round3_guide_mg${_guide_feature} COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/round3_guides_check.py"
            --feature MG-${_guide_feature} --ctest "${CMAKE_CTEST_COMMAND}" --build-dir "${CMAKE_BINARY_DIR}" --config $<CONFIG>)
        set_tests_properties(docs.round3_guide_mg${_guide_feature} PROPERTIES TIMEOUT 300
            PASS_REGULAR_EXPRESSION "round3 guide MG-${_guide_feature}: OK")
    endforeach()
    # MG-605: panel reference generated from the MG-584 IA catalogue; fails on an undocumented, extra or stale entry.
    add_test(NAME docs.panel_reference COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/panel_reference.py")
    set_tests_properties(docs.panel_reference PROPERTIES PASS_REGULAR_EXPRESSION "panel reference: [0-9]+ entries, [0-9]+ groups, 0 defects")
    add_test(NAME docs.panel_reference_negative COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_panel_reference.py")
    set_tests_properties(docs.panel_reference_negative PROPERTIES PASS_REGULAR_EXPRESSION "panel reference selftest: all [0-9]+ defects detected")
    # MG-606: Round 4 scripted journeys summary, rendered from the task success record (scripted, not a usability result).
    add_test(NAME docs.round4_scripted_journeys COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/round4_journeys_report.py")
    set_tests_properties(docs.round4_scripted_journeys PROPERTIES PASS_REGULAR_EXPRESSION "round4 scripted journeys: OK journeys=8 runs=3")
    # Fix after MG-180 (research mismatch item 4): the documented audit/wire-log field lists equal the code's lists.
    add_test(NAME docs.audit_fields COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/audit_fields_doc_check.py")
    set_tests_properties(docs.audit_fields PROPERTIES PASS_REGULAR_EXPRESSION "audit_fields_doc_check: OK")
    add_test(NAME docs.audit_fields_selftest COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/audit_fields_doc_check.py" --self-test)
    set_tests_properties(docs.audit_fields_selftest PROPERTIES PASS_REGULAR_EXPRESSION "audit_fields_doc_check: self-test OK")
    add_test(NAME docs.round4_scripted_journeys_negative COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/round4_journeys_report.py" --self-test)
    set_tests_properties(docs.round4_scripted_journeys_negative PROPERTIES PASS_REGULAR_EXPRESSION "round4 scripted journeys selftest: all 5 defects detected")
    # MG-604: the AI-first quickstart (same file as MG-573) - eleven flow steps in order, no retired or obsolete menu
    # paths, plus the MG-573 rules (menus, keys, cited tests, workflow traceability, native screenshots, links).
    add_test(NAME docs.round4_guide_mg604 COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/round3_guides_check.py"
        --feature MG-604 --ctest "${CMAKE_CTEST_COMMAND}" --build-dir "${CMAKE_BINARY_DIR}" --config $<CONFIG>)
    set_tests_properties(docs.round4_guide_mg604 PROPERTIES TIMEOUT 300 PASS_REGULAR_EXPRESSION "round3 guide MG-604: OK")
    add_test(NAME docs.round3_guides_negative COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_round3_guides_check.py")
    set_tests_properties(docs.round3_guides_negative PROPERTIES TIMEOUT 300
        PASS_REGULAR_EXPRESSION "round3 guides selftest: all [0-9]+ defects detected")
    add_test(NAME docs.check_negative COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_docs_check.py" $<TARGET_FILE:midigenesis>)
    set_tests_properties(docs.check_negative PROPERTIES TIMEOUT 900 PASS_REGULAR_EXPRESSION "docs check selftest: all [0-9]+ defects detected")
    add_test(NAME oracle.rng_reference COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/oracles/xoshiro_oracle.py" 0)
    set_tests_properties(oracle.rng_reference PROPERTIES PASS_REGULAR_EXPRESSION "^0x99ec5f36cb75f2b4 ")
    # test_ledger.py writes a private .autonomy/evidence/_selftest-<pid>-<id>.log per case; baseline_negative copies
    # .autonomy and skips those logs. The lock keeps the two apart without serializing the whole suite.
    set_tests_properties(governance.ledger_validator governance.baseline_negative PROPERTIES RESOURCE_LOCK mg_autonomy_evidence)
    # MG-258+: independent stdlib recomputation of the round-2 metric families from dumped fixture notes.
    add_test(NAME oracle.metric_families COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/oracles/metric_family_oracle.py" "$<TARGET_FILE:mg_core_tests>" --program metric_tool)
    set_tests_properties(oracle.metric_families PROPERTIES PASS_REGULAR_EXPRESSION "fixtures, 0 mismatches")
    # MG-273: independent recomputation of calibration quantiles, bands and held-out coverage.
    add_test(NAME oracle.metric_calibration COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/oracles/calibration_oracle.py" "$<TARGET_FILE:mg_core_tests>" --program metric_tool)
    set_tests_properties(oracle.metric_calibration PROPERTIES PASS_REGULAR_EXPRESSION "targets, 0 mismatches" TIMEOUT 600)
    # MG-274: brute-force Pareto dominance and front oracle on synthetic objective vectors.
    add_test(NAME oracle.multiobjective_ranking COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/oracles/ranking_oracle.py" "$<TARGET_FILE:mg_core_tests>" --program metric_tool)
    set_tests_properties(oracle.multiobjective_ranking PROPERTIES PASS_REGULAR_EXPRESSION "policies, 0 mismatches")
    # MG-285: brute-force signed-rank enumeration and Holm oracle on constructed differences (no ratings).
    add_test(NAME oracle.study_statistics COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/oracles/study_stats_oracle.py" "$<TARGET_FILE:mg_core_tests>" --program study_tool)
    set_tests_properties(oracle.study_statistics PROPERTIES PASS_REGULAR_EXPRESSION "cases, 0 mismatches")
    # MG-287: independent Spearman, Kendall tau-b and Krippendorff alpha oracle on constructed data (no ratings).
    add_test(NAME oracle.validity_statistics COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/oracles/validity_stats_oracle.py" "$<TARGET_FILE:mg_core_tests>" --program validity_tool)
    set_tests_properties(oracle.validity_statistics PROPERTIES PASS_REGULAR_EXPRESSION "cases, 0 mismatches")
    # Round 3 UX/design document checks (MG-309..MG-313).
    include("${CMAKE_CURRENT_SOURCE_DIR}/round3_ux.cmake")
    # Round 3 research review gate (MG-316).
    include("${CMAKE_CURRENT_SOURCE_DIR}/round3_research.cmake")
    # Round 3 documentation guides (MG-575..MG-577).
    include("${CMAKE_CURRENT_SOURCE_DIR}/round3_guides.cmake")
    # Round 4 research notes (MG-583 onward).
    include("${CMAKE_CURRENT_SOURCE_DIR}/round4_research.cmake")
    # Round 5 research notes (MG-613 onward).
    include("${CMAKE_CURRENT_SOURCE_DIR}/round5_research.cmake")
    # MG-650 (R6-247) claims-code alignment checks (README, engines guide, MG-215 amendment).
    include("${CMAKE_CURRENT_SOURCE_DIR}/r6/claims_docs/claims_docs.cmake")
endif()

# Catalog fixture/doc generator (explicit developer tool, not a test).
# MG-141: frozen round-1 musical benchmark baseline (Qt-free; built in every preset)
mg_test_program(mg_core_tests baseline_tool tools/baseline_tool.cpp)
target_link_libraries(baseline_tool PRIVATE mg_core)
mg_apply_flags(baseline_tool)
add_test(NAME benchmark.round1_baseline COMMAND mg_core_tests baseline_tool check "${PROJECT_SOURCE_DIR}")
if(Python3_FOUND)
    add_test(NAME benchmark.round1_tool_mutation COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_baseline_tool.py")
    set_tests_properties(benchmark.round1_tool_mutation PROPERTIES ENVIRONMENT "MG_BASELINE_TOOL=$<TARGET_FILE:mg_core_tests>;MG_BASELINE_TOOL_PROGRAM=baseline_tool")
    add_test(NAME benchmark.round1_audit_unit COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_benchmark_audit.py")
    add_test(NAME benchmark.round1_audit COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/benchmark_audit.py" --check-stale)
endif()
mg_test_program(mg_core_tests catalog_tool tools/catalog_tool.cpp)
target_link_libraries(catalog_tool PRIVATE mg_core)
mg_apply_flags(catalog_tool)
# MG-252: catalog integration (metadata, vocabulary, >= 250 target, fixture runs, MGL reachability, genre-profile
# references, docs/catalog/integration.md freshness) and its negative self-test; Qt-free, every preset.
add_test(NAME catalog.integration COMMAND mg_core_tests catalog_tool integration-check "${PROJECT_SOURCE_DIR}")
set_tests_properties(catalog.integration PROPERTIES TIMEOUT 600 PASS_REGULAR_EXPRESSION "\\(target 250\\), 0 gaps, report fresh")
add_test(NAME catalog.integration_negative COMMAND mg_core_tests catalog_tool integration-selftest)
set_tests_properties(catalog.integration_negative PROPERTIES PASS_REGULAR_EXPRESSION "integration selftest: all [0-9]+ defects detected")
# MG-253: multi-seed semantic diversity, near-duplicates, coverage matrix (5 contexts x 8 seeds), alias audit and
# instability; docs/catalog/semantic-diversity.md freshness; negative self-test. Qt-free, every preset.
add_test(NAME catalog.semantic_diversity COMMAND mg_core_tests catalog_tool diversity-check "${PROJECT_SOURCE_DIR}")
set_tests_properties(catalog.semantic_diversity PROPERTIES TIMEOUT 900 PASS_REGULAR_EXPRESSION "strategies, 0 violations, report fresh")
add_test(NAME catalog.semantic_diversity_negative COMMAND mg_core_tests catalog_tool diversity-selftest)
set_tests_properties(catalog.semantic_diversity_negative PROPERTIES PASS_REGULAR_EXPRESSION "diversity selftest: all [0-9]+ defects detected")
# MG-255: generator discovery lab. Every committed research cycle in docs/lab/cycles is rerun from its brief and must
# reproduce report.json/report.md exactly, promotions must match docs/lab/promoted.json and reproduce, >= 5 cycles
# successful; negative self-test with an independent objective/Pareto oracle. Qt-free, every preset.
mg_test_program(mg_core_tests lab_tool tools/lab_tool.cpp)
target_link_libraries(lab_tool PRIVATE mg_core)
mg_apply_flags(lab_tool)
add_test(NAME catalog.discovery_lab COMMAND mg_core_tests lab_tool check "${PROJECT_SOURCE_DIR}")
set_tests_properties(catalog.discovery_lab PROPERTIES TIMEOUT 1200
    PASS_REGULAR_EXPRESSION "lab check: [0-9]+ cycles reproduced, ([5-9]|[1-9][0-9]+) successful, [0-9]+ promoted presets reproduced, 0 problems")
add_test(NAME catalog.discovery_lab_negative COMMAND mg_core_tests lab_tool selftest)
set_tests_properties(catalog.discovery_lab_negative PROPERTIES TIMEOUT 600 PASS_REGULAR_EXPRESSION "lab selftest: all [0-9]+ defects detected")
# Every id reachable from the CLI: `midigenesis catalog <id>` fingerprint equals the committed fixture.
# MG-636: measured engine limits page (min section bars, min register span) must match a fresh measurement.
add_test(NAME catalog.engine_limits COMMAND mg_core_tests catalog_tool limits-check "${PROJECT_SOURCE_DIR}")
set_tests_properties(catalog.engine_limits PROPERTIES TIMEOUT 600 PASS_REGULAR_EXPRESSION "engine_limits: [0-9]+ engines, report fresh")
add_test(NAME catalog.cli_reachability COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>"
    "-DFIXTURES=${PROJECT_SOURCE_DIR}/docs/catalog/fixtures.json" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/catalog_reachability.cmake")
set_tests_properties(catalog.cli_reachability PROPERTIES TIMEOUT 600 PASS_REGULAR_EXPRESSION "catalog_reachability: [0-9]+ ids ok")

# MG-257 metric registry tool + Qt-free frozen-baseline regression (runs in every preset, incl. core-only).
mg_test_program(mg_core_tests metric_tool tools/metric_tool.cpp)
target_link_libraries(metric_tool PRIVATE mg_core)
mg_apply_flags(metric_tool)
add_test(NAME core.metric_baseline COMMAND mg_core_tests metric_tool check "${PROJECT_SOURCE_DIR}")
set_tests_properties(core.metric_baseline PROPERTIES TIMEOUT 300)
# The frozen baseline may never be silently regenerated: freeze must refuse to overwrite it.
add_test(NAME core.metric_freeze_refuses COMMAND mg_core_tests metric_tool freeze "${PROJECT_SOURCE_DIR}/tests/fixtures/metrics/baseline_v1.txt")
set_tests_properties(core.metric_freeze_refuses PROPERTIES WILL_FAIL TRUE)
# MG-275: round-2 catalog target (>= 100 distinct metrics after dedup, complete fields, every id named in tests/).
add_test(NAME core.metric_catalog_target COMMAND mg_core_tests metric_tool catalog-check "${PROJECT_SOURCE_DIR}")
set_tests_properties(core.metric_catalog_target PROPERTIES PASS_REGULAR_EXPRESSION "distinct after dedup \\(target 100\\), 0 field gaps, 0 ids not named")

if(MIDIGENESIS_BUILD_QT)
    mg_test_program(mg_qt_tests bench_tool tools/bench_tool.cpp)
    target_link_libraries(bench_tool PRIVATE mg_qtsupport Qt6::Core)
    mg_apply_flags(bench_tool)
endif()

# Independent oracle over the reference bundle written by test_export (fixture ordering).
if(MIDIGENESIS_BUILD_QT AND Python3_FOUND)
    set_tests_properties(test_export PROPERTIES FIXTURES_SETUP export_bundle)
    add_test(NAME oracle.export_bundle COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/oracles/bundle_oracle.py" "${CMAKE_BINARY_DIR}/artifacts/Composition_ref")
    set_tests_properties(oracle.export_bundle PROPERTIES FIXTURES_REQUIRED export_bundle)
    # MG-295: exact keyswitch / clamp / mixed-chord / lane re-derivation on the articulation fixture.
    set_tests_properties(test_production_midi PROPERTIES FIXTURES_SETUP production_ref)
    add_test(NAME oracle.production_midi_fixture COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/oracles/smf_reader_independent.py"
             "${CMAKE_BINARY_DIR}/artifacts/production_ref/fixture" --project "${CMAKE_BINARY_DIR}/artifacts/production_ref/fixture.mgproj"
             --lanes "${MG_FIXTURE_DIR}/production/lanes_expression.json")
    set_tests_properties(oracle.production_midi_fixture PROPERTIES FIXTURES_REQUIRED production_ref
        PASS_REGULAR_EXPRESSION "production ok: files=[0-9]+ notes=[0-9]+ keyswitches=[1-9][0-9]* lane_events=[1-9][0-9]* mismatches=0")
endif()

# ---- MG-121 CLI integration (headless; same mg_core as the studio) ----
set(MG_CLI_OUT "${CMAKE_BINARY_DIR}/cli-artifacts")
file(MAKE_DIRECTORY "${MG_CLI_OUT}")
add_test(NAME cli.generate COMMAND midigenesis generate --preset progressive_trance --tempo 128 --key D:minor --seed 2026 --out "${MG_CLI_OUT}/ref.mid" --project "${MG_CLI_OUT}/ref.mgproj")
set_tests_properties(cli.generate PROPERTIES FIXTURES_SETUP cli_song PASS_REGULAR_EXPRESSION "bars=160")
add_test(NAME cli.validate_generated COMMAND midigenesis validate "${MG_CLI_OUT}/ref.mid")
add_test(NAME cli.analyze COMMAND midigenesis analyze "${MG_CLI_OUT}/ref.mgproj")
add_test(NAME cli.render COMMAND midigenesis render "${MG_CLI_OUT}/ref.mgproj" --out "${MG_CLI_OUT}/ref.wav")
# MG-102: exported MusicXML validates against the vendored MusicXML 4.0 XSD (MSXML 6, offline; negative control included).
add_test(NAME export.musicxml_xsd
    COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>" "-DXSD=${MG_FIXTURE_DIR}/musicxml/xsd-4.0"
            "-DSCRIPT=${PROJECT_SOURCE_DIR}/scripts/validate_musicxml.ps1" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/musicxml_xsd"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/musicxml_xsd_test.cmake")
set_tests_properties(export.musicxml_xsd PROPERTIES PASS_REGULAR_EXPRESSION "musicxml_xsd: OK")
# MG-142: the same exports validated by a second, independent validator (.NET System.Xml.Schema; offline).
add_test(NAME export.musicxml_xsd_dotnet
    COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>" "-DXSD=${MG_FIXTURE_DIR}/musicxml/xsd-4.0" -DENGINE=dotnet
            "-DSCRIPT=${PROJECT_SOURCE_DIR}/scripts/validate_musicxml.ps1" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/musicxml_xsd_dotnet"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/musicxml_xsd_test.cmake")
set_tests_properties(export.musicxml_xsd_dotnet PROPERTIES PASS_REGULAR_EXPRESSION "musicxml_xsd: OK \\(dotnet\\)")
# MG-250: `generate --preset <genre profile>` uses the profile's metre (3/4 waltz, 6/8 jig), historical presets stay 4/4.
if(Python3_EXECUTABLE)
  foreach(_pm "jazz_waltz|3/4" "celtic_jig|6/8" "synthwave|4/4")
    string(REPLACE "|" ";" _pml "${_pm}")
    list(GET _pml 0 _pp)
    list(GET _pml 1 _pmeter)
    add_test(NAME cli.generate_profile_metre_${_pp}
        COMMAND ${CMAKE_COMMAND} -E chdir "${CMAKE_CURRENT_BINARY_DIR}" ${CMAKE_COMMAND} -E env --
                $<TARGET_FILE:midigenesis> generate --preset ${_pp} --seed 5 --out "${CMAKE_CURRENT_BINARY_DIR}/metre_${_pp}.mid")
    add_test(NAME cli.generate_profile_metre_${_pp}_check
        COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/midi_info.py" "${CMAKE_CURRENT_BINARY_DIR}/metre_${_pp}.mid")
    set_tests_properties(cli.generate_profile_metre_${_pp}_check PROPERTIES DEPENDS cli.generate_profile_metre_${_pp}
        PASS_REGULAR_EXPRESSION "timesig=${_pmeter}")
  endforeach()
endif()
add_test(NAME cli.export COMMAND midigenesis export "${MG_CLI_OUT}/ref.mgproj" --dir "${MG_CLI_OUT}" --name Composition_cli)
add_test(NAME cli.reproduce COMMAND midigenesis reproduce "${MG_CLI_OUT}/Composition_cli/generation_settings.json")
add_test(NAME cli.catalog COMMAND midigenesis catalog)
add_test(NAME cli.prompt COMMAND midigenesis generate --prompt "calm ambient piece at 70 bpm in C major, 1 minute" --seed 3 --out "${MG_CLI_OUT}/prompt.mid")
add_test(NAME cli.batch COMMAND midigenesis batch "${CMAKE_CURRENT_SOURCE_DIR}/fixtures/cli_batch.json" --dir "${MG_CLI_OUT}/batch")
add_test(NAME cli.bad_preset COMMAND midigenesis generate --preset nope --out "${MG_CLI_OUT}/x.mid")
add_test(NAME cli.missing_file COMMAND midigenesis analyze "${MG_CLI_OUT}/does-not-exist.mgproj")
set_tests_properties(cli.validate_generated cli.analyze cli.render cli.export PROPERTIES FIXTURES_REQUIRED cli_song)
set_tests_properties(cli.export PROPERTIES FIXTURES_SETUP cli_bundle)
# Research mismatch item 10 (C08): `export` prints every same-key overlap the SMF v2 writer rewrites (never silent).
add_test(NAME cli.export_midi_rewritten_song COMMAND midigenesis generate --preset progressive_trance --seed 104 --out "${MG_CLI_OUT}/rewritten.mid" --project "${MG_CLI_OUT}/rewritten.mgproj")
add_test(NAME cli.export_midi_rewritten COMMAND midigenesis export "${MG_CLI_OUT}/rewritten.mgproj" --dir "${MG_CLI_OUT}" --name Rewritten_cli --no-audio)
set_tests_properties(cli.export_midi_rewritten_song PROPERTIES FIXTURES_SETUP cli_rewritten)
set_tests_properties(cli.export_midi_rewritten PROPERTIES FIXTURES_REQUIRED cli_rewritten
    PASS_REGULAR_EXPRESSION "midi_rewritten: track [0-9]+ '[^']*' key [0-9]+: note [0-9]+ at tick [0-9]+ ends at tick [0-9]+ instead of [0-9]+ before note")
set_tests_properties(cli.reproduce PROPERTIES FIXTURES_REQUIRED cli_bundle PASS_REGULAR_EXPRESSION "identical")
set_tests_properties(cli.analyze PROPERTIES PASS_REGULAR_EXPRESSION "\"harmony.scale_alignment\"")
# MG-617: analyze reports which tracks formed the melody line.
add_test(NAME cli.analyze_melody_source COMMAND midigenesis analyze "${MG_CLI_OUT}/ref.mgproj")
set_tests_properties(cli.analyze_melody_source PROPERTIES FIXTURES_REQUIRED cli_song PASS_REGULAR_EXPRESSION "\"melodySource\": {[^}]*\"kind\": \"(lead|theme|fallback|none)\"")
# MG-121 follow-up (paper/code mismatch item 13): `analyze --all` reports every catalogue metric; the default stays at 39.
if(Python3_EXECUTABLE)
  add_test(NAME cli.analyze_all_metrics COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/analyze_all_check.py"
           $<TARGET_FILE:midigenesis> "${MG_CLI_OUT}/ref.mgproj" "${PROJECT_SOURCE_DIR}/docs/metrics/metric-registry.json")
  set_tests_properties(cli.analyze_all_metrics PROPERTIES FIXTURES_REQUIRED cli_song PASS_REGULAR_EXPRESSION "analyze_all_check: OK metrics=[0-9]+")
endif()
# MG-648 (R6-027): `export` writes export_report.json equal to the golden report of the planted fixture, prints the
# export_report/export_drop lines, and a removed golden item is detected.
if(Python3_EXECUTABLE)
  add_test(NAME cli.r6_export_report COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/r6_export_report_check.py"
           $<TARGET_FILE:midigenesis> "${MG_FIXTURE_DIR}/r6_export/planted.mgproj" "${MG_FIXTURE_DIR}/r6_export/planted.export_report.json"
           "${CMAKE_CURRENT_BINARY_DIR}/r6_export_report")
  set_tests_properties(cli.r6_export_report PROPERTIES PASS_REGULAR_EXPRESSION "r6_export_report_check: OK items=[0-9]+")
endif()
set_tests_properties(cli.catalog PROPERTIES PASS_REGULAR_EXPRESSION "292 strategies")
# MG-300: genre profiles accepted by `generate --preset` (count source for the documentation checker).
add_test(NAME cli.presets COMMAND midigenesis presets)
set_tests_properties(cli.presets PROPERTIES PASS_REGULAR_EXPRESSION "progressive_trance\t[a-z]+\t4/4\t.*historical.*\n[0-9]+ presets")
add_test(NAME cli.presets_rejects_arguments COMMAND midigenesis presets extra)
set_tests_properties(cli.presets_rejects_arguments PROPERTIES WILL_FAIL TRUE)
# MG-634: prompt aliases (list, resolve, announced fallback) and analysis profile source/basis for every preset.
add_test(NAME cli.aliases COMMAND midigenesis aliases)
set_tests_properties(cli.aliases PROPERTIES PASS_REGULAR_EXPRESSION "lofi\tlofi_hiphop\tsynonym\n.*\n[0-9]+ aliases")
add_test(NAME cli.aliases_rejects_arguments COMMAND midigenesis aliases extra)
set_tests_properties(cli.aliases_rejects_arguments PROPERTIES WILL_FAIL TRUE)
add_test(NAME cli.aliases_resolve_lofi COMMAND midigenesis aliases --resolve "lofi")
set_tests_properties(cli.aliases_resolve_lofi PROPERTIES PASS_REGULAR_EXPRESSION "\"preset\": \"lofi_hiphop\"")
add_test(NAME cli.aliases_resolve_boom_bap COMMAND midigenesis aliases --resolve "boom bap")
set_tests_properties(cli.aliases_resolve_boom_bap PROPERTIES PASS_REGULAR_EXPRESSION "\"preset\": \"boom_bap\"")
add_test(NAME cli.aliases_resolve_pop COMMAND midigenesis aliases --resolve "pop")
set_tests_properties(cli.aliases_resolve_pop PROPERTIES PASS_REGULAR_EXPRESSION "\"preset\": \"pop\"")
add_test(NAME cli.aliases_resolve_fallback COMMAND midigenesis aliases --resolve "a song about the sea")
set_tests_properties(cli.aliases_resolve_fallback PROPERTIES PASS_REGULAR_EXPRESSION "\"announcement\": \"no genre word in the prompt matched a preset. using the default preset progressive_trance.*\"fallback\": true")
add_test(NAME cli.aliases_resolve_mixed COMMAND midigenesis aliases --resolve "jazz and rock fusion")
set_tests_properties(cli.aliases_resolve_mixed PROPERTIES PASS_REGULAR_EXPRESSION "\"matched\": \"jazz\".*\"preset\": \"jazz\"")
add_test(NAME cli.aliases_resolve_mixed_announced COMMAND midigenesis aliases --resolve "jazz and rock fusion")
set_tests_properties(cli.aliases_resolve_mixed_announced PROPERTIES PASS_REGULAR_EXPRESSION "also matched: rock [(]not used[)]")
add_test(NAME cli.prompt_preset_lofi COMMAND midigenesis generate --prompt "lofi hip hop" --seed 1 --out "${MG_CLI_OUT}/prompt_lofi.mid")
set_tests_properties(cli.prompt_preset_lofi PROPERTIES PASS_REGULAR_EXPRESSION "prompt preset: lofi_hiphop [(]matched \"lofi hip hop\"[)][^a-z]+wrote ")
add_test(NAME cli.prompt_preset_fallback COMMAND midigenesis generate --prompt "a song about the sea" --seed 1 --out "${MG_CLI_OUT}/prompt_sea.mid")
set_tests_properties(cli.prompt_preset_fallback PROPERTIES PASS_REGULAR_EXPRESSION "notice: no genre word in the prompt matched a preset. using the default preset progressive_trance")
add_test(NAME cli.prompt_preset_override COMMAND midigenesis generate --prompt "lofi hip hop" --preset jazz --seed 1 --out "${MG_CLI_OUT}/prompt_override.mid")
set_tests_properties(cli.prompt_preset_override PROPERTIES PASS_REGULAR_EXPRESSION "prompt preset: lofi_hiphop overridden by --preset jazz")
# MG-064 fix (research RP-164 X8): generate reads a bare tonic and a hyphenated accidental, and announces the default key.
add_test(NAME cli.prompt_key_bare COMMAND midigenesis generate --prompt "Driving rock verse in E with power-chord guitar and steady eighth-note bass" --seed 2026 --out "${MG_CLI_OUT}/prompt_key_bare.mid")
set_tests_properties(cli.prompt_key_bare PROPERTIES PASS_REGULAR_EXPRESSION "prompt key: E major [(]stated \"in E\"[)]")
add_test(NAME cli.prompt_key_flat COMMAND midigenesis generate --prompt "Funky clavinet riff in B-flat minor over syncopated kick and slap bass" --seed 2026 --out "${MG_CLI_OUT}/prompt_key_flat.mid")
set_tests_properties(cli.prompt_key_flat PROPERTIES PASS_REGULAR_EXPRESSION "prompt key: Bb minor [(]stated \"in B-flat minor\"[)]")
add_test(NAME cli.prompt_key_default COMMAND midigenesis generate --prompt "a song in a dark mood" --seed 1 --out "${MG_CLI_OUT}/prompt_key_default.mid")
set_tests_properties(cli.prompt_key_default PROPERTIES PASS_REGULAR_EXPRESSION "notice: key not stated; using [A-G][#b]? [a-z]+ [(]default of preset progressive_trance[)]")
# MG-064 tempo fix (research RP-164 X8): generate reads a stated tempo and a range, and announces the default tempo.
add_test(NAME cli.prompt_tempo_stated COMMAND midigenesis generate --prompt "Lazy late-night jazz trio feel in F at 92 beats per minute" --seed 2026 --out "${MG_CLI_OUT}/prompt_tempo_stated.mid")
set_tests_properties(cli.prompt_tempo_stated PROPERTIES PASS_REGULAR_EXPRESSION "prompt tempo: 92 BPM [(]stated \"92 beats per minute\"[)]")
add_test(NAME cli.prompt_tempo_range COMMAND midigenesis generate --prompt "house groove in A minor, 120-128 bpm" --seed 2026 --out "${MG_CLI_OUT}/prompt_tempo_range.mid")
set_tests_properties(cli.prompt_tempo_range PROPERTIES PASS_REGULAR_EXPRESSION "prompt tempo: 124 BPM [(]stated \"120-128 bpm\", midpoint of the range[)]")
add_test(NAME cli.prompt_tempo_default COMMAND midigenesis generate --prompt "a song in a dark mood" --seed 1 --out "${MG_CLI_OUT}/prompt_tempo_default.mid")
set_tests_properties(cli.prompt_tempo_default PROPERTIES PASS_REGULAR_EXPRESSION "notice: tempo not stated; using [0-9]+ BPM [(]default of preset progressive_trance[)]")
add_test(NAME cli.prompt_tempo_override COMMAND midigenesis generate --prompt "house groove at 124 bpm" --tempo 100 --seed 1 --out "${MG_CLI_OUT}/prompt_tempo_override.mid")
set_tests_properties(cli.prompt_tempo_override PROPERTIES PASS_REGULAR_EXPRESSION "prompt tempo: 124 BPM overridden by --tempo 100")
add_test(NAME cli.analyze_profile_setup COMMAND midigenesis generate --preset house --seed 1 --out "${MG_CLI_OUT}/house.mid" --project "${MG_CLI_OUT}/house.mgproj")
set_tests_properties(cli.analyze_profile_setup PROPERTIES FIXTURES_SETUP cli_house)
add_test(NAME cli.analyze_profile_project COMMAND midigenesis analyze "${MG_CLI_OUT}/house.mgproj")
set_tests_properties(cli.analyze_profile_project PROPERTIES FIXTURES_REQUIRED cli_house
    PASS_REGULAR_EXPRESSION "\"basis\": \"derived:techno\".*\"profile\": \"house\".*\"source\": \"project\"")
add_test(NAME cli.analyze_profile_explicit_derived COMMAND midigenesis analyze "${MG_CLI_OUT}/house.mgproj" --weights downtempo)
set_tests_properties(cli.analyze_profile_explicit_derived PROPERTIES FIXTURES_REQUIRED cli_house
    PASS_REGULAR_EXPRESSION "\"profile\": \"downtempo\".*\"source\": \"explicit\"")
add_test(NAME cli.analyze_profile_unknown COMMAND midigenesis analyze "${MG_CLI_OUT}/house.mgproj" --weights no_such_profile)
set_tests_properties(cli.analyze_profile_unknown PROPERTIES FIXTURES_REQUIRED cli_house
    PASS_REGULAR_EXPRESSION "\"compositeError\": \"no weight profile for 'no_such_profile'")
add_test(NAME cli.analyze_profile_default COMMAND midigenesis analyze "${MG_CLI_OUT}/house.mid")
set_tests_properties(cli.analyze_profile_default PROPERTIES FIXTURES_REQUIRED cli_house
    PASS_REGULAR_EXPRESSION "\"source\": \"default\".*\"profileNote\": \"no preset recorded")
# MG-252: describe/run one strategy by id; select strategies per role when composing (one per role group + negatives).
add_test(NAME cli.catalog_describe COMMAND midigenesis catalog arp_up)
set_tests_properties(cli.catalog_describe PROPERTIES PASS_REGULAR_EXPRESSION "category=arpeggio.*fixture_sha256=[0-9a-f]+")
add_test(NAME cli.catalog_describe_limits COMMAND midigenesis catalog af_rondo)  # MG-636
set_tests_properties(cli.catalog_describe_limits PROPERTIES PASS_REGULAR_EXPRESSION "min_section_bars=[0-9]+.*min_register_span=[0-9]+.*fixture_sha256=")
add_test(NAME cli.catalog_describe_unknown COMMAND midigenesis catalog no_such_strategy)
set_tests_properties(cli.catalog_describe_unknown PROPERTIES WILL_FAIL TRUE)
foreach(_mg_pair IN ITEMS "lead=contour_arch" "bass=bass_octave" "drums=drums_four_on_floor" "pad=pad_voice_led" "arpeggio=arp_up" "chords=hp_circle_of_fifths" "strings=ii_string_divisi" "piano=ii_piano_hands" "guitar=ii_guitar_voicing" "piano=cpx_florid")
    string(REPLACE "=" ";" _mg_parts "${_mg_pair}")
    list(GET _mg_parts 0 _mg_role)
    list(GET _mg_parts 1 _mg_id)
    add_test(NAME cli.generate_strategy_${_mg_role}_${_mg_id} COMMAND midigenesis generate --preset progressive_trance --form drop:4 --seed 7
        --strategy ${_mg_pair} --out "${MG_CLI_OUT}/strategy_${_mg_id}.mid")
    set_tests_properties(cli.generate_strategy_${_mg_role}_${_mg_id} PROPERTIES PASS_REGULAR_EXPRESSION "track ${_mg_role} strategy=${_mg_id} notes=[1-9]")
endforeach()
add_test(NAME cli.generate_strategy_two COMMAND midigenesis generate --preset progressive_trance --form drop:4 --seed 7
    --strategy lead=contour_wave,bass=bass_octave --out "${MG_CLI_OUT}/strategy_two.mid")
set_tests_properties(cli.generate_strategy_two PROPERTIES PASS_REGULAR_EXPRESSION "track bass strategy=bass_octave notes=[1-9].*track lead strategy=contour_wave notes=[1-9]")
add_test(NAME cli.generate_strategy_unknown_id COMMAND midigenesis generate --strategy lead=no_such_strategy --out "${MG_CLI_OUT}/x.mid")
add_test(NAME cli.generate_strategy_unknown_role COMMAND midigenesis generate --strategy kazoo=arp_up --out "${MG_CLI_OUT}/x.mid")
add_test(NAME cli.generate_strategy_malformed COMMAND midigenesis generate --strategy arp_up --out "${MG_CLI_OUT}/x.mid")
set_tests_properties(cli.generate_strategy_unknown_id cli.generate_strategy_unknown_role cli.generate_strategy_malformed PROPERTIES WILL_FAIL TRUE)
set_tests_properties(cli.bad_preset cli.missing_file PROPERTIES WILL_FAIL TRUE)
# MG-129 campaign: clean -> interrupted after 2 of 4 jobs -> resume completes only the remaining 2
add_test(NAME cli.campaign_clean COMMAND ${CMAKE_COMMAND} -E rm -rf "${MG_CLI_OUT}/campaign")
add_test(NAME cli.campaign_interrupted COMMAND midigenesis campaign "${CMAKE_CURRENT_SOURCE_DIR}/fixtures/campaign_small.json" --dir "${MG_CLI_OUT}/campaign" --max-jobs 2)
add_test(NAME cli.campaign_resume COMMAND midigenesis campaign --resume "${MG_CLI_OUT}/campaign")
add_test(NAME cli.campaign_resume_missing COMMAND midigenesis campaign --resume "${MG_CLI_OUT}/no-such-campaign")
set_tests_properties(cli.campaign_clean PROPERTIES FIXTURES_SETUP cli_campaign_clean)
set_tests_properties(cli.campaign_interrupted PROPERTIES FIXTURES_REQUIRED cli_campaign_clean FIXTURES_SETUP cli_campaign_partial
    PASS_REGULAR_EXPRESSION "campaign status=interrupted stop=max_jobs completed=2/4 ran=2 ")
set_tests_properties(cli.campaign_resume PROPERTIES FIXTURES_REQUIRED cli_campaign_partial
    PASS_REGULAR_EXPRESSION "campaign status=complete stop=complete completed=4/4 ran=2 resumed")
set_tests_properties(cli.campaign_resume_missing PROPERTIES WILL_FAIL TRUE)

# ---- MG-161 MGL CLI (headless; exact exit codes via tests/cli/mgl_expect.cmake; core-only builds run these too) ----
set(MG_MGL_OUT "${MG_CLI_OUT}/mgl")
file(MAKE_DIRECTORY "${MG_MGL_OUT}")
set(MG_MGL_FX "${MG_FIXTURE_DIR}/mgl")
function(mg_mgl_cli name expect args)
    add_test(NAME cli.mgl_${name} COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>" "-DARGS=${args}" "-DEXPECT=${expect}" ${ARGN}
             -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/mgl_expect.cmake")
endfunction()
mg_mgl_cli(validate_ok 0 "mgl|validate|${MG_MGL_FX}/compile/reference.mgl" "-DREGEX=ok .*warnings=")
mg_mgl_cli(validate_json_ok 0 "mgl|validate|${MG_MGL_FX}/valid/reference_plan.json")
# MG-619: `mgl validate --lint` (exit 5 on lint errors, 0 with warnings only; plain validate unchanged).
mg_mgl_cli(lint_p0_round0 5 "mgl|validate|${MG_MGL_FX}/lint/p0/r0_01_ignition.mgl|--lint" "-DREGEX=lint.range.role_gate.*fix: ")
mg_mgl_cli(lint_p0_final 0 "mgl|validate|${MG_MGL_FX}/lint/p0/final_01_ignition.mgl|--lint" "-DREGEX=lint .* errors=0 warnings=0")
mg_mgl_cli(lint_warnings_only 0 "mgl|validate|${MG_MGL_FX}/lint/p1a/no_register_leads.mgl|--lint" "-DREGEX=lint.register.missing")
mg_mgl_cli(lint_json 5 "mgl|validate|${MG_MGL_FX}/lint/p0/r0_02_long_watch.mgl|--lint|--json" "-DREGEX=lint.register.engine_minimum.*rulesRun")
mg_mgl_cli(lint_invalid_plan 5 "mgl|validate|${MG_MGL_FX}/lint/p1a/duplicate_names.mgl|--lint" "-DREGEX=lint.names.duplicate")
mg_mgl_cli(lint_off_unchanged 0 "mgl|validate|${MG_MGL_FX}/lint/p0/r0_01_ignition.mgl" "-DREGEX=ok .*warnings=")
# MG-637: no-effect directives warn in `mgl validate` (exit 0) and in `mgl validate --lint` (lint.directive.no_effect).
mg_mgl_cli(directive_no_effect 0 "mgl|validate|${MG_MGL_FX}/directives/no_effect.mgl" "-DREGEX=warning mgl.compile.no_effect: harmony main: VOICING has no effect")
mg_mgl_cli(directive_no_effect_lint 0 "mgl|validate|${MG_MGL_FX}/directives/no_effect.mgl|--lint" "-DREGEX=warning lint.directive.no_effect: harmony main: CADENCE")
mg_mgl_cli(validate_parse_error 4 "mgl|validate|${MG_MGL_FX}/cli/parse_error.mgl" "-DREGEX=mgl.parse.")
mg_mgl_cli(validate_semantic_error 5 "mgl|validate|${MG_MGL_FX}/cli/semantic_error.mgl" "-DREGEX=mgl.sem.unknown_engine")
mg_mgl_cli(validate_missing_file 3 "mgl|validate|${MG_MGL_OUT}/does-not-exist.mgl")
mg_mgl_cli(usage_no_subcommand 2 "mgl")
mg_mgl_cli(usage_unknown_subcommand 2 "mgl|frobnicate")
mg_mgl_cli(usage_unknown_option 2 "mgl|validate|${MG_MGL_FX}/compile/reference.mgl|--frob")
mg_mgl_cli(format_check_canonical 0 "mgl|format|${MG_MGL_FX}/format/reference_plan.canonical.mgl|--check")
mg_mgl_cli(format_check_loose 5 "mgl|format|${MG_MGL_FX}/cli/loose.mgl|--check" "-DREGEX=not canonical")
mg_mgl_cli(format_json 0 "mgl|format|${MG_MGL_FX}/compile/reference.mgl|--json" "-DREGEX=mgl_version.: 1")
mg_mgl_cli(format_parse_error 4 "mgl|format|${MG_MGL_FX}/cli/parse_error.mgl")
mg_mgl_cli(format_out 0 "mgl|format|${MG_MGL_FX}/cli/loose.mgl|--out|${MG_MGL_OUT}/loose.canonical.mgl")
mg_mgl_cli(format_check_written 0 "mgl|format|${MG_MGL_OUT}/loose.canonical.mgl|--check")
set_tests_properties(cli.mgl_format_out PROPERTIES FIXTURES_SETUP mgl_formatted)
set_tests_properties(cli.mgl_format_check_written PROPERTIES FIXTURES_REQUIRED mgl_formatted)
mg_mgl_cli(compile_a 0 "mgl|compile|${MG_MGL_FX}/compile/reference.mgl|--seed|7|--out|${MG_MGL_OUT}/a.mid|--project|${MG_MGL_OUT}/a.mgproj|--source-map|${MG_MGL_OUT}/a.map.json"
           "-DREGEX=wrote .* tracks=3 .* seed=7")
mg_mgl_cli(compile_b 0 "mgl|compile|${MG_MGL_FX}/compile/reference.mgl|--seed|7|--out|${MG_MGL_OUT}/b.mid|--project|${MG_MGL_OUT}/b.mgproj")
set_tests_properties(cli.mgl_compile_a cli.mgl_compile_b PROPERTIES FIXTURES_SETUP mgl_compiled)
add_test(NAME cli.mgl_compile_deterministic_midi COMMAND ${CMAKE_COMMAND} -E compare_files "${MG_MGL_OUT}/a.mid" "${MG_MGL_OUT}/b.mid")
add_test(NAME cli.mgl_compile_deterministic_project COMMAND ${CMAKE_COMMAND} -E compare_files "${MG_MGL_OUT}/a.mgproj" "${MG_MGL_OUT}/b.mgproj")
set_tests_properties(cli.mgl_compile_deterministic_midi cli.mgl_compile_deterministic_project PROPERTIES FIXTURES_REQUIRED mgl_compiled)
mg_mgl_cli(compile_validates_midi 0 "validate|${MG_MGL_OUT}/a.mid")
mg_mgl_cli(decompile_midi 0 "mgl|decompile|${MG_MGL_OUT}/a.mid|--out|${MG_MGL_OUT}/a.decompiled.mgl")
mg_mgl_cli(decompile_project 0 "mgl|decompile|${MG_MGL_OUT}/a.mgproj|--json" "-DREGEX=patches")
set_tests_properties(cli.mgl_compile_validates_midi cli.mgl_decompile_midi cli.mgl_decompile_project PROPERTIES FIXTURES_REQUIRED mgl_compiled)
set_tests_properties(cli.mgl_decompile_midi PROPERTIES FIXTURES_SETUP mgl_decompiled)
mg_mgl_cli(validate_decompiled 0 "mgl|validate|${MG_MGL_OUT}/a.decompiled.mgl")
set_tests_properties(cli.mgl_validate_decompiled PROPERTIES FIXTURES_REQUIRED mgl_decompiled)
mg_mgl_cli(decompile_bad_midi 4 "mgl|decompile|${MG_MGL_FX}/cli/parse_error.mgl" "-DREGEX=mgl.decompile.midi")
mg_mgl_cli(compile_bad_seed 2 "mgl|compile|${MG_MGL_FX}/compile/reference.mgl|--seed|abc|--out|${MG_MGL_OUT}/x.mid" "-DABSENT=${MG_MGL_OUT}/x.mid")
mg_mgl_cli(compile_missing_out 2 "mgl|compile|${MG_MGL_FX}/compile/reference.mgl")
mg_mgl_cli(compile_semantic_error 5 "mgl|compile|${MG_MGL_FX}/cli/semantic_error.mgl|--out|${MG_MGL_OUT}/sem.mid" "-DABSENT=${MG_MGL_OUT}/sem.mid")
mg_mgl_cli(compile_refused_score 6 "mgl|compile|${MG_MGL_FX}/cli/refused_compile.mgl|--out|${MG_MGL_OUT}/refused.mid"
           "-DREGEX=mgl.compile.invalid_score" "-DABSENT=${MG_MGL_OUT}/refused.mid")
mg_mgl_cli(compile_unwritable 3 "mgl|compile|${MG_MGL_FX}/compile/reference.mgl|--out|${MG_MGL_OUT}/no/such/dir/x.mid")
mg_mgl_cli(inspect 0 "mgl|inspect|${MG_MGL_FX}/transaction/project.mgl" "-DREGEX=engineCells.: 3")
mg_mgl_cli(inspect_semantic_error 5 "mgl|inspect|${MG_MGL_FX}/cli/semantic_error.mgl")
mg_mgl_cli(compile_with_base 0 "mgl|compile|${MG_MGL_FX}/compile/reference.mgl|--seed|8|--base|${MG_MGL_OUT}/a.mgproj|--out|${MG_MGL_OUT}/c.mid")
# MG-618: a failed hard gate lists its reasons and names the instrument range it used (D1 bass, PROGRAM 38: 28..67).
mg_mgl_cli(gate_d1_compile 0 "mgl|compile|${MG_MGL_FX}/gate/bass_d1.mgl|--out|${MG_MGL_OUT}/gate_d1.mid|--project|${MG_MGL_OUT}/gate_d1.mgproj"
           "-DREGEX=gate: fail .[0-9]+ reasons?.*gate.range.*BASS: note D1 .26.*synth_bass range E1..G4 .28..67, from PROGRAM 38.. REGISTER D1..D3")
mg_mgl_cli(gate_d1_analyze 0 "analyze|${MG_MGL_OUT}/gate_d1.mgproj" "-DREGEX=hardGatePassed.: false.*hardGateReasons.*28..67")
mg_mgl_cli(gate_e1_compile 0 "mgl|compile|${MG_MGL_FX}/gate/bass_e1.mgl|--out|${MG_MGL_OUT}/gate_e1.mid|--project|${MG_MGL_OUT}/gate_e1.mgproj"
           "-DREGEX=wrote " "-DNOTREGEX=gate: fail")
mg_mgl_cli(gate_e1_analyze 0 "analyze|${MG_MGL_OUT}/gate_e1.mgproj" "-DREGEX=hardGatePassed.: true" "-DNOTREGEX=hardGateReasons")
set_tests_properties(cli.mgl_gate_d1_compile PROPERTIES FIXTURES_SETUP mgl_gate_d1)
set_tests_properties(cli.mgl_gate_d1_analyze PROPERTIES FIXTURES_REQUIRED mgl_gate_d1)
set_tests_properties(cli.mgl_gate_e1_compile PROPERTIES FIXTURES_SETUP mgl_gate_e1)
set_tests_properties(cli.mgl_gate_e1_analyze PROPERTIES FIXTURES_REQUIRED mgl_gate_e1)
mg_mgl_cli(inspect_with_base 0 "mgl|inspect|${MG_MGL_FX}/compile/reference.mgl|--base|${MG_MGL_OUT}/a.mgproj" "-DREGEX=regenerate")
set_tests_properties(cli.mgl_compile_with_base cli.mgl_inspect_with_base PROPERTIES FIXTURES_REQUIRED mgl_compiled)
mg_mgl_cli(revision_missing_project 3 "mgl|revision|${MG_MGL_FX}/compile/reference.mgl|${MG_MGL_OUT}/no-such.mgproj")
# ---- MG-163 schema tooling: export, drift against the checked-in copies (line endings ignored), usage/I-O errors ----
mg_mgl_cli(schema_out 0 "mgl|schema|--out|${MG_MGL_OUT}/mgl-1.schema.json")
mg_mgl_cli(examples_out 0 "mgl|examples|--out|${MG_MGL_OUT}/model-reference.md")
set_tests_properties(cli.mgl_schema_out cli.mgl_examples_out PROPERTIES FIXTURES_SETUP mgl_schema_export)
add_test(NAME cli.mgl_schema_drift COMMAND ${CMAKE_COMMAND} -E compare_files --ignore-eol "${MG_MGL_OUT}/mgl-1.schema.json" "${PROJECT_SOURCE_DIR}/docs/mgl/mgl-1.schema.json")
add_test(NAME cli.mgl_examples_drift COMMAND ${CMAKE_COMMAND} -E compare_files --ignore-eol "${MG_MGL_OUT}/model-reference.md" "${PROJECT_SOURCE_DIR}/docs/mgl/model-reference.md")
set_tests_properties(cli.mgl_schema_drift cli.mgl_examples_drift PROPERTIES FIXTURES_REQUIRED mgl_schema_export)
mg_mgl_cli(schema_stdout 0 "mgl|schema" "-DREGEX=urn:midigenesis:mgl:1")
mg_mgl_cli(schema_usage 2 "mgl|schema|extra")
mg_mgl_cli(examples_flag_usage 2 "mgl|examples|--json")
mg_mgl_cli(examples_unwritable 3 "mgl|examples|--out|${MG_MGL_OUT}/no/such/dir/reference.md")
# ---- MG-164 coverage matrix: export and drift against the checked-in copy ----
mg_mgl_cli(coverage_out 0 "mgl|coverage|--out|${MG_MGL_OUT}/coverage-matrix.md")
set_tests_properties(cli.mgl_coverage_out PROPERTIES FIXTURES_SETUP mgl_coverage_export)
add_test(NAME cli.mgl_coverage_drift COMMAND ${CMAKE_COMMAND} -E compare_files --ignore-eol "${MG_MGL_OUT}/coverage-matrix.md" "${PROJECT_SOURCE_DIR}/docs/mgl/coverage-matrix.md")
set_tests_properties(cli.mgl_coverage_drift PROPERTIES FIXTURES_REQUIRED mgl_coverage_export)
mg_mgl_cli(coverage_usage 2 "mgl|coverage|extra")
# ---- MG-165 corpus: one five-minute song reproduced through the shipped executable (also in the core-only build) ----
mg_mgl_cli(corpus_validate_song 0 "mgl|validate|${MG_MGL_FX}/corpus/songs/jazz_late_set.mgl" "-DREGEX=warnings=0")
mg_mgl_cli(corpus_song_a 0 "mgl|compile|${MG_MGL_FX}/corpus/songs/jazz_late_set.mgl|--seed|1|--out|${MG_MGL_OUT}/corpus_a.mid")
mg_mgl_cli(corpus_song_b 0 "mgl|compile|${MG_MGL_FX}/corpus/songs/jazz_late_set.mgl|--seed|1|--out|${MG_MGL_OUT}/corpus_b.mid")
set_tests_properties(cli.mgl_corpus_song_a cli.mgl_corpus_song_b PROPERTIES FIXTURES_SETUP mgl_corpus_song)
add_test(NAME cli.mgl_corpus_reproduce COMMAND ${CMAKE_COMMAND} -E compare_files "${MG_MGL_OUT}/corpus_a.mid" "${MG_MGL_OUT}/corpus_b.mid")
set_tests_properties(cli.mgl_corpus_reproduce PROPERTIES FIXTURES_REQUIRED mgl_corpus_song)
# ---- MG-166 robustness: CLI fuzz campaign over corpus exercises (seeded; zero findings), usage and I/O errors ----
mg_mgl_cli(fuzz_corpus 0 "mgl|fuzz|--seed|5|--iterations|80|${MG_MGL_FX}/corpus/exercises/ex02_chord_loop.mgl|${MG_MGL_FX}/corpus/exercises/ex08_phrase_track.mgl|${MG_MGL_FX}/valid/reference_plan.json"
           "-DREGEX=\"findings\": 0")
mg_mgl_cli(fuzz_usage 2 "mgl|fuzz")
mg_mgl_cli(fuzz_bad_iterations 2 "mgl|fuzz|--iterations|lots|${MG_MGL_FX}/corpus/exercises/ex02_chord_loop.mgl")
mg_mgl_cli(fuzz_missing_input 3 "mgl|fuzz|${MG_MGL_OUT}/no-such-plan.mgl")
add_test(NAME cli.mgl_patch_flow COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>" "-DPLAN=${MG_MGL_FX}/compile/reference.mgl"
         "-DDIR=${MG_MGL_OUT}/patch_flow" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/mgl_patch_flow.cmake")
if(Python3_FOUND)
    add_test(NAME oracle.cli_bundle COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/oracles/bundle_oracle.py" "${MG_CLI_OUT}/Composition_cli")
    set_tests_properties(oracle.cli_bundle PROPERTIES FIXTURES_REQUIRED cli_bundle)
    # MG-127: end-to-end reference song (128 BPM, D minor, 4/4, 160 bars, seven roles) from the CLI bundle
    add_test(NAME e2e.reference_song COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/oracles/reference_song_check.py" "${MG_CLI_OUT}/Composition_cli")
    set_tests_properties(e2e.reference_song PROPERTIES FIXTURES_REQUIRED cli_bundle)
endif()

# MG-130/MG-131: visual interchange sample adapter (stdlib Python) over the checked-in v1 fixture and over the
# reference audiovisual export written by test_visual.
if(Python3_FOUND)
    add_test(NAME oracle.visual_fixture COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/oracles/visual_adapter.py" fixture "${MG_FIXTURE_DIR}/visual_events_v1.json")
    set_tests_properties(oracle.visual_fixture PROPERTIES PASS_REGULAR_EXPRESSION "fixture ok: v1 ")
endif()
if(MIDIGENESIS_BUILD_QT AND Python3_FOUND)
    set_tests_properties(test_visual PROPERTIES FIXTURES_SETUP visual_av)
    add_test(NAME oracle.visual_av COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/oracles/visual_adapter.py" av "${CMAKE_BINARY_DIR}/artifacts/AV_ref")
    set_tests_properties(oracle.visual_av PROPERTIES FIXTURES_REQUIRED visual_av PASS_REGULAR_EXPRESSION "av ok: ")
    add_test(NAME oracle.visual_av_delayed COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/oracles/visual_adapter.py" av "${CMAKE_BINARY_DIR}/artifacts/AV_ref_delayed")
    set_tests_properties(oracle.visual_av_delayed PROPERTIES FIXTURES_REQUIRED visual_av PASS_REGULAR_EXPRESSION "av ok: ")
endif()

# ---- MG-288 musical regression library (Qt-free; runs in every preset incl. core-only) ----
# Pins: tests/fixtures/regression/library_vN.txt (highest N). Contrasts and intentional exceptions live in
# tests/support/regression_library.h and cannot be re-pinned. Re-pin writes into the build tree in tests only.
mg_test_program(mg_core_tests regression_tool tools/regression_tool.cpp)
target_link_libraries(regression_tool PRIVATE mg_core)
mg_apply_flags(regression_tool)
add_test(NAME core.regression_library COMMAND mg_core_tests regression_tool check "${PROJECT_SOURCE_DIR}")
set_tests_properties(core.regression_library PROPERTIES TIMEOUT 600 PASS_REGULAR_EXPRESSION "regression: OK ")
add_test(NAME core.regression_selftest COMMAND mg_core_tests regression_tool selftest "${PROJECT_SOURCE_DIR}" "${CMAKE_BINARY_DIR}/regression-selftest")
set_tests_properties(core.regression_selftest PROPERTIES TIMEOUT 600 PASS_REGULAR_EXPRESSION "selftest: OK ")
set(MG_REG_OUT "${CMAKE_BINARY_DIR}/regression-repin")
function(mg_regression_expect name expect args)
    add_test(NAME core.regression_${name} COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_core_tests>" "-DPROGRAM=regression_tool" "-DARGS=${args}" "-DEXPECT=${expect}" ${ARGN}
             -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/mgl_expect.cmake")
    set_tests_properties(core.regression_${name} PROPERTIES TIMEOUT 600)
endfunction()
add_test(NAME core.regression_repin_clean COMMAND ${CMAKE_COMMAND} -E rm -rf "${MG_REG_OUT}" "${MG_REG_OUT}-refused")
set_tests_properties(core.regression_repin_clean PROPERTIES FIXTURES_SETUP regression_repin_clean)
mg_regression_expect(repin_no_reason 2 "repin|${PROJECT_SOURCE_DIR}|--out-dir|${MG_REG_OUT}-refused" "-DREGEX=reason" "-DABSENT=${MG_REG_OUT}-refused")
mg_regression_expect(repin_empty_reason 2 "repin|${PROJECT_SOURCE_DIR}|--out-dir|${MG_REG_OUT}-refused|--reason|" "-DABSENT=${MG_REG_OUT}-refused")
mg_regression_expect(repin_new 0 "repin|${PROJECT_SOURCE_DIR}|--out-dir|${MG_REG_OUT}|--reason|ctest: repin into the build tree" "-DREGEX=wrote .*library_v[0-9]+[.]txt")
mg_regression_expect(repin_exists 3 "repin|${PROJECT_SOURCE_DIR}|--out-dir|${MG_REG_OUT}|--reason|ctest: must refuse to overwrite" "-DREGEX=exists")
mg_regression_expect(check_missing_pins 1 "check-file|${PROJECT_SOURCE_DIR}|${MG_REG_OUT}/no-such-pins.txt")
set_tests_properties(core.regression_repin_no_reason core.regression_repin_empty_reason PROPERTIES FIXTURES_REQUIRED regression_repin_clean)
set_tests_properties(core.regression_repin_new PROPERTIES FIXTURES_REQUIRED regression_repin_clean FIXTURES_SETUP regression_repin_written)
set_tests_properties(core.regression_repin_exists PROPERTIES FIXTURES_REQUIRED regression_repin_written)

# ---- MG-289 performance profiling (Qt-free; runs in every preset incl. core-only) ----
# Default gate: generous ceilings only (p50 <= 100x Release-baseline p50 + 2 s for optimized builds, 1000x + 2 s for
# Debug; peak working set <= 4x + 512 MiB), 1 warm-up + 3 repetitions, robust to concurrent builds. Tight budgets are
# opt-in (-DMIDIGENESIS_PERF_BUDGETS=ON, Release configuration only, label "perf"). Baseline:
# docs/lab/engineering/benchmarks/perf-baseline-v1.json (machine recorded inside).
option(MIDIGENESIS_PERF_BUDGETS "Register the opt-in tight performance budget test (Release only)" OFF)
mg_test_program(mg_core_tests profile_tool tools/profile_tool.cpp)
target_link_libraries(profile_tool PRIVATE mg_core)
if(WIN32)
    target_link_libraries(profile_tool PRIVATE psapi)
endif()
mg_apply_flags(profile_tool)
add_test(NAME perf.selftest COMMAND mg_core_tests profile_tool selftest)
set_tests_properties(perf.selftest PROPERTIES PASS_REGULAR_EXPRESSION "selftest: OK")
add_test(NAME perf.ceiling COMMAND mg_core_tests profile_tool check "${PROJECT_SOURCE_DIR}" --tier ceiling)
set_tests_properties(perf.ceiling PROPERTIES TIMEOUT 3600 PASS_REGULAR_EXPRESSION "perf: OK tier=ceiling" RUN_SERIAL TRUE)
function(mg_perf_expect name expect args)
    add_test(NAME perf.${name} COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_core_tests>" "-DPROGRAM=profile_tool" "-DARGS=${args}" "-DEXPECT=${expect}" ${ARGN}
             -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/mgl_expect.cmake")
endfunction()
mg_perf_expect(run_unknown_workload 2 "run|${PROJECT_SOURCE_DIR}|no_such_workload|0|1" "-DREGEX=unknown workload")
mg_perf_expect(run_bad_reps 2 "run|${PROJECT_SOURCE_DIR}|idle|0|0")
mg_perf_expect(baseline_refuses_overwrite 3 "baseline|${PROJECT_SOURCE_DIR}|--out|${PROJECT_SOURCE_DIR}/docs/lab/engineering/benchmarks/perf-baseline-v1.json|--revision|x|--load-note|ctest" "-DREGEX=never overwritten")
mg_perf_expect(baseline_requires_note 2 "baseline|${PROJECT_SOURCE_DIR}|--out|${CMAKE_BINARY_DIR}/perf-never-written.json" "-DABSENT=${CMAKE_BINARY_DIR}/perf-never-written.json")
mg_perf_expect(run_deterministic_short 0 "run|${PROJECT_SOURCE_DIR}|compose_short|1|2" "-DREGEX=RESULT workload=compose_short .*hash=[0-9a-f]+")
# Only meaningful in the unoptimized configuration: the tight tier must refuse (exit 2) instead of reporting a pass.
add_test(NAME perf.tight_refused_unoptimized CONFIGURATIONS Debug COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_core_tests>" "-DPROGRAM=profile_tool"
         "-DARGS=check|${PROJECT_SOURCE_DIR}|--tier|tight" "-DEXPECT=2" "-DREGEX=Not a pass" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/mgl_expect.cmake")
if(MIDIGENESIS_PERF_BUDGETS)
    add_test(NAME perf.budget_tight CONFIGURATIONS Release COMMAND mg_core_tests profile_tool check "${PROJECT_SOURCE_DIR}" --tier tight)
    set_tests_properties(perf.budget_tight PROPERTIES LABELS perf TIMEOUT 3600 RUN_SERIAL TRUE PASS_REGULAR_EXPRESSION "perf: OK tier=tight")
endif()

# ---- MG-290 research iteration: planner resolves every preset form (named or inline), Qt-free, every preset ----
mg_test_program(mg_core_tests planner_forms_check tools/planner_forms_check.cpp)
target_link_libraries(planner_forms_check PRIVATE mg_core)
mg_apply_flags(planner_forms_check)
add_test(NAME core.planner_inline_forms COMMAND mg_core_tests planner_forms_check)
set_tests_properties(core.planner_inline_forms PROPERTIES PASS_REGULAR_EXPRESSION "planner_forms_check: OK")

# ---- MG-291 quality release gate: Qt-free probe (every preset) + committed-report check and negative suite ----
mg_test_program(mg_core_tests quality_probe tools/quality_probe.cpp)
target_link_libraries(quality_probe PRIVATE mg_core)
mg_apply_flags(quality_probe)
add_test(NAME core.quality_probe COMMAND mg_core_tests quality_probe)
set_tests_properties(core.quality_probe PROPERTIES PASS_REGULAR_EXPRESSION "quality_probe: OK")
if(Python3_FOUND)
    # Default runs check the committed report's internal consistency only; the release check
    # (`quality_gate.py check --build-dir ... --probe ...`) also requires every registered test in the recorded run.
    add_test(NAME governance.quality_gate COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/quality_gate.py" check)
    set_tests_properties(governance.quality_gate PROPERTIES PASS_REGULAR_EXPRESSION "quality gate report: OK" TIMEOUT 600)
    add_test(NAME governance.quality_gate_negative COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/mg_unittest_parallel.py" "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_quality_gate.py")
    set_tests_properties(governance.quality_gate_negative PROPERTIES TIMEOUT 1200 ENVIRONMENT
        "MG_BUILD_DIR=${CMAKE_BINARY_DIR};MG_CONFIG=$<CONFIG>;MG_PROBE=$<TARGET_FILE:mg_core_tests>;MG_PROBE_PROGRAM=quality_probe")
endif()

# ---- MG-297 offline release regression: fast parts only (the full run is scripts/release_regression.ps1, opt-in) ----
if(Python3_FOUND)
    add_test(NAME governance.offline_probe_selftest COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/offline_probe.py" selftest)
    set_tests_properties(governance.offline_probe_selftest PROPERTIES TIMEOUT 120 PASS_REGULAR_EXPRESSION "offline_probe selftest: OK")
    add_test(NAME governance.offline_probe_negative COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_offline_probe.py")
    set_tests_properties(governance.offline_probe_negative PROPERTIES TIMEOUT 300 PASS_REGULAR_EXPRESSION "test_offline_probe: OK")
    add_test(NAME governance.evidence_map_negative COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_evidence_map.py")
    set_tests_properties(governance.evidence_map_negative PROPERTIES TIMEOUT 300 PASS_REGULAR_EXPRESSION "test_evidence_map: OK")
    # Default mode: every passed round-2 feature must have intact evidence; pending IDs are listed, not failed.
    add_test(NAME governance.evidence_map COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/evidence_map.py" check)
    set_tests_properties(governance.evidence_map PROPERTIES TIMEOUT 300 PASS_REGULAR_EXPRESSION "evidence map: OK")
    if(MIDIGENESIS_BUILD_QT AND TARGET midigenesis_studio AND TARGET midigenesis_mcp)
        # Offline smoke of the built (unpackaged) CLI, MCP server and studio under the endpoint observer.
        add_test(NAME release.offline_smoke COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/offline_probe.py" smoke
                 --origin build-tree --cli $<TARGET_FILE:midigenesis> --mcp $<TARGET_FILE:midigenesis_mcp>
                 --studio $<TARGET_FILE:midigenesis_studio> --qt-bin "${MG_QT_BIN_DIR}"
                 --out "${CMAKE_CURRENT_BINARY_DIR}/offline_smoke_$<CONFIG>.json")
        set_tests_properties(release.offline_smoke PROPERTIES TIMEOUT 300 PASS_REGULAR_EXPRESSION "offline smoke: OFFLINE")
    endif()
endif()

# MG-294 instrument preview / runtime-loaded FluidSynth backend. The core check runs in every preset (mock table).
mg_test_program(mg_core_tests fluidsynth_core_check core_standalone/fluidsynth_check.cpp)
target_link_libraries(fluidsynth_core_check PRIVATE mg_core)
mg_apply_flags(fluidsynth_core_check)
add_test(NAME core.fluidsynth_standalone COMMAND mg_core_tests fluidsynth_core_check)
set_tests_properties(core.fluidsynth_standalone PROPERTIES PASS_REGULAR_EXPRESSION "fluidsynth_check: OK")
if(MIDIGENESIS_BUILD_QT)
    # Original substitute libraries exporting the FluidSynth entry points (not FluidSynth; never real evidence).
    add_library(fake_fluidsynth SHARED tools/fake_fluidsynth.cpp)
    add_library(fake_fluidsynth_incomplete SHARED tools/fake_fluidsynth.cpp)
    target_compile_definitions(fake_fluidsynth_incomplete PRIVATE MG_FAKE_INCOMPLETE)
    add_library(fake_fluidsynth_old SHARED tools/fake_fluidsynth.cpp)
    target_compile_definitions(fake_fluidsynth_old PRIVATE MG_FAKE_OLD)
    foreach(_fake fake_fluidsynth fake_fluidsynth_incomplete fake_fluidsynth_old)
        mg_apply_flags(${_fake})
        set_target_properties(${_fake} PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/fake_fluidsynth/$<CONFIG>/${_fake}")
    endforeach()
    set(_mg_fake_defs MG_FAKE_FLUIDSYNTH="$<TARGET_FILE:fake_fluidsynth>"
        MG_FAKE_FLUIDSYNTH_INCOMPLETE="$<TARGET_FILE:fake_fluidsynth_incomplete>" MG_FAKE_FLUIDSYNTH_OLD="$<TARGET_FILE:fake_fluidsynth_old>")
    foreach(_t test_fluidsynth_loader test_instrument_preview)
        if(TARGET ${_t})
            target_compile_definitions(${_t} PRIVATE ${_mg_fake_defs})
            add_dependencies(${_t} fake_fluidsynth fake_fluidsynth_incomplete fake_fluidsynth_old)
        endif()
    endforeach()

    # Evidence tool (developer tool, not shipped): selftest with the substitute library in the default suite.
    mg_test_program(mg_qt_tests fluidsynth_tool tools/fluidsynth_tool.cpp)
    target_link_libraries(fluidsynth_tool PRIVATE mg_qtsupport)
    mg_apply_flags(fluidsynth_tool)
    add_dependencies(fluidsynth_tool fake_fluidsynth)
    set(_mg_qt_env "PATH=${MG_QT_BIN_DIR}\;$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    add_test(NAME fluidsynth.tool_selftest COMMAND mg_qt_tests fluidsynth_tool selftest --library $<TARGET_FILE:fake_fluidsynth>)
    set_tests_properties(fluidsynth.tool_selftest PROPERTIES PASS_REGULAR_EXPRESSION "fluidsynth_tool: selftest OK" ENVIRONMENT "${_mg_qt_env}")

    # Opt-in real validation (label real-fluidsynth): registered only when a user-installed FluidSynth library and an
    # approved SoundFont are configured. The default configuration never runs it and never needs FluidSynth.
    set(MIDIGENESIS_FLUIDSYNTH_LIBRARY "" CACHE FILEPATH "MG-294 opt-in: absolute path of a user-installed libfluidsynth DLL")
    set(MIDIGENESIS_SOUNDFONT "" CACHE FILEPATH "MG-294 opt-in: absolute path of an approved SoundFont")
    set(MIDIGENESIS_SOUNDFONT_MANIFEST "" CACHE FILEPATH "MG-294 opt-in: approval manifest that lists the SoundFont")
    if(MIDIGENESIS_FLUIDSYNTH_LIBRARY AND MIDIGENESIS_SOUNDFONT AND MIDIGENESIS_SOUNDFONT_MANIFEST)
        add_test(NAME real_fluidsynth.render COMMAND mg_qt_tests fluidsynth_tool render --library "${MIDIGENESIS_FLUIDSYNTH_LIBRARY}"
                 --soundfont "${MIDIGENESIS_SOUNDFONT}" --manifest "${MIDIGENESIS_SOUNDFONT_MANIFEST}"
                 --out "${CMAKE_BINARY_DIR}/real-fluidsynth/$<CONFIG>" --pieces 2)
        set_tests_properties(real_fluidsynth.render PROPERTIES LABELS real-fluidsynth TIMEOUT 900
            PASS_REGULAR_EXPRESSION "fluidsynth_tool: OK pieces=2 nonsilent=2" ENVIRONMENT "${_mg_qt_env}")
    endif()
endif()

# Round 3 layered piano roll model and render contract (MG-407..MG-410): Qt-free checks in every preset.
include("${CMAKE_CURRENT_SOURCE_DIR}/pianoroll.cmake")

# Round 3 arrangement timeline read model (MG-432..MG-436): Qt-free checks in every preset.
include("${CMAKE_CURRENT_SOURCE_DIR}/timeline.cmake")

# Round 3 workspace bridges (MG-327..MG-331): document, MGL, workbench, composer session and MCP bridges.
include("${CMAKE_CURRENT_SOURCE_DIR}/workspace_bridges.cmake")

# Round 3 workspace integration (MG-333): legacy import into a new workspace (Qt-free).
include("${CMAKE_CURRENT_SOURCE_DIR}/workspace_import.cmake")
# Round 3 persistent versions (MG-377..MG-381): revision graph, metadata, persistent undo, named versions, branches.
include("${CMAKE_CURRENT_SOURCE_DIR}/workspace_versions.cmake")
# Round 3 versions and alternatives (MG-382..MG-386): branch switch, version diff, selective merge, conflicts, restore.
include("${CMAKE_CURRENT_SOURCE_DIR}/workspace_alternatives.cmake")
# Round 3 candidate decisions (MG-507..MG-511): keep as alternative, selective acceptance, reject and retain, export.
include("${CMAKE_CURRENT_SOURCE_DIR}/candidate_decisions.cmake")
# Round 3 agent contribution visualization (MG-467..MG-481): Qt-free checks in every preset.
include("${CMAKE_CURRENT_SOURCE_DIR}/agentviz.cmake")
# Round 3 arrangement editing (MG-437..MG-441): Qt-free checks in every preset.
include("${CMAKE_CURRENT_SOURCE_DIR}/arrangement.cmake")

# Round 3 AI composer workspace review (MG-452..MG-456): plan editing, region instructions, approval inbox, proposal
# detail and inline correction (Qt-free checks in every preset).
include("${CMAKE_CURRENT_SOURCE_DIR}/composer_review.cmake")

# Round 3 agent contribution visualization (MG-472..MG-476): findings, handoffs, conflicts, result summaries and stage
# history (Qt-free checks in every preset).
include("${CMAKE_CURRENT_SOURCE_DIR}/agent_insight.cmake")

# Round 3 candidate comparison and audition (MG-497..MG-501): candidate browser, note diff, side-by-side roll, A/B
# playback and loop region audition (Qt-free checks in every preset).
include("${CMAKE_CURRENT_SOURCE_DIR}/candidate_comparison.cmake")

# Round 3 agent visualization controls (MG-477..MG-481): filters, queue controls, per-role configuration, reviewer
# dashboard and the visualization integration (Qt-free checks in every preset).
include("${CMAKE_CURRENT_SOURCE_DIR}/agent_controls.cmake")

# Round 3 saving and recovery (MG-342..MG-346): autosave, checkpoints, WAL maintenance, shutdown, startup recovery.
include("${CMAKE_CURRENT_SOURCE_DIR}/workspace_saving.cmake")

# Round 3 usability and fault-injection testing (MG-558..MG-562): process kills at exact acknowledged points.
include("${CMAKE_CURRENT_SOURCE_DIR}/fault_injection.cmake")

# Round 3 storage fault injection (MG-563..MG-567): disk/access faults, corruption, races, consent race, portability.
include("${CMAKE_CURRENT_SOURCE_DIR}/fault_storage.cmake")

# Round 3 Studio 2.0 shell (MG-392..MG-396): Qt-free shell checks in every preset; studio shell tests serial.
include("${CMAKE_CURRENT_SOURCE_DIR}/shell.cmake")

# Round 3 AI composer workspace controls (MG-457..MG-461): Qt-free checks in every preset.
include("${CMAKE_CURRENT_SOURCE_DIR}/composer_controls.cmake")

# Round 3 performance and large projects (MG-542..): measurement tools, report checkers and smoke passes.
include("${CMAKE_CURRENT_SOURCE_DIR}/performance.cmake")

# Round 3 usability and fault-injection testing (MG-552..): scripted journey harness, report checker and smoke.
include("${CMAKE_CURRENT_SOURCE_DIR}/usability.cmake")

# Round 3 AI composer workspace (MG-447..): Qt-free composer checks in every preset; composer panel tests serial.
include("${CMAKE_CURRENT_SOURCE_DIR}/composer.cmake")

# Round 4 AI song flow (MG-592, MG-593): Qt-free planner check in every preset.
include("${CMAKE_CURRENT_SOURCE_DIR}/round4_ai_song.cmake")
# Round 5 refused plan retention (MG-624).
include("${CMAKE_CURRENT_SOURCE_DIR}/round5_refused_plan.cmake")
# Round 5 prompt kit in the product (MG-625).
include("${CMAKE_CURRENT_SOURCE_DIR}/round5_prompt_kit.cmake")
# Round 5 songwriter guide in role prompts (MG-628).
include("${CMAKE_CURRENT_SOURCE_DIR}/round5_songwriter_guide.cmake")

# Round 5 two-order pairwise LLM judge (MG-631): Qt-free check and offline CLI flip-rate report in every preset.
include("${CMAKE_CURRENT_SOURCE_DIR}/round5_judge.cmake")
# Round 5 provider batch campaigns (MG-633): Qt-free check in every preset.
include("${CMAKE_CURRENT_SOURCE_DIR}/round5_campaign.cmake")

# Round 5 owner preference loop (MG-632): Qt-free check and offline CLI on synthetic fixtures in every preset.
include("${CMAKE_CURRENT_SOURCE_DIR}/round5_listening.cmake")
include("${CMAKE_CURRENT_SOURCE_DIR}/lab_bin.cmake")  # B5 research binary drop (governance.lab_bin_drop)
# Round 5 song and album guide (MG-640): checked against the live catalogues of the built tools.
include("${CMAKE_CURRENT_SOURCE_DIR}/round5_song_album_guide.cmake")
# Round 5 scripted journeys (MG-641): mocked-provider journeys with recorded oracles.
include("${CMAKE_CURRENT_SOURCE_DIR}/round5_journeys.cmake")
# Round 5 integration and reconciliation (MG-643): handoff checker and the reconciliation's Round 5 summary tests.
include("${CMAKE_CURRENT_SOURCE_DIR}/round5_handoff.cmake")
# Round 5 whole-mix register planner (MG-638): Qt-free check and CLI smoke in every preset.
include("${CMAKE_CURRENT_SOURCE_DIR}/round5_register_planner.cmake")
# Research mismatch items 11a and 12: brief adherence and the full-song revision loop as product routes.
include("${CMAKE_CURRENT_SOURCE_DIR}/brief_adherence.cmake")
include("${CMAKE_CURRENT_SOURCE_DIR}/revision_route.cmake")

# Round 3 candidate comparison feedback (MG-502..MG-506): Qt-free checks in every preset.
include("${CMAKE_CURRENT_SOURCE_DIR}/candidate_feedback.cmake")

# Round 4 AI-first studio (MG-585 online-offer policy, MG-586 start screen): Qt-free checks in every preset.
include("${CMAKE_CURRENT_SOURCE_DIR}/round4_online.cmake")

# Round 4 AI song flow (MG-594, MG-595): Qt-free checks in every preset.
include("${CMAKE_CURRENT_SOURCE_DIR}/round4_ai_flow.cmake")

# Round 4 documentation and learning (MG-603 guided tour): Qt-free check in every preset.
include("${CMAKE_CURRENT_SOURCE_DIR}/round4_docs.cmake")
# Round 4 workspace reorganization (MG-596 Studio pages, MG-597 Panels tab, MG-600..MG-602 Review hub, Settings window,
# Simple and Professional levels): Qt-free checks in every preset.
include("${CMAKE_CURRENT_SOURCE_DIR}/round4_workspace.cmake")

# Round 6 per-metric validity record (MG-646): metric cards in the registry and the generated validity table.
include("${CMAKE_CURRENT_SOURCE_DIR}/r6_metric_validity.cmake")

# Build/test speed-up: these unittest modules run their cases in 4 worker processes (tests/scripts/mg_unittest_parallel.py;
# same test name, passes only if every case passes). PROCESSORS reserves the 4 slots in the ctest -j budget.
if(Python3_EXECUTABLE)
    set_tests_properties(governance.quality_gate_negative governance.final_reconcile_round3_negative governance.round2_audit
        governance.final_reconcile_negative governance.ledger_extend_negative research.round3_negative
        governance.round4_migration_negative governance.round3_migration_negative governance.release_readiness_negative
        governance.round5_migration_negative governance.ledger_extend_round5_negative governance.ledger_extend_round6
        governance.round6_migration
        PROPERTIES PROCESSORS 4)
endif()

# Link every mg_test_program into its runner (mg_core_tests, mg_qt_tests, mg_studio_tests).
mg_finalize_test_runners()

# Host-independent studio tests (MG-535/MG-536 follow-up): without a stored choice the studio follows the Windows text
# size and "Show animations in Windows". Every test of this directory pins those readings to the Windows defaults
# (100 %, animations on) so results do not depend on the machine that runs them; tests that need system following
# inject values or call setSystemPrefsModeForTest(Follow) (src/gui/system_prefs.h). Keep this block last.
get_property(_mg_all_tests DIRECTORY PROPERTY TESTS)
if(_mg_all_tests)
    set_property(TEST ${_mg_all_tests} APPEND PROPERTY ENVIRONMENT "MIDIGENESIS_TEST_SYSTEM_PREFS=neutral")
endif()

# MG-623: parity with the research lab prototype docs/lab/songs/fit.py on the eight lab songs (read-only) and the
# 160-bar probe section-contrast confidence; writes only under the build tree.
if(Python3_FOUND)
    add_test(NAME oracle.song_fit COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/oracles/song_fit_oracle.py"
             --cli "$<TARGET_FILE:midigenesis>" --lab "${PROJECT_SOURCE_DIR}/docs/lab/songs" --work "${CMAKE_CURRENT_BINARY_DIR}/song_fit_oracle")
    set_tests_properties(oracle.song_fit PROPERTIES PASS_REGULAR_EXPRESSION "song_fit_oracle: OK" TIMEOUT 600)
endif()
