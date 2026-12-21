# Quickstart: MG-1161

Run `ctest --preset agent-ninja-release -R "^album\.stage_contract$"`. It builds the record of the fixture album,
compares it with the stored fixture, reads it back byte for byte and refuses every planted bad record.
