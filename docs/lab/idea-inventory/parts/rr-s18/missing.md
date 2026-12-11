# rr-s18 missing and partly-done ideas

Slice rr-s18 (pin f91f77541): docs/lab/round6/ledger.json, paper-code-mismatches.md, power-recheck.md.
No idea in this slice is fully missing. 6 are partly done.

## Edit and critique loop
- R-IDEA-31815: the critic gets the brief's constraints but does not check them (src/orchestration/independent_critic.cpp:60, 92). Located repair exists (MG-682). Still missing: a critic finding for each brief constraint that fails.

## Generation controls
- R-IDEA-31818: drum energy from 0 to 0.5 has no effect. This is documented, but the behaviour has not changed and there is no warning. A musician can turn the control and hear nothing.
- R-IDEA-31827: portable maths functions cover the Gaussian sampler and four engines. 17 calls to the C maths library remain in five generator files, so their output can still depend on the platform.

## Reproducibility evidence
- R-IDEA-31819: the compiler version is now recorded (MG-645), and CI runs on three platforms. No report compares pinned or compiled-MIDI hashes across compilers or platforms.

## Measurement
- R-IDEA-31822: a key estimate from the notes alone now exists. Its accuracy study, MG-809 (E52), is still pending, and the 'as' profile, MG-876, is deferred.
- R-IDEA-31836: in the E31 album entry, diversity is now a secondary check. The entry still names no representation that is independent of the motif-link fingerprint.
