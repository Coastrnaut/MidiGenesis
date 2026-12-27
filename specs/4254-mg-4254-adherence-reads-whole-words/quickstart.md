# Quickstart: MG-4254 (after the shared build)

1. `midigenesis adherence tests/fixtures/adherence_reading/song.mid --prompt "jazz in C sharp minor"`: no arpeggio
   instruments item; `"reading": 3`.
2. `midigenesis adherence ... --brief tests/fixtures/adherence_reading/stored.json`: the arpeggio part asked for as
   before; `"reading": 1` and a `reading_note` naming "arp" inside "sharp".
3. The same with `marked.json` (`"reading": 3`): no arpeggio, no note.
4. `bad-*.json` (marks 1, 4, "3", 2.5): exit 5, `adherence.brief.value`.
5. Tests: `ctest -R "^(core\.adherence_reading_|cli\.adherence_reading|cli\.adherence_unmeasured|governance\.(interface_index|r6_test_honesty))"`.
