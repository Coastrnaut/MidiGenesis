# Quickstart: MG-3945

Combined build of MG-3940..3946 (configure first; new test file): through the build token, `-j 5`, targets
`test_role_model_change_panel` and `test_revision_request_panel`. Run offscreen through the test token:
`ctest --preset agent-ninja-release -R "^(test_role_model_change_panel|test_revision_request_panel)$" --timeout 900`

Expected: the area equals the core line for a changed model and is empty for the same model and the offline route; the
first send after an unseen change makes no sender call and shows the line; the next send makes one; a resend of a
saved request with another model is refused once the same way; the existing revision panel test passes unchanged.
