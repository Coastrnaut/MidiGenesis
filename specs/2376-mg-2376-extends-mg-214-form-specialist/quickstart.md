# Quickstart: MG-2376

Build the targets through the build token (see CLAUDE.md slot rules), then:

```text
ctest --preset agent-ninja-release -R "^backlog\.r8_103\.|^test_orch_form$|^cli\.r6_studio_adherence$" -j 8 --timeout 900
```

Expected: `mg2376_form_extensions_check: OK` for ac01..ac03; the MG-214 form tests and adherence goldens unchanged.
Manual: `midigenesis adherence fixture.mid --brief brief.json` with a coda section `"theme_return": "A"` shows the
`section.theme_return` item met with the carrier and source tracks.
