# MG-3459: each note of docs/lab/engineering/research/studio-research-notes.md is marked exactly once.
mg_add_repo_check(NAME governance.research_note_marks CHECK note-marks)
mg_add_repo_check(NAME governance.research_note_marks_selftest CHECK note-marks ARGS --self-test
    PASS_REGULAR_EXPRESSION "note-marks self-test: OK")
