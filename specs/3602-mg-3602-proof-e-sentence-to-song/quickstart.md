# Quickstart: Proof E checks

From the slot root, through the build and test tokens (see CLAUDE.md):
1. Build `agent-ninja-release`.
2. `ctest --preset agent-ninja-release -R "^(core\.proof_e_flow|test_proof_e_gui|core\.ai_verbs|core\.chart_repair_loop)$"`
   with QT_QPA_PLATFORM=offscreen.
Expected: local brief of each proof sentence (funk, industrial metal) with marks; captured interpreter reply read; a
writer reply with errors repaired once; uncertain write blocks the next step until closed; Apply commits main as the
person; Cancel adds no main version; offline Write labelled offline with mismatches shown; 0 sends without confirm.
Live proof (lead only, owner budget, not in tests): steer E, 4 sends: brief + write for each of the two sentences.
