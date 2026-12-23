# Quickstart: MG-3379

1. Build through the build token.
2. `ctest --preset agent-ninja-release -R "^(backlog\.mg3379\.|cli\.studio_metrics_detail$)"`.
3. By hand: `midigenesis studio metrics --mgl empty.mgl --detail --json`. Expect every note-based row `unknown` with eligible 0,
   and key_evidence `undefined` (`empty`).
