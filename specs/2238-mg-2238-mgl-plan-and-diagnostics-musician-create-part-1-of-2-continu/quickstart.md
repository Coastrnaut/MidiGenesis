# Quickstart: MG-2238

Build Release (agent preset), then:

    ctest --preset agent-ninja-release -R "^(backlog\.cap_0597\..*|cli\.mgl_validate_quote|core\.r6_mgl_(fixits|version_corpus|diag_(registry|quality|locators))|governance\.r6_mgl_diag_registry_fresh|core\.mgl_lint.*)$"

Expected: the four backlog cases print `mgl_musician_check: OK`; the version corpus is unchanged (no recorded outcome
differs); `midigenesis mgl validate planted.mgl` shows `7:15 "pianno":` before the error code.
