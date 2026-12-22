# Quickstart: MG-1290
With `MIDIGENESIS_CONSENT_STORE` set to a temp file: import a MIDI file as a song, `studio consent rights --answer no`,
then `studio consent show --json` reads `rights.answer = "no"` and every send scope `recorded: false`.
Tests: `ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(backlog\.mg_1290\.ac01_rights_answer|backlog\.r8_257\.ac01|cli\.r6_consent_single_store|cli\.r6_parity_execute|governance\.interface_index)$"`.
