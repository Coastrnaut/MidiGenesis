# MG-583 AI-first onboarding research: onboarding and information architecture

Round 4 research note (one file per feature). It turns official and primary sources into design decisions for the
owner's AI-first redesign (MG-584..MG-610). Checked by `scripts/round4_research_check.py --feature MG-583` (CTest
`docs.round4_research_mg583`).

## Scope and method

- Topics: T1 first-run onboarding; T2 AI connection from key entry to model selection; T3 tabbed and workspace
  layouts; T4 command palette; T5 panel discoverability and progressive disclosure; T6 guided empty states; T7 the
  fallback and error states of AI features.
- Method: read-only page fetches on 2026-12-01 of official documentation (Anthropic Claude API, LM Studio, Visual
  Studio Code, Microsoft Windows app design, Apple Human Interface Guidelines, Bitwig Studio), Google PAIR's People + AI
  Guidebook, Nielsen Norman Group articles (named by the owner) and one peer-reviewed CHI survey. No provider API was
  called; API fields are taken from the reference pages, not from live responses. Nothing was downloaded into the
  repository. Claims are paraphrased.
- New sources S990..S1009 are registered in `docs/lab/engineering/research/sources.json` and `docs/lab/engineering/research/source-register.md` with
  locator, claim, limits, design hypothesis, alternatives and test; already registered sources are reused by ID:
  HAX S310 (paper), S840 (guideline 1); NN/g S381 (progressive disclosure), S672 (tabs), S675 (empty states), S396
  (error messages), S398 (system status), S864 (defaults), S933 (flexibility and efficiency); Claude API S066
  (overview), S400 (errors), S403 (models overview), S464 (stop reasons), S531 (rate limits); LM Studio S418 (network
  binding), S419 (server settings), S461 (OpenAI-compatible endpoints); S725 (Windows Terminal palette); S495
  (Windows keyboard accessibility).
- Candidates not registered: Scarr et al., CHI 2011 (transitions to expertise) and Kelleher and Pausch, CHI 2005
  (stencils tutorials): the publisher pages refused automated fetches (HTTP 403) and the metadata service had no
  abstract, so no claim is made from them. The Logic Pro main-window page returned navigation only; it is not cited.

## No user research

No user research was done for this note: no participants, interviews, surveys, usability tests or listening sessions.
Automated checks and document reading are not user research. Statements about what people do come from the cited
sources and keep those sources' populations and limits. Usability claims for the redesign stay open until a real
evaluation exists (owner decision: no human-participant study in this project).

## Owner decisions

Inputs from the owner (2026-12-01), not findings:

- OD-R4-1: offer an LLM by default, with an announced offline fallback.
- OD-R4-2: connect Claude by pasting an API key; the newest Opus and every parameter are chosen automatically.
- OD-R4-3: auto-detect a running LM Studio.
- OD-R4-4: nothing hidden behind View > Panels.
- OD-R4-5: a main Studio tab plus a Panels tab where every panel is anchored, switchable in one step.

## T1 First-run onboarding

- Apple's onboarding guidance (S1003) asks for brief, optional onboarding: teach by doing, prefer short contextual tips
  to one long walkthrough, do not show a skipped tutorial again automatically but keep it findable, postpone
  nonessential setup behind sensible defaults, and request a permission when the feature that needs it is first used
  unless the app cannot work without it.
- NN/g (S1001) recommends skipping onboarding whenever the interface can stand on its own; its analysis found
  tutorials did not improve task performance, and onboarding should be short, focused on what is unfamiliar and
  skippable. NN/g (S1000) explains why: push tutorials interrupt people who want to start (the paradox of the active
  user), are skipped and forgotten, while pull help that appears when the person reaches a feature works better.
- VS Code walkthroughs (S996) are short multi-step checklists where every step has an action starting with a verb;
  too many steps or several walkthroughs are discouraged.
- Google PAIR (S1009) asks AI products to explain the benefit rather than the technology, onboard in stages, state
  early what the system can and cannot do, and keep a non-AI path for when the AI fails. HAX guideline 1 (S840, S310)
  likewise asks to make clear what the system can do.
- Defaults are rarely changed (S864), so the default path on first run decides what most people experience.
- Implication: the first screen offers AI song creation (OD-R4-1) and an equally visible offline start; consent and
  the key are requested when the person chooses AI, not before the window opens.

