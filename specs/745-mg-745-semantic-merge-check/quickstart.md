# Quickstart: Semantic merge check (MG-745)

1. Build `cmake --build --preset agent-ninja-release` (through the build token).
2. `ctest --preset agent-ninja-release -R "^(core\.r6_semantic_merge|core\.r6_semantic_merge_scripted_approval)"` -> 2/2.
3. By hand: `midigenesis_ws studio branch merge --branch main --from alt --base-revision <head> --json` on a workspace
   whose alt branch moves the bass above the lead -> exit 7 `ws.merge.semantic`; add `--accept-semantic` -> exit 0 and
   `studio history list` shows the version whose scope names `accept_semantic=1`.
