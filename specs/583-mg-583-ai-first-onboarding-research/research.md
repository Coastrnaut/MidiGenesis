# Phase 0 research: MG-583

The findings themselves live in `docs/round4/research/onboarding-and-ia.md`; this file records the planning decisions.

## Source selection

- **Decision**: 20 new sources S990..S1009: Anthropic List Models, Get a Model, Context windows, Effort; LM Studio REST
  list models; VS Code UX guidelines (Command Palette, Walkthroughs, Views) and docs (User interface, Custom layout);
  NN/g Onboarding tutorials vs contextual help, Mobile-app onboarding; Google PAIR Errors + graceful failure and Mental
  models; Apple HIG Onboarding; Microsoft Tab View and Teaching tips; Bitwig window body and window footer; Grossman,
  Fitzmaurice and Attar (CHI 2009) learnability survey.
- **Rationale**: official vendor documentation for the connection flow (the only authority on API fields), official
  design guidance of the platforms and tools the owner named, NN/g as named by the owner, one peer-reviewed survey on
  learnability in addition to the already registered peer-reviewed HAX paper (S310).
- **Alternatives considered**: ACM full texts (blocked, HTTP 403: Scarr et al. 2011 and Kelleher and Pausch 2005 not
  registered because neither abstract nor full text could be read); Apple HIG HTML (JavaScript-only; read through the
  page's own documentation JSON at developer.apple.com, recorded as the method); Logic Pro main window page (body not
  returned by the fetch; not registered); Ableton views already registered (S382/S678).

## Already registered sources reused

- HAX S310 (paper), S311 (design library), S840 (G1), S842 (G11); NN/g S381 progressive disclosure, S672 tabs, S674
  wizards, S675 empty states, S396 error messages, S398 system status, S864 defaults; Anthropic S403 models overview,
  S400 errors, S531 rate limits; LM Studio S461 endpoints, S417 offline, S418 network binding, S419 server settings;
  S725 Windows Terminal palette; S678 Ableton Live concepts.

## Checker design

- **Decision**: `scripts/round4_research_check.py --feature MG-583`, a feature table (doc path, required topics,
  required owner decisions, minimum decisions/new sources, allowed new-ID range, owner range). Rules: structure,
  decision table columns, verification kinds, owners MG-584..MG-610, every cited ID registered, every new ID in range
  cited and informing MG-583, topic and owner-decision coverage, limits section, no-user-research statement, forbidden
  fabrication phrases, no user-profile paths.
- **Alternatives**: extend `round3_research_check.py` (rejected: its feature table and source ranges are Round 3
  specific and three-digit).

## Register checkers

- **Decision**: `research_check.py` IDs `^S\d{3,4}$`, Markdown drift regex likewise, allowed features MG-137..MG-610;
  `research_review_check.py` Round 3+ sources `S\d{3,4}` with number >= 300. Self-tests updated (beyond-range ID now
  MG-611; four-digit IDs accepted, five-digit rejected).