## T2 AI connection from key to model

- The Claude Models API (S990) lists available models with the most recently released first, and each entry carries
  `id`, `display_name`, `created_at`, `lifecycle` (active, deprecated or retired), `line` (for example `opus`; the
  docs say not to infer the line from the ID; it may be null), `max_input_tokens` (context window), `max_tokens`
  (largest allowed `max_tokens`) and a `capabilities` object (effort levels, thinking types, structured outputs,
  image and PDF input, batch). Retired models are listed only when requested. Get a Model (S991) returns the same
  object for an ID or alias and resolves aliases to IDs.
- Context windows (S992): everything in a request counts toward the window, including tool definitions and the output
  with its thinking. Input alone above the window is refused with HTTP 400; on Claude 4.5 and newer models an input
  plus `max_tokens` above the window is accepted and generation stops with `model_context_window_exceeded`. Token
  counting is the documented way to check before sending.
- Effort (S993): `output_config.effort` with levels low, medium, high, xhigh and max; omitting it applies the model's
  default (the page names medium as the default of the newest Opus and high for most other models); not every model
  supports every level; at high effort and above a large `max_tokens` is advised because it caps thinking plus text.
- Authentication and errors are already registered: API overview (S066), errors including 401/403/429/529 (S400),
  rate limits with retry-after (S531), stop reasons (S464), models overview (S403).
- LM Studio (S994) exposes `GET /api/v1/models`: every downloaded model with type, key, display name, format,
  `max_context_length` and `loaded_instances`; a model with no loaded instance is not loaded, and each loaded
  instance's config gives the `context_length` it was loaded with. The OpenAI-compatible endpoints (S461) use a base
  URL such as `http://localhost:1234/v1` in the documentation examples; the port is a server setting (S419) and
  serving on the local network is an explicit opt-in that binds beyond 127.0.0.1 (S418).
- Implication: a pasted key can be validated with the model list (no generation, no cost), the newest active Opus is
  the first `line == opus`, `lifecycle == active` entry, and every request parameter can be derived from documented
  fields with conservative fallbacks when a field is null (OD-R4-2). LM Studio is detected only on the configured
  loopback port and a local model counts only when it has a loaded instance (OD-R4-3).

## T3 Tabbed and workspace layouts

- Microsoft's Tab View guidance (S1004) separates static tabs (fixed set and order, like settings pages) from document
  tabs; there should always be an active tab; Ctrl+Tab and Ctrl+Shift+Tab cycle, Ctrl+1..Ctrl+8 select a tab by
  position and Ctrl+9 the last; arrow keys move focus within the tab strip and Tab leaves it. NN/g (S672) adds that
  tabs suit a few peer views with short labels and a clearly indicated selection.
- Bitwig's window (S1006, S1007) keeps a central panel that cannot be hidden, a secondary panel area below it, access
  panels on the right and the inspector on the left; each panel has a footer icon and a shortcut, and only one panel
  per icon cluster shows at a time, so panels are anchored to fixed areas and toggled in one action.
- VS Code (S998) arranges the activity bar, primary and secondary side bars and a panel; views can be shown, hidden,
  moved and opened by name; VS Code custom layout (S999) adds keyboard move commands and a command that resets every
  view to its default location.
- Implication: a Studio tab (the song) and a Panels tab with fixed panel areas give every panel a permanent, visible
  home (OD-R4-5); the View menu remains as a mirror only (OD-R4-4).

## T4 Command palette

- VS Code's Command Palette (S998) gives keyboard access to nearly every function and shows the shortcut of each
  command; its extension guidance (S995) asks for clear names grouped under a category prefix, no emoji, and no
  overriding of existing shortcuts.
- The Windows Terminal palette (S725, registered by MG-401) builds the list from the same action definitions as the
  key bindings.
- The CHI 2009 learnability survey (S1008) proposes a classification of learnability problems derived from a
  question-suggestion study; its abstract reports that this protocol found more learnability problems than
  think-aloud and that the categories can guide design. That learnability is a separate problem class from first
  use supports designing for finding functions and for moving to faster methods; which categories the survey names
  was not read here, so this is a design hypothesis. NN/g's efficiency heuristic (S933) asks for accelerators that
  experts can adopt.
