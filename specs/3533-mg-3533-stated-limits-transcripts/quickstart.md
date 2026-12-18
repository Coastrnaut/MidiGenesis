# Quickstart: MG-3533

1. Build Release through the build token.
2. Run through the test token: `ctest --preset agent-ninja-release -R "^(test_transcript_controls|docs\.(jargon_check|guide_privacy_security|guide_ai_composer))$"`.
3. Expected: all pass. A failure of `deletedTextIsInNoWorkspaceFile` naming a file is a product defect: report it to the
   lead with that file; do not fix it under MG-3533.
4. Read the four guide places named in research.md.
