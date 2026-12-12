# Quickstart: MG-1219

Build Release through the build token (CLAUDE.md slot rules), then run
`ctest --preset agent-ninja-release -R test_real_validation_cli --timeout 900` through the test token.
Expected: `midiParityAcrossBackends` passes (equal sha256 values, equal fullsong outcome, CLI arm `claude-cli`,
keep-copy verified). No real `claude` is started.