- Implication: one palette over the same actions as the menus, with panel and tab entries, category prefixes and
  visible shortcuts.

## T5 Panel discoverability and progressive disclosure

- NN/g (S381) recommends showing the few most important options first and the rest on request, and warns against more
  than two disclosure levels.
- VS Code views (S997) ask extension authors to keep views few, give each an icon and a short name, and not duplicate
  functionality; VS Code (S998) lets any view be opened by name.
- Microsoft teaching tips (S1005) are for non-critical, contextual teaching; tips should be rare, staggered and
  succinct (the page reports people read 3 to 5 words before deciding), and never carry errors or critical status.
- Google PAIR (S1009) recommends revealing features when they become relevant.
- Implication: a simple and a professional level (two levels only), every panel searchable and reachable in one step,
  and pull-style help per panel rather than a startup tour.

## T6 Guided empty states

- VS Code welcome views (S997) appear when a view has no content and explain how to start: prefer links, keep buttons
  for primary actions, use link text that says where it goes, keep the content short, no promotional content.
- NN/g (S675) asks empty states to communicate system status, increase learnability and give direct pathways to the
  next action.
- Implication: every empty panel says what it is for, why it is empty, and offers one primary action; the empty Studio
  offers both an AI start and an offline start.

## T7 AI fallback and error states

- Google PAIR's errors chapter (S1002) distinguishes user, system and context errors and failstates, asks for a path
  forward in every failure, returning control to the person with the context needed, and honest, humble messages.
- NN/g error-message guidance (S396) asks for visible, plain-language messages that explain the problem and a
  remedy; visibility of system status (S398) asks for timely feedback about state.
- Claude API errors (S400) and rate limits (S531) define the HTTP classes (authentication, permission, rate limit,
  overloaded, server errors) and retry-after headers; S464 documents the stop reasons including truncation.
- Model lifecycle (S990, S991): a model can become deprecated or retired; retired models fail inference.
- Implication: every AI failure names its cause, offers the offline alternative and a fix; nothing switches
  provider silently; uncertain requests are not resent automatically.

## Decision table

