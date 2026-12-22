# Research: MG-3029

## R1 Which panels take a branch
Decision: RegionInstructionPanel, AiVerbPanel and CandidateFlowPanel are built with "main" (studio_shell.cpp:1227, 1248, 1324). The approval inbox and proposal details take no branch (they list across branches) and stay. The context AI actions already read the document head branch (context_ai_actions.cpp:244).

## R2 How helpers follow a switch
Decision: the provider reads `document->activeBranch()` (or "main" in legacy mode or when empty); WorkspacePanelHost compares (generation, branch) and recreates its panel on change, on its next ensurePanel (its showEvent) and at once when visible, triggered by the document's changed() signal. A prepared, unsent AI verb request dies with the old panel; the new panel shows "The draft changed; prepare again" when the old one had a prepared request. A running send is not cut: the host defers the recreate until the old panel reports it is idle (one attempt, never resent), then the result stays a candidate on its branch.
Alternatives: a setBranch() on each panel (rejected: three state machines to keep consistent).

## R3 Recording the last draft
Decision: settings key `ui/startScreen/lastDraft`, value = lines "<location>\t<branch name>", at most kMaxRecentSongs entries, newest first, written on every successful switchBranch and on project open; decoded leniently (bad lines dropped). Never written into the song's folder.

## R4 Revise route
Decision: Compose page revise mode sets a handler that calls the AI verbs host's panel: setVerb(GlobalChange), setSentence(text), prepare(), then shows the panel (as the Create handler does for Create). No AI chosen: the existing ai.backend.unavailable refusal text, and the alternative button reads "Open in Edit".

## R5 Keys
Decision: "&Revise this song" (Alt+R); start screen mnemonics today: &Don't show (D), short &tour (T). keyboard.md gets a "Start screen" line under the Studio 2.0 section.
