# MG-586 Start screen: evidence

Original feature evidence: `red-*`, `green-*`, `build-release.log`, `governance-docs-ux-after-merge-main.log` and
`offline-pre-acceptance-with-start-screen.json` (unchanged).

## Amendment 2026-12-02: Round 4 integration (follow-up of MG-586, MG-590, MG-592)

The start screen's "Compose with AI" now runs the real connection flow instead of the "not available" default:
`StudioShell` installs `StudioAiConnection` (`src/gui/ai_connection.h`) and `makeStudioConnectionFlow()` (flow name
`studio`). The flow accepts through the MG-585 online-offer policy first, then looks for a loaded model on this
computer (MG-589 detection, 127.0.0.1 only, trigger `ai_accepted`), offers it ("Use local model <name>" / "Connect
Claude instead" / Cancel), otherwise opens the MG-587 Connect Claude dialog bound to the window's settings file,
credential store and consent store. It reports Connected, Cancelled or Failed exactly once; a Claude check that cannot
reach the provider reports Failed (connection_failed) and the start screen announces the offline fallback. After
Connected the start screen opens the AI composer (`composeWithAi()`, MG-592) and then enters the composing state.
`setConnectionFlow(nullptr)` still restores the "not available" flow (`test_start_screen::unavailableFlowAnnounces`
now asserts the installed `studio` flow first). File > Compose with AI (Alt+F, P) and File > Connect AI...
(Alt+F, E) are QActions (`actionComposeWithAi`, `actionConnectAi`) with IA catalogue rows for the command palette.

Recent songs moved out of the per-user view settings into their own store (`<settings>.recent.ini`, or the per-user
`<application>-recent` INI), so MG-404's rule that the user settings never hold a song location holds again
(`test_session_view_restore::fileProjectsKeepTheirOwnView`); a list written by an older build is moved over once.

Evidence of the integration: `.autonomy/evidence/MG-586/integration-20261202/` (red and green runs, see its notes).
All providers in those runs are mocks (scripted models list, scripted adapter behind the real factory chain, a mock
loopback server on a random port); nothing contacted Claude or the owner's LM Studio.
