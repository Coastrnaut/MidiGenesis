# Research: MG-853 (R6-277)

## R1 Running product tools without a process start in mg_repo_check

- Decision: a two-phase job protocol. The subcommand queues program runs by deterministic id and exits 3; the
  `cmake -P` driver runs them with `execute_process` and calls the subcommand again until it gives a verdict.
- Rationale: MG-836 forbids process starts in the C++ program; the owner's portable rule routes running programs,
  timeouts and logs through CMake. Lazy ids give multi-step flows (block steps, MCP pagination, self-test trees built
  from product output) without a second protocol.
- Alternatives: one driver per check with hard-coded command lists in CMake (would duplicate the Markdown parsing in
  CMake); running everything in CMake and passing a single file (cannot express dependent rounds such as pagination or
  self-test trees).

## R2 Arguments containing `;` in CMake command lists

- Decision: the driver escapes `;` as `\;` before appending an argument to the command list.
- Rationale: measured with `cmake -P`: `execute_process(COMMAND ${cmd})` with an element `x\;y` passes the single
  argument `x;y`.

## R3 Python semantics to reproduce

- `shlex.split(posix=True)`: whitespace splitting, single quotes literal, double quotes with `\` escaping only
  `\ " $ \`` and newline, backslash outside quotes escapes the next character; errors `No closing quotation` and
  `No escaped character`.
- `sorted(set(Path))` on Windows: case-folded parts (helper `pyPathLess` of gov_text.h, copied into the batch header
  to keep batches disjoint if needed).
- `str.strip()` and `.lower()` on ASCII; `re` patterns via ECMAScript `std::regex` (`a11y_text.h` compile helpers);
  `(?i)` inline flag mapped to the icase flag.
- Output decoding `utf-8, replace`: invalid bytes stay bytes (only ASCII patterns are matched against them).

## R4 MCP pagination

- Finding: `src/mcp` emits no `nextCursor` today; the loop (at most 50 pages) is kept for fidelity.

## R5 Timing baseline (Release, slot, 2026-12-05)

- docs.check 11.7 s, docs.check_negative 3.5 s, docs.mgl_grammar_complete 0.5 s, its negative 1.0 s,
  governance.release_docs 0.25 s, its negative 4.7 s, docs.online_offer_policy 0.15 s.
