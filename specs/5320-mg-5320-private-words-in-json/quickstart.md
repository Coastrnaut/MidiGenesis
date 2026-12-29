# Quickstart: MG-5320

Build through the build token, tests with `QT_QPA_PLATFORM=offscreen`, nothing from `C:/GIT/MidiGenesis-tmp/NOT-OUTSIDE-THE-GATE.txt`, stand-ins only.

1. `ctest -R "^core\.mg5320_json_text$"`: 23 kinds in 15 surroundings, plain and at two depths; 0 go out, all JSON can be read, masking twice changes nothing; an answer sent again; the lines of [contracts/masking.md](contracts/masking.md).
2. `ctest -R "^core\.(mg4717_own_names|mg4717_shared_name_cut|redaction_parity|redaction_long_input|secret_scan)"`: the first prints "0 answers damaged by the path rule"; the third accepts only listed differences.
3. The window tests of the revise panel and of the AI action window (`test_revision_request_panel`, `test_context_ai_actions`).
4. By eye, offline: open the revise panel, choose a provider, write two lines with your Windows user name in the second. The box shows `[personal]`.
