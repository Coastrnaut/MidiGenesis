# Quickstart: MG-3914

Build `mg_studio_tests`, then:
`ctest --preset agent-ninja-release -R "^(test_factory_panel|test_factory_ask)$" --timeout 900`
Expect: uncertain rerun cancelled sends nothing; confirmed sends one attempt; held rerun unchanged; a live lock shows the
in-flight cell as sending with Rerun off.