| ID | Sources | Decision | How verified | Owners | Topic | Owner decision |
|---|---|---|---|---|---|---|
| R4-D01 | S1003, S1001, S864 | First run opens a start screen with "Create a song with AI" as the primary action and an equally visible "Start offline"; no setup wizard blocks the app and the offline engines work with zero setup. | test: MG-606 scripted journey reaches a generated draft offline with zero setup steps | MG-586, MG-606 | T1 | OD-R4-1 |
| R4-D02 | S1000, S1003, S996, S1005 | No tutorial at first launch; teaching is pull-style (contextual tips on first use, dismissible, re-openable from Help); the guided tour is opt-in, at most a few action steps, and once skipped is never shown automatically again. | test: MG-603 skipped tour stays skipped after restart and is reachable from Help | MG-603, MG-599 | T1 | - |
| R4-D03 | S1003, S1009, S840 | Consent is requested when the person first chooses an AI action, with what is sent, to whom and why; nothing connects before acceptance. | test: MG-585 network probe shows zero outbound connections before acceptance | MG-585, MG-586 | T1 | OD-R4-1 |
| R4-D04 | S840, S310, S1009 | The AI offer states plainly what the AI does (MIDI drafts the person reviews and approves; it can be wrong) and that Claude use is billed to the person's key, describing benefits rather than technology. | inspection: MG-586 start-screen strings reviewed against HAX G1 and PAIR mental-models guidance; MG-604 guide text | MG-586, MG-604 | T1, T2 | OD-R4-1 |
| R4-D05 | S990, S066, S400 | Claude connect is one paste field: the key is validated by listing models (no generation, no cost), stored in Windows Credential Manager, shown masked afterwards, and a 401/403 gives a "key rejected" message with a retry. | test: MG-587 local fake-server test: valid key lists models, rejected key shows the message, key text never logged | MG-587, MG-591 | T2 | OD-R4-2 |
| R4-D06 | S990, S991, S403 | The newest Opus is the first model in the list with `line == opus` and `lifecycle == active` (newest-first order, `created_at` as tie-break); the line is never inferred from the ID; without such a model the newest active model is offered and the choice is announced. | test: MG-588 fixture model lists (order, deprecated skipped, null line ignored, no Opus) | MG-588 | T2 | OD-R4-2 |
| R4-D07 | S990, S992, S993 | Parameters are derived per request: `max_tokens` from the model's `max_tokens` capped by the task budget, input budget from `max_input_tokens` minus `max_tokens`, effort from the task profile limited to supported levels (else omitted for the model default), thinking left at the default; null fields fall back to documented conservative values that the status shows. | test: MG-588 fixtures with full metadata, null limits and a model without effort | MG-588 | T2 | OD-R4-2 |
| R4-D08 | S992, S464 | Before sending, input is counted against the window; an over-long input is refused locally with an explanation, and `model_context_window_exceeded` or `max_tokens` stops are shown as truncated, never as success. | test: MG-588 and MG-590 stop-reason and over-length fixtures | MG-588, MG-590 | T2, T7 | - |
| R4-D09 | S994, S461, S419 | LM Studio auto-detect asks only the configured loopback address (default port of the documented examples) for `GET /api/v1/models`; a model is usable only with a loaded instance, and the instance's `context_length`, not `max_context_length`, sets the context budget. | test: MG-589 fake local server: not running, running without a loaded model, loaded model with a context length | MG-589 | T2 | OD-R4-3 |
| R4-D10 | S418, S419, S398 | Detection never scans ports or the network and never binds or contacts non-loopback hosts; its result appears as a status ("Local model ready", "LM Studio running, no model loaded", "LM Studio not found") and never switches the active provider by itself. | test: MG-589 probe records connections only to the configured loopback endpoint | MG-589, MG-590 | T2, T7 | OD-R4-3 |
| R4-D11 | S1004, S672 | The main window has two static top-level tabs, Studio and Panels, never closable or reorderable, always one active; Ctrl+1 and Ctrl+2 select them and Ctrl+Tab cycles. | test: MG-596 Qt test switches tabs in one key press each and finds no close button | MG-596, MG-597 | T3 | OD-R4-5 |
| R4-D12 | S1006, S1007, S999 | The Panels tab anchors every panel in a fixed area (left, right, bottom, centre) with one visible toggle and shortcut per panel and one panel per area cluster at a time; positions are not lost when a panel is hidden. | test: MG-597 every catalogued panel is shown by exactly one action from the Panels tab | MG-597, MG-584 | T3 | OD-R4-5 |
| R4-D13 | S998, S1006, S997 | Nothing is reachable only through View > Panels: every panel is listed in the Panels tab and in the palette, and the View menu mirrors them. | test: MG-584 catalogue test: no primary task requires View > Panels | MG-584, MG-597 | T3, T5 | OD-R4-4 |
| R4-D14 | S999 | A "Reset layout" command restores every panel to its default area. | test: MG-596 reset restores the default panel areas | MG-596 | T3 | - |
| R4-D15 | S995, S998, S725 | The command palette lists every menu command from the same action objects, with a category prefix, plain name and current shortcut; it adds no shortcut that overrides an existing one. | test: MG-598 every menu action appears once with category and shortcut; no shortcut collision | MG-598 | T4 | - |
| R4-D16 | S998, S1008 | The palette contains "Open panel: ..." and "Go to Studio" / "Go to Panels" entries, so every panel is found by name. | test: MG-598 searching each panel name returns its open entry | MG-598, MG-597 | T4, T5 | OD-R4-4 |
| R4-D17 | S998, S1008, S933 | Each palette entry shows its shortcut so frequent commands can move to the keyboard. | test: MG-598 entries with a shortcut display it | MG-598 | T4 | - |
| R4-D18 | S381, S1009, S1008 | Two levels only: Simple shows the core Studio panels; Professional shows all panels; switching never hides data or loses work, and every panel stays reachable through the palette at both levels. | test: MG-602 every panel visible at Professional and reachable by palette at Simple | MG-602, MG-584 | T5 | OD-R4-4 |
| R4-D19 | S1005, S1000, S997 | Every panel has a help button that opens its Panel reference entry; first-use tips are rare, short and dismissible and never carry errors or critical status. | test: MG-599 every panel has a help id that resolves in the MG-605 reference | MG-599, MG-605 | T5 | - |
| R4-D20 | S997, S675 | Every empty panel shows what it is for, why it is empty and one primary action, with specific link text and no promotion. | test: MG-599 empty-state test per panel (title, reason, at most one primary button) | MG-599 | T6 | - |
| R4-D21 | S675, S1009, S1002 | The empty Studio offers "Describe a song" (AI) and "Start from a template" (offline) as equal choices. | test: MG-592 journey from an empty Studio to a draft through both paths | MG-592, MG-586 | T6 | OD-R4-1 |
| R4-D22 | S1002, S396, S398, S400 | Announced fallback: when AI is unavailable (no key, no network, key rejected, rate limit, overload, timeout, LM Studio absent or unloaded, consent declined, budget exhausted) the status bar and the requesting panel name the cause and offer the offline alternative; offline generation runs only after that notice; no silent switch to another remote provider. | test: MG-590 fault-injection matrix: each cause gives its message and offline offer and contacts no other provider | MG-590 | T7 | OD-R4-1 |
| R4-D23 | S1002, S400, S531 | Errors are grouped by what the person can do: fix (reconnect or replace key), wait (rate limit or overload, with the retry-after time; uncertain requests are not resent automatically), or work around (a failstate: use the manual tools). | test: MG-590 classification table over the documented HTTP error classes | MG-590, MG-595 | T7 | - |
| R4-D24 | S990, S991 | When the selected model becomes deprecated or retired, the app announces it and offers the newest active Opus; it never switches silently. | test: MG-588 fixture with a deprecated selected model produces the announcement | MG-588, MG-590 | T2, T7 | OD-R4-2 |
| R4-D25 | S398, S310 | The connection state is always visible in the status bar (Offline, Claude with model name, Local with model name) and opens the connection page when activated. | test: MG-590 status text for each connection state | MG-590, MG-596 | T7 | OD-R4-1 |
| R4-D26 | S1008, S310 | Real-provider connection and onboarding comprehension are not claimed from automation: the real Claude connect check is run by the owner, and usability stays unclaimed without real evaluation. | owner-review: MG-607 owner-run real connect check record | MG-607 | T1, T2 | OD-R4-2 |
| R4-D27 | S1004, S495 | Tabs, panel toggles and the palette are fully keyboard operable with accessible names; arrow keys move within the tab strip and Tab leaves it. | test: MG-608 accessibility gate over the new tabs, toggles and palette | MG-608, MG-597 | T3, T5 | OD-R4-5 |

