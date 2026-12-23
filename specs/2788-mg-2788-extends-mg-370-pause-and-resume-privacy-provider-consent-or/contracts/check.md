# Contract: backlog.r8_515.ac01 (MG-2788)

Program `mg2788_resume_no_resend_check` (mg_core_tests), no arguments. Scenarios: unknown via PauseControl, response incomplete
via SessionControls, in flight at a stop via save and close -> reopen -> resume; then a dispatch attempt (refused) and the
person's explicit retry (one new request). Prints one line per scenario, then
`planted fault (resume re-sends the single request): caught` and `mg2788_resume_no_resend_check: OK`. Exit 0 only when every
scenario holds and the planted fault is caught. No provider, no key, no network.
