# Research: MG-3082

## R1 Is the ask already met?
Click identity with level of detail: yes (backlog.cap_0010.ac01 0 mismatches on notes100k; ac03 LOD hit-grid plant). Frame budget: measured and printed for notes100k (ac02 `productCase("notes100k", 20)`), required only for the plant. Decision: require it for the product renderer. Alternative: leave as is and close as covered (rejected: "raster p95 under 33 ms" is then never checked).

## R2 Planted fault
Decision: reuse DeferredPlant on notes100k (the deferred preparation is the "zoom whole song within frame budget step skipped" of the oracle). Alternative: a new plant that skips fitting the view (rejected: changes click identity, not time; ac01's density plant already covers wrong hits).

## R3 Host variance
The gate runs ctest -j 24; RUN_SERIAL keeps the timing test alone. Gate cycle-time rule 3 reruns a failure once; a pass only on rerun goes to known-flaky.