## Conflicts and open questions

- OD-R4-1 versus the current offline-default rule (CLAUDE.md and the constitution): offering AI first is compatible
  with "zero outbound connections unless the person enables a provider" only if acceptance and consent come before
  the first connection (R4-D03). The policy text change belongs to MG-585; this note changes no policy.
- OD-R4-2 "every parameter automatic" versus the effort guidance (S993), which asks developers to run their own
  evaluations before choosing a level: the automatic choice is a documented default per task profile, recorded in
  provenance, and visible; it is not claimed optimal.
- Apple (S1003) allows asking for a permission during onboarding when the app cannot work without it; MidiGenesis
  works offline, so consent is asked at first AI use, not at first launch.
- VS Code (S997) prefers links over buttons in welcome views, while NN/g (S675) emphasises direct pathways; R4-D20
  keeps one primary button plus links.

## Limits

- Documentation, not observation: vendor pages describe intended behaviour and can change after the access date
  (2026-12-01); API field names and defaults must be rechecked when MG-588 is implemented.
- The model-list and LM Studio fields come from reference pages; no live response was inspected (no provider call is
  allowed in research). Example values on those pages are illustrative.
- NN/g articles are practitioner research with their own, mostly mobile and web, populations; Apple, Microsoft and
  VS Code guidance targets their own platforms; Bitwig documents one DAW's layout. None was tested with MidiGenesis
  users.
- The CHI 2009 survey (S1008) was read at abstract level from the authors' institution page; the abstract does not
  describe the study's population or software, so the survey frames problem categories, not effect sizes.
- Sources disagree on details (links versus buttons; onboarding permission timing); the choices above are design
  hypotheses for the owning features to test, not established results.
- No user research was done; no usability, preference or comprehension result is claimed.
