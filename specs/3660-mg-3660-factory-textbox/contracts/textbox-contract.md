# Contract: main text box Create (MG-3660)

| Situation | Result |
|---|---|
| AI chosen and available, song open | AI verbs panel: Create + sentence prepared; 0 sends; no offline job |
| AI chosen and available, no song | new-song window prepared; 0 sends; no folder |
| AI chosen, not available | refusal `ai.backend.unavailable` naming the AI and reason; offline button shown; 0 sends; no job |
| Offline button pressed | one offline job; note "Made offline (no AI)." |
| No AI chosen | one offline job; note "Made offline (no AI)." |
| Empty text | refusal `ai.verb.sentence` |

Object names: `simpleOfflineInstead` (button), `aiNewSongWindow` (window).
