# Research: MG-1289

- Decision: an opener callback on the panel, set by the studio shell. Rationale: the panel only knows the store; the
  dialog needs the composer services, which the shell's ComposerServicesProvider owns. Alternative: give the panel the
  services (changes its constructor and every test; rejected).
- Decision: every role, Offline preselected. Rationale: the failed role's later tasks and other roles' unfinished tasks
  should all leave the failing provider; the person can still narrow the role. Alternative: the failed role only
  (leaves the not-started task on the failing provider; rejected).
- Decision: "dispatch" is checked with a scripted runner in the test. Rationale: core has no generic session runner;
  the runner starts each unfinished task on its assigned route and counts starts per role and per route.
