# Quickstart: MG-1620

1. Build Release (slot). `ctest --preset agent-ninja-release -R "^backlog\.cap_0225\.ac02_oversized_preference_refused_song_saved$"` passes.
2. Area: `ctest --preset agent-ninja-release -R "^(backlog\.cap_0225|core\.shell_view_session)"` passes.
