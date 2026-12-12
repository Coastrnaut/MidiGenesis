# Quickstart: MG-1231

Build as in the slot rules (build token, agent-ninja-release), then
`ctest --preset agent-ninja-release -R "core\.(r8_archive_near_copies|ranking.*|r6_chebyshev)$" --timeout 900`.

Expected `core.r8_archive_near_copies` output: inversion merged with `objective_vector_close`, transposed copy merged
with `near_copy` (similarity 1.000), the per-class table (original, transposition, jitter, revoicing, distinct), and
`planted failures detected: 2/2`, then `r8_archive_near_copies_check: OK`.
