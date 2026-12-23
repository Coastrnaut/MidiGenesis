# Quickstart: MG-4163

1. After the combined build: run the CTest regex of [tasks.md](tasks.md).
2. By hand: `mg_core_tests midi_checks_seen_check write DIR`, then `midigenesis validate DIR/overlap.mid`, `DIR/split.mid`, `DIR/tempo.mid`, and `midigenesis adherence DIR/ring.mgproj --brief DIR/brief.json --findings` ([contract](contracts/report-lines.md)).
