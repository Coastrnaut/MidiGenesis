# MG-1120 (Round 8 F43-D6): no r6:table or r6:num marker under an `## Appendix` heading of the manuscript (the drift
# check and `mg_evidence tables` read the markers there); the self-test plants an appendix marker and a marker in a
# moved file. When MG-1121 lands research's topic-3 file, it is added with --also by wording note.
# Registered again for the pending feature after Phase 2 D3 (cf1b87619f) retired this file; the check code stayed.
mg_add_repo_check(NAME governance.r8_manuscript_markers CHECK manuscript-markers
    PASS_REGULAR_EXPRESSION "manuscript-markers: [0-9]+ markers, 0 defects")
mg_add_repo_check(NAME governance.r8_manuscript_markers_selftest CHECK manuscript-markers ARGS --self-test
    PASS_REGULAR_EXPRESSION "manuscript-markers self-test: OK")
