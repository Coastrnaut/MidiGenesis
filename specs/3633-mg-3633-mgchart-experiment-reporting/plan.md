# MG-3633 plan

Technical context: C++20, Qt-free core (src/workspace/experiment_report.cpp). The report reads each workspace's result.json (decisions, byte-stable), run.json (route and 9A use), metrics-<n>.json (wall, CPU, cache, scratch, first eligible), proposal.json and credit.json. Requests are merged by title, plan and step id; the most complete state wins, and raw rows stay counted as correlated repeats.

Constitution check: Principle II, VI (no unsupported claims: unknown stays unknown, no forecast without a measured positive rate). Pass.

Tests: `core.experiment_report`.
