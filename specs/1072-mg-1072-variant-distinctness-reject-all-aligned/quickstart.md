# Quickstart: MG-1072

From the slot root, through the build and test tokens (see CLAUDE.md):

1. Build Release: `cmake --build --preset agent-ninja-release -j 8` (wrapped in msvc_env + build_token).
2. Run the feature tests: `ctest --preset agent-ninja-release -R "^core\.(variant_distinct|audition_align|variant_jobs|ab_audition|candidate_rejection)" -j 8 --timeout 900`.

Expected:
- `core.variant_distinct` prints `variant_distinct_check: OK`; the event report
  `build/.../variant_distinct/event-report.txt` lists each seed/index with key, group, note count and first difference;
  planted metadata-only pairs share a key, planted one-event changes do not (SC-001, SC-002).
- `core.variant_jobs` covers reject-all, skips, failed commit (all or none), crash during preview and read-only
  refusal; accepted song hash, head and version count unchanged (SC-003, SC-004).
- `core.audition_align` prints `audition_align_check: OK`: common origin, releases on switch, all-notes-off on stop,
  cleared state on cancel, refusal codes (SC-005).
- No test opens a network connection or a provider (SC-006).
