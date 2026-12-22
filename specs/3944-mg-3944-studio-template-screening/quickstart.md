# Quickstart: MG-3944

Combined build (configure first; new test file): through the build token, `-j 5`, target `test_template_screening` and
`test_template_panel`. Run offscreen through the test token:
`ctest --preset agent-ninja-release -R "^(test_template_screening|test_template_panel)$" --timeout 900`

Expected: planted rows count their hits and the area equals the core notice; built-ins read "nothing found"; a typed
hidden character adds the core explanation for that value; a value refused for another reason adds none.
