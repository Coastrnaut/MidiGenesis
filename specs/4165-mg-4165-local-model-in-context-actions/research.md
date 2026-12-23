# Research: MG-4165

## R1 What the code does today (read 2026-12-22, main at ddf6e82066; same lines on fix/recheck-studio-2)

- ai_connection.cpp:478-492 `bindContextActions`: `peek(StudioComposeClaude)`; no provider -> `setProviderSeam({}, {}, {},
  false)`, reason dropped; else a seam that calls `contextReply`.
- ai_connection.cpp:328-337 `peek` ignores its entry argument and calls `build(ps, entryFor(ps.provider))`; with the local
  provider chosen it builds the local route (StudioComposeLocal). `contextReply` (ai_connection.cpp:~440) uses `route()`,
  which also follows the chosen provider (ai_connection.cpp:386).
- ai_connection.cpp:201-228 `useLocalOffer` stores the local choice, sets local-only network mode when it was offline,
  derives the parameters, stores the profile and calls `configurationChanged()`, which re-runs `bindContextActions`.
- context_action_dialog.cpp:97-100 and :186-189: with no seam the route item reads "Connected model (none available)" and
  the status line "No provider is available. ...": no reason.
- Measured (MG-4048, `everyActionLocal`): after the start screen connects the loopback stand-in, `providerAvailable()` is
  false and the stand-in receives 0 requests.

Decision: the ledger's cause ("binds only the Claude route") is not literal; the real cause is found by the probe (R2).

## R2 Probe (T001; filled in from the run)

The window test connects the loopback stand-in exactly as MG-4048 does and prints the binding's reason. Candidate causes,
each with its fix:
- (a) the local route's build is refused (its `unavailable` text names why: network mode, consent, model id, spend
  safety): fix the condition for the context actions, or show the reason if it is a real refusal;
- (b) the binding runs before the local choice is complete (an earlier bind keeps the empty seam): bind again when the
  connection outcome is final;
- (c) the binding never runs for this window (no `actions_` yet when `configurationChanged` runs): bind when the actions
  are installed after the connection, as the Claude case does.
Decision rule: fix only the named cause; the reason is shown in every case (R3).

Result (slot 7 runs of 2026-12-22/23): none of (a)-(c) holds. The probe prints `providerAvailable=1` and the route item
"Connected model: test/mock-local-27b (mock)": the product builds the local route for the context actions. The refusal
came from the MG-4048 window test's stand-in, which reported Claude's (cloud) capabilities for a loopback model; that
stand-in now reports a local model's capabilities (tests/gui/test_mg4048_vary_keeps_paid.cpp, c88d9f068a). So T005 needs
no product change; the reason is carried and shown as R3 says (T002).

## R3 Showing the reason

Decision: carry the route's `unavailable` text in `ContextProviderInfo`; the route item reads "Connected model (none:
<reason>)", the status line "No model can be used: <reason>. Choose the offline engine to do this without a model."
Rationale: the same sentence the compose path already shows (route()); nothing new to translate beyond the frame.
Alternative: a separate notice (rejected: the person chooses the route in that window, clarification 3).

## R4 No paid route in its place

`route()` and `peek()` build only the chosen provider; `contextReply` sends only through it and stops at the first failed
answer (MG-4048). Decision: no change; the test stores a Claude key with a Claude stand-in that must receive 0 requests.

## R5 Tests

tests/gui/test_mg4165_local_context_actions.cpp, offscreen, as test_mg4048's `everyAction(true)`: MockHttpServer listing
one loaded model on a loopback port, MOCK adapters through `setAdapterBuilder` (one for the local kind, one for Claude),
connect from the start screen, then Regenerate, Vary and Revise through `ContextAiActions::openAction`, route 1, create.
A failing stand-in checks AC-2's failure and no switch. A fresh window with no model checks AC-3. The network settings
read local-only and the stand-in's server saw every request (AC-4).
