# Quickstart: MG-3779

Build `mg_core_tests mg_studio_tests`, then (offscreen):

    ctest --preset agent-ninja-release -R "^(core\.finding_audition_plan|gui\.critique\.finding_audition_(before_after|in_the_studio)|core\.findings_repair|gui\.ab_audition\..*)$"

Expected: all pass. No listening is claimed; the checks read the loaded material, positions and loop bars.
