# Research notes behind the studio and the song tools

Notes that a program checks, or that hold decisions, limits or deferred designs not written down elsewhere. They were 28 pages
in the folders of rounds 3 to 5. Each part is the old page, word for word (commit da4674fb7); only link paths are changed. A
comment line `note: MG-...` starts each part: the checks read their part by that line, so keep it, and keep the headings below it.
The sources (S...) are in [the source register](../../../../tools/repo_check/data/research/source-register.md).

| Feature | Part |
|---|---|
| MG-304 | [MG-304 Human-AI guidelines: traceability for Studio 2.0](#mg-304-human-ai-guidelines-traceability-for-studio-20) |
| MG-305 | [MG-305 Usability heuristics: review of the current studio](#mg-305-usability-heuristics-review-of-the-current-studio) |
| MG-306 | [MG-306 DAW editing research: multi-track note editing conventions](#mg-306-daw-editing-research-multi-track-note-editing-conventions) |
| MG-307 | [MG-307 Music co-creation research: musician agency, iterative generation and audition](#mg-307-music-co-creation-research-musician-agency-iterative-generation-and-audition) |
| MG-308 | [MG-308 Accessibility research: native desktop checklist for Qt Widgets on Windows](#mg-308-accessibility-research-native-desktop-checklist-for-qt-widgets-on-windows) |
| MG-310 | [Research notes: MG-310 User mental model](#research-notes-mg-310-user-mental-model) |
| MG-314 | [MG-314 research note: usability baseline](#mg-314-research-note-usability-baseline) |
| MG-315 | [MG-315 Evaluation protocol: research note](#mg-315-evaluation-protocol-research-note) |
| MG-316 | [MG-316 Research review gate: Round 3 evidence register and decision map](#mg-316-research-review-gate-round-3-evidence-register-and-decision-map) |
| MG-337 | [MG-337 Durability policy: research notes](#mg-337-durability-policy-research-notes) |
| MG-339 | [MG-339 Durable proposal receipt: research notes](#mg-339-durable-proposal-receipt-research-notes) |
| MG-351 | [MG-351 Power-loss testing: research notes](#mg-351-power-loss-testing-research-notes) |
| MG-355 | [MG-355 Portable transcripts: research notes and deferred design](#mg-355-portable-transcripts-research-notes-and-deferred-design) |
| MG-495 | [MG-495 Provider privacy review](#mg-495-provider-privacy-review) |
| MG-496 | [MG-496 Provider integration gate: research notes](#mg-496-provider-integration-gate-research-notes) |
| MG-521 | [MG-521 MIDI input: research notes](#mg-521-midi-input-research-notes) |
| MG-551 | [Research notes: MG-551 Performance gate](#research-notes-mg-551-performance-gate) |
| MG-568 | [MG-568 Accessibility usability test: research notes](#mg-568-accessibility-usability-test-research-notes) |
| MG-569 | [MG-569 Owner walkthrough protocol: research notes](#mg-569-owner-walkthrough-protocol-research-notes) |
| MG-571 | [MG-571 Release readiness gate: research notes](#mg-571-release-readiness-gate-research-notes) |
| MG-580 | [MG-580 Final reconciliation: research notes](#mg-580-final-reconciliation-research-notes) |
| MG-581 | [MG-581 Handoff and next steps: research notes](#mg-581-handoff-and-next-steps-research-notes) |
| MG-583 | [MG-583 AI-first onboarding research: onboarding and information architecture](#mg-583-ai-first-onboarding-research-onboarding-and-information-architecture) |
| MG-588 | [MG-588 Automatic provider parameters: research note](#mg-588-automatic-provider-parameters-research-note) |
| MG-613 | [Round 5 song craft research register (MG-613)](#round-5-song-craft-research-register-mg-613) |
| MG-622 | [Anti-gaming melody guards (MG-622)](#anti-gaming-melody-guards-mg-622) |
| MG-623 | [Song-level metrics (MG-623)](#song-level-metrics-mg-623) |
| MG-635 | [MG-635 genre presets: conventions and sources](#mg-635-genre-presets-conventions-and-sources) |

<!-- note: MG-304 -->
# MG-304 Human-AI guidelines: traceability for Studio 2.0

Round 3 research note. Access date for every source: 2026-11-30. Validate with
`mg_repo_check round3-research --feature MG-304` (CTest `research.round3_mg304`).

## Scope and non-goals

Scope: map each of the 18 guidelines for human-AI interaction (Amershi et al., CHI 2019, S310; current wording in the
Microsoft HAX Toolkit, S311 and S312) to a MidiGenesis Studio 2.0 requirement, a non-goal or adaptation, a concrete
failure case, a test, and the Round 3 features that own the work.

Non-goals of this feature: no UI or engine code changes; no participant study (owner decision; MG-314 and MG-569
define automated and owner-walkthrough evaluation instead); no claim that MidiGenesis conforms to the guidelines. The
matrix is a planning contract for downstream features, which may refine their rows in their own specs.

## Sources

| ID | Source | Verification | Used for |
|---|---|---|---|
| S310 | Amershi et al., Guidelines for Human-AI Interaction, CHI 2019, DOI 10.1145/3290605.3300233 | full text (author-hosted camera-ready; the ACM page refused automated access) | guideline set, phase grouping (Table 1), method and limitations |
| S311 | Microsoft HAX Toolkit Design Library, guideline entries G1-G18 | official page | current titles and short descriptions |
| S312 | Microsoft HAX Toolkit guidelines overview and components | official page (component pages not read) | failure-first planning (playbook idea), pattern lookup |

All content is paraphrased; only guideline titles are reproduced.

## Method

How the source was built (S310, Sections 3-6): 168 candidate recommendations from industry guidance, public articles
and research were clustered into 20 guidelines, reduced to 18 through an internal heuristic evaluation of 13 AI
products by 11 team members, then evaluated by 49 HCI practitioners on 20 products across 10 categories (785
examples of applications and violations, plus clarity ratings) and refined by 11 UX/HCI experts.

How this note was built: the guideline list, phase and descriptions were read from S310 Table 1 and S311; each
guideline was then mapped against the approved Round 3 decisions (AutoCreator sections 4-6: three composition modes,
draft branch for autonomous work, durable task DAG, per-role provider with common consent/budget pipeline, layered
piano roll with proposal overlays) and against the current code. A row is "partially present (baseline)" only when a
named repository path already implements part of the requirement; otherwise it is "planned". Tests marked
`Automated:` are to be implemented by the owning features; tests marked `Owner walkthrough:` are optional owner-only
checks (MG-569) and are never reported as user research.

## Traceability matrix

| ID | Guideline | Phase | Requirement | Non-goal or adaptation | Failure case | Test | Features | Status | Sources |
|---|---|---|---|---|---|---|---|---|---|
| G1 | Make clear what the system can do | Initially | The AI composer shows, before the first request, what it can produce (plan, tracks, sections, revisions), which roles are runnable/assigned/skipped and which provider each uses, including the offline native option. | No marketing copy or capability claims beyond the registered roles, strategies and providers actually configured. | A role card implies a role will run when it is not runnable with the selected provider; the user waits for output that never comes. | Automated: role catalog view lists exactly the runnable/assigned/skipped state reported by the orchestration layer for a fixture configuration. | MG-447, MG-448, MG-467, MG-468 | partially present (baseline) | S310, S311; baseline `src/gui/composer_session.cpp` |
| G2 | Make clear how well the system can do what it can do | Initially | Every result states that symbolic metrics are estimates, separates them from taste and listening, and labels provider output as nondeterministic; unknown cost or usage is shown as unknown. | No quality score presented as musical truth; no promise of quality or originality. | A high metric score is presented as "good music", or a missing usage figure is shown as zero cost. | Automated: candidate and compare views render the estimate label and "unknown" usage for a fixture with no reported usage. | MG-313, MG-463, MG-502 | partially present (baseline) | S310, S311; baseline `src/ai/keys/budget.cpp` |
| G3 | Time services based on context | During interaction | The AI never interrupts manual editing: proposals arrive in the approval inbox and overlays only; no modal dialog or focus change during a drag or edit gesture. | No proactive suggestions while the user edits; no background provider work started without an explicit request. | A completed agent task steals focus or opens a dialog mid-drag and the gesture lands on the wrong note. | Automated: delivering a proposal while a simulated drag is active leaves focus, selection and the drag state unchanged. | MG-400, MG-454, MG-427 | planned | S310, S311 |
| G4 | Show contextually relevant information | During interaction | Proposals, findings and critiques link to the bars, tracks and notes they concern; selecting a finding scrolls the roll/timeline to that region. | No global wall of AI text detached from the music. | A critique mentions "bar 12" but the user cannot find which track or version it refers to. | Automated: activating a finding selects the referenced track and bar range in the shared selection model. | MG-398, MG-444, MG-472 | planned | S310, S311 |
| G5 | Match relevant social norms | During interaction | Adaptation for a composition tool: critique and status language is neutral, specific and non-judgmental about the user's music, and offers actions rather than verdicts. | No persona, humour or praise/blame of the user's work; no imitation of named artists. | A critique labels the user's material as "wrong" without stating the rule or offering a revision. | Automated: message-catalog lint rejects judgmental terms in critique and error strings; Owner walkthrough: read a critique set for tone. | MG-313, MG-472 | planned | S310, S311 |
| G6 | Mitigate social biases | During interaction | Adaptation: genre, role and style defaults are explicit user choices with no hidden default genre or culturally ranked styles; prompts never ask providers to imitate artists. | No claim of bias-free models; bias auditing of remote providers is outside MidiGenesis control. | A blank brief silently defaults to one genre/tradition and labels others as "exotic" in the UI. | Automated: quick-start fixture with an empty brief requires an explicit genre/style choice or uses a neutral documented default shown to the user. | MG-447, MG-449 | planned | S310, S311 |
| G7 | Support efficient invocation | When wrong | Create song, revise region and regenerate candidate are reachable in at most three primary actions from the main view and through keyboard shortcuts and the command palette. | No always-on assistant; invocation is always explicit. | Revising one section requires navigating several docks and retyping the brief. | Automated: action-map test counts the primary actions for create, revise region and regenerate on a fixture project (target at most 3). | MG-401, MG-448, MG-453, MG-527 | planned | S310, S311 |
| G8 | Support efficient dismissal | When wrong | Rejecting a proposal or candidate is one action, keeps the candidate retrievable, and never alters accepted music; Cancel stops further dispatch without losing completed results. | No auto-applied proposals that must be undone to dismiss. | Rejecting a proposal deletes it permanently or partially applies it. | Automated: reject leaves the score hash unchanged and the candidate listed as rejected after restart. | MG-371, MG-454, MG-509 | partially present (baseline) | S310, S311; baseline `src/gui/composer_session.cpp` |
| G9 | Support efficient correction | When wrong | The user can edit an AI proposal before accepting (inline correction, selective acceptance), and every approval is one undoable step that respects locks. | No hidden post-processing after approval. | Accepting part of a proposal requires accepting all of it, or approval cannot be undone in one step. | Automated: selective acceptance of one track from a multi-track proposal commits one revision, undo restores the prior revision hash, locked notes untouched. | MG-379, MG-456, MG-508 | partially present (baseline) | S310, S311, S312; baseline `src/gui/composer_workbench.cpp` |
| G10 | Scope services when in doubt | When wrong | When a brief or region instruction is ambiguous or conflicts with locks, the system asks for a scope (tracks, bars, roles) or proposes a smaller scoped change instead of rewriting the song; impossible constraints fail closed. | No silent widening of scope; no silent switch to another remote provider when one is declined. | An instruction for "the chorus" rewrites every track including locked ones, or a declined provider triggers a different remote provider. | Automated: a region instruction touching a locked track yields a scope prompt/refusal and no mutation; declined consent yields no outbound request. | MG-453, MG-462, MG-486, MG-443 | partially present (baseline) | S310, S311; baseline `include/midigenesis/orchestration/state.h` |
| G11 | Make clear why the system did what it did | When wrong | Each proposal shows a concise rationale, the role and provider/model that produced it, the base revision and the notes changed; no purported private reasoning is shown. | No claim that the shown rationale is the model's actual internal reasoning. | A proposal arrives without source role or base revision, so the user cannot tell whether it is stale or from which agent. | Automated: proposal detail for a fixture candidate renders role, provider, base revision, rationale and note diff. | MG-455, MG-471, MG-475, MG-498 | partially present (baseline) | S310, S311; baseline `src/gui/composer_workbench.cpp` |
| G12 | Remember recent interactions | Over time | The workspace durably keeps the brief, plan, tasks, candidates, decisions and prompt history so work resumes days later without reconstructing the conversation. | No dependence on raw provider transcripts for restoration; transcripts stay opt-in. | After reopening, pending tasks and rejected candidates are gone, or the provider is contacted automatically on reopen. | Automated: kill-and-reopen fixture restores tasks, candidates and decisions and issues zero network requests until the user presses Resume. | MG-363, MG-370, MG-450, MG-546 | planned | S310, S311 |
| G13 | Learn from user behavior | Over time | Adaptation: preferences are learned only from explicit, inspectable signals (ratings, accept/reject history, saved settings) stored locally in the workspace and shown to the user. | No hidden profiling, telemetry or model training; no specialized neural model training (constitution). | Rejection history silently changes generation defaults without the user seeing why. | Automated: preference feedback round-trips in the workspace and the active preference set is listed in the UI; no network on save. | MG-504, MG-506 | planned | S310, S311 |
| G14 | Update and adapt cautiously | Over time | Plans, role assignments and provider settings change only by user action; autonomous work lands on a draft branch and is promoted explicitly; accepted main is never changed by an agent. | No silent re-planning of accepted sections. | An autonomous run overwrites accepted music or reorders the plan without approval. | Automated: autonomous-mode fixture leaves the main branch head unchanged until explicit promotion. | MG-369, MG-381, MG-388 | partially present (baseline) | S310, S311; baseline `include/midigenesis/orchestration/state.h` |
| G15 | Encourage granular feedback | Over time | Users can annotate, rate, accept, reject or request revision per candidate, per track and per bar region, not only for the whole song. | No mandatory feedback dialogs. | Feedback can only be given on the whole song, so a good bass line is discarded with a weak melody. | Automated: per-region revision request creates a task scoped to the selected tracks and bars. | MG-503, MG-504, MG-505 | planned | S310, S311 |
| G16 | Convey the consequences of user actions | Over time | Before an action with lasting effect the UI states what will change: approval shows the note diff and revision; consent shows the payload, destination and budget; promotion shows which branch changes. | No vague "Are you sure?" confirmations. | A user approves without seeing that the change also alters a muted track, or consents without seeing what data leaves the machine. | Automated: consent dialog fixture shows destination host, payload preview and budget; approval preview lists all changed tracks. | MG-385, MG-486, MG-487, MG-498 | partially present (baseline) | S310, S311; baseline `src/gui/consentdialog.cpp` |
| G17 | Provide global controls | Over time | Global settings for network mode (offline default), per-role provider, budgets, transcript retention and composition mode are in one place and apply to every entry point (GUI, CLI, MCP). | No per-panel hidden overrides of global policy. | One entry point bypasses the global offline setting and sends a request. | Automated: with offline mode set, every entry point (GUI action, CLI, MCP) refuses outbound requests (fault-injection race test). | MG-479, MG-482, MG-484, MG-566 | partially present (baseline) | S310, S311; baseline `src/gui/panels.cpp` |
| G18 | Notify users about changes | Over time | When providers, models, roles or the workspace schema change (e.g. migration, new role, provider model change), the user is told what changed and what it affects before the next request. | No automatic updates or downloads. | A provider model identifier changes between sessions and candidates are compared as if produced by the same model. | Automated: changing a role's provider profile between sessions surfaces a notice and records the change in provenance. | MG-352, MG-400, MG-483 | planned | S310, S311 |

Baseline evidence for "partially present" rows (paths verified to exist at this revision): role catalog and
session controls in `src/gui/composer_session.cpp` (G1, G8: Approve/Reject/Cancel with staged changes kept pending),
estimate and provider-usage handling in `src/ai/keys/budget.cpp` and `docs/guides/provider-operations.md` (G2, G16, G17:
consent, budgets, network mode), locks, staged proposals and revision checks in
`include/midigenesis/orchestration/state.h` (G9, G10, G14), offline workbench compare, revise and approve-as-one-undo
in `src/gui/composer_workbench.cpp` (G9, G11), consent before remote requests in `src/gui/consentdialog.cpp` (G10,
G16) and network-mode settings in `src/gui/panels.cpp` (G17). Each partially present row is still incomplete for
Round 3 (durable workspace, draft branches, one shared pipeline) and owned by the listed features.

## Trade-offs

- G13 against G16 and G14 (named in S310): learning from behaviour can make consequences opaque. Decision: only
  explicit, listed preferences; no implicit adaptation.
- G3 against G1/G18: avoiding interruption can hide important notices. Decision: notices go to the progress and
  notification area (MG-400) and the approval inbox, never a modal during an edit gesture; critical persistence
  failures are the exception and use a sticky banner.
- G7 against G16: fast invocation against explaining consequences. Decision: one-step invocation for offline native
  work; remote requests keep the consent step with payload preview.
- G9 against durability: inline correction must not create half-applied revisions. Decision: corrections happen on
  the candidate before approval; approval is one transaction.

## Limitations

- The guidelines are general AI-product guidance, validated on non-music products by practitioners largely from one
  company (S310 limitations); their fit to a symbolic composition workstation is our design hypothesis.
- S311 and S312 are living pages without visible update dates; titles may change.
- Owner features and tests are planning assignments; owning specs may split or merge them.
- G5, G6 and G13 required adaptation for an offline, single-user composition tool; the adaptations are our
  decisions, not the authors'.

## Evidence status

No statement in this note is observed MidiGenesis user evidence. Every requirement is a design hypothesis derived
from the cited sources and the approved Round 3 decisions; statuses describe code that exists, not how anyone
experiences it. Automated tests listed here will verify behaviour, not usability; owner walkthroughs are optional,
owner-only and reported separately from automated results.

<!-- note: MG-305 -->
# MG-305 Usability heuristics: review of the current studio

Round 3 research note. Access date for every source: 2026-11-30. Validate with
`mg_repo_check round3-research --feature MG-305` (CTest `research.round3_mg305`).

## Scope and non-goals

Scope: the main window (menus, actions, docks, status bar, close and recovery dialogs), the arrangement timeline and
piano roll, and the composer session and composer workbench docks, as implemented in `src/gui/` on main. Provider
configuration panels are considered only where they affect these journeys. A panel-by-panel inventory with real
screenshots belongs to MG-302; information architecture belongs to MG-309.

Non-goals: no code changes; no screenshots (none are claimed here); no usability test with participants (owner
decision); no claim that fixing these findings makes the studio usable for any particular person.

## Sources

| ID | Source | Verification | Used for |
|---|---|---|---|
| S313 | Nielsen, 10 Usability Heuristics for User Interface Design (NN/g) | official page | H1-H10 |
| S314 | Kaplan, 10 Usability Heuristics Applied to Complex Applications (NN/g, 2021) | official page | complex-application reading of H1-H10 |
| S315 | Kaplan, 8 Design Guidelines for Complex Applications (NN/g, 2020) | official page | C1-C8 |
| S316 | Nielsen, Severity Ratings for Usability Problems (NN/g) | official page | 0-4 scale, factors, reliability caveat |
| S317 | Moran and Gordon, How to Conduct a Heuristic Evaluation (NN/g, 2023) | official page | method and its limits |

Heuristic IDs: H1 visibility of system status; H2 match with the real world; H3 user control and freedom; H4
consistency and standards; H5 error prevention; H6 recognition rather than recall; H7 flexibility and efficiency;
H8 aesthetic and minimalist design; H9 recognize, diagnose and recover from errors; H10 help and documentation.
C1 learning by doing; C2 help adopt more efficient methods; C3 flexible pathways; C4 track actions and thought
processes; C5 coordinate tools and workspaces; C6 reduce clutter without reducing capability; C7 ease transitions
between primary and secondary information; C8 make important information salient.

## Method

One evaluator (this agent) inspected the source of the reviewed revision de63700 (src/gui unchanged at the commit
that adds this note) against H1-H10 (S313, read with S314) and C1-C8 (S315). Inspection mode: reading the Qt Widgets
code paths that build menus, docks, dialogs and editors and reasoning about their behaviour, including Qt default
behaviour where stated. No interactive session was run and no screenshot was taken. Every finding cites the file and
line that causes it and quotes identifiers that the checker verifies exist in those files. Reproduction steps are
derived from the code paths and are written so the owner can follow them in the running studio.

Severity follows the NN/g scale (S316): 1 cosmetic, 2 minor, 3 major, 4 catastrophe; frequency, impact and persistence
are stated per finding. NN/g recommends 3-5 independent evaluators (S317) and averaging about three raters (S316); with
one evaluator the ratings are less reliable and the owner may re-rate them. Contrast figures in F15 are computed from
the palette values in the code with the WCAG relative-luminance formula, assuming Qt blends the note colour with the
background in gamma-encoded sRGB; they are calculations, not measurements of a screen.

## Heuristic coverage

| ID | Heuristic | Findings | Assessment |
|---|---|---|---|
| H1 | Visibility of system status | F02, F03, F04, F13, F14, F15, F17 | Save state, edit refusals, active track and drag progress are weakly or not visible. |
| H2 | Match between system and real world | F12 | Provider settings live in a dock named after models; otherwise musical terms are used. |
| H3 | User control and freedom | F01, F06, F07, F09, F10 | Undo/redo exist, but recovery decline, closed docks and whole-song replacement limit control. |
| H4 | Consistency and standards | F06, F07, F12 | AI entry points differ in approval semantics; preferences saved but not reapplied. |
| H5 | Error prevention | F01, F10 | Destructive defaults without explanation (recovery decline, New). |
| H6 | Recognition rather than recall | F04, F09 | Active track and hidden docks must be remembered. |
| H7 | Flexibility and efficiency of use | F05 | Expert shortcuts exist for menus, but note creation/selection has no keyboard path. |
| H8 | Aesthetic and minimalist design | F08 | Fourteen docks compete in two tab groups. |
| H9 | Recognize, diagnose and recover from errors | F01, F02, F03, F16 | Some refusals are silent; engine messages are shown unchanged and transiently. |
| H10 | Help and documentation | F11 | Help menu offers only About. |
| C1 | Promote learning by doing | F01 | Safe trial is undermined when recovery can be discarded with one answer. |
| C2 | Help users adopt more efficient methods | F11 | No in-app shortcut reference or hints. |
| C3 | Provide flexible and fluid pathways | none | Wizard, docks and menus already offer several independent paths; no rigid linear flow found in scope. |
| C4 | Help users track actions and thought processes | F01 | Interrupted work depends on a journal that one dialog answer deletes; no visible history. |
| C5 | Coordinate transitions among tools and workspaces | F07 | Four AI surfaces with different apply rules. |
| C6 | Reduce clutter without reducing capability | F08 | Capabilities are all exposed at once instead of staged. |
| C7 | Ease transitions between primary and secondary information | F04 | Context tracks cannot be seen while editing one track. |
| C8 | Make important information visually salient | F08, F14, F15 | Lock state and low-velocity notes rely on weak colour differences. |

## Findings

| ID | Severity | Heuristics | Location | Evidence | Reproduction steps | Frequency, impact, persistence | Recommendation | Features |
|---|---|---|---|---|---|---|---|---|
| F01 | 3 | H3, H5, H9, C1, C4 | Startup recovery dialog titled Recover; MainWindow checkRecovery | `src/gui/mainwindow.cpp:196` `src/gui/mainwindow.cpp:367` `src/gui/mainwindow.cpp:370` `lookAtRecovery` `checkRecovery` `clearJournal` | 1. Edit a song and wait at least 60 s so the autosave timer writes the recovery journal. 2. End the process without closing (e.g. Task Manager). 3. Start the studio; the Recover question appears. 4. Answer No: the journal is cleared and the autosaved work cannot be recovered later. | Rare (after a crash) but high impact (loss of unsaved work); one-time per incident. | Never delete recovery data on decline; offer inspect, restore as new project or keep for later, and say what each choice does. | MG-346, MG-343 |
| F02 | 3 | H1, H9 | Main window title and autosave timer | `src/gui/mainwindow.cpp:185` `src/gui/mainwindow.cpp:190` `autosave` `dirty` `setWindowTitle` | 1. Edit any note. 2. The only save cue is an asterisk appended to the window title; no saved, saving or failed state is shown. 3. If autosave fails (e.g. journal folder not writable) the returned status is ignored by the timer lambda, so nothing is reported. | Frequent (every edit) and potentially high impact on failure; persistent. | Show a persistent saved/saving/failed indicator and make save failures sticky and actionable. | MG-342, MG-397, MG-350 |
| F03 | 3 | H1, H9 | Piano roll (objectName pianoRoll) edits | `src/gui/editors.cpp:89` `src/gui/editors.cpp:91` `src/gui/document.cpp:17` `applyEdit` `lastError_` | 1. In the Tracks dock tick Lock for a track and activate that track. 2. In the piano roll drag one of its notes or press Delete with it selected. 3. The engine refuses the edit; the note snaps back and no message explains why. | Frequent whenever locks are used; medium impact (confusion, repeated attempts); persistent. | Report refusals in place (status near the roll and an accessible alert) naming the lock or rule. | MG-421, MG-443, MG-537 |
| F04 | 3 | H1, H6, C7 | Piano roll painting and hit testing | `src/gui/editors.cpp:93` `src/gui/editors.cpp:101` `src/gui/editors.cpp:81` `paintEvent` `track_` | 1. Open a song with several tracks. 2. Activate one track in the Tracks dock. 3. The roll shows only that track's notes, with no track name, piano keys, pitch labels or bar numbers, so context and position must be remembered. | Constant; medium-high impact on orientation; persistent. | Layered roll with active track foreground, ghosted context tracks, track header, piano keys and bar ruler. | MG-411, MG-412, MG-416, MG-432 |
| F05 | 3 | H7 | Piano roll keyboard handling | `src/gui/editors.cpp:153` `src/gui/editors.cpp:154` `src/gui/editors.cpp:138` `keyPressEvent` `mouseDoubleClickEvent` `selected_` | 1. Tab to the piano roll so it has focus. 2. Press arrow keys: nothing happens because no note is selected and keys are passed on. 3. There is no key to select a note or create one; creation needs a double-click. | Constant for keyboard-only users; high impact (task impossible); persistent. | Keyboard note cursor, select next/previous note, insert at cursor, and an accessible note list equivalent. | MG-527, MG-530 |
| F06 | 3 | H3, H4 | View menu themes and layout persistence | `src/gui/mainwindow.cpp:322` `src/gui/mainwindow.cpp:331` `src/gui/mainwindow.cpp:690` `saveLayout` `restoreLayout` `closeEvent` | 1. Choose View > High contrast (or rearrange docks). 2. Close the studio; the layout and theme are written on close. 3. Start it again: the light theme and default layout return because nothing in src/gui calls the restore function. | Every launch for users who change theme; high impact for users needing contrast; persistent. | Restore saved layout, theme and reduced-motion preference at startup, with a reset option. | MG-404, MG-403 |
| F07 | 3 | H3, H4, C5 | Generate > Compose (actionCompose) versus Composer session and Composer workbench | `src/gui/mainwindow.cpp:236` `src/gui/mainwindow.cpp:395` `src/gui/composer_session.cpp:127` `src/gui/composer_workbench.cpp:123` `actionCompose` `loadSong` `sessionApprove` `wbApprove` | 1. Run Generate > Compose with model planning enabled. 2. When the job finishes the whole composition is replaced (undoable) without a proposal to review. 3. Run the Composer session or workbench: changes are staged and need Approve. | Frequent for AI users; medium-high impact (unexpected replacement, inconsistent mental model); persistent. | One approval pipeline for every AI entry point: results become candidates that the user previews and approves. | MG-447, MG-454, MG-482 |
| F08 | 2 | H8, C6, C8 | Dock layout in the main window | `src/gui/mainwindow.cpp:101` `src/gui/mainwindow.cpp:150` `src/gui/mainwindow.cpp:154` `tabifyDockWidget` `dockModels` `dockProviderStudio` | 1. Start the studio. 2. Count the right-hand tab group (Models, Library, MGL plan, Generators, Composer session, Provider studio, Composer workbench) and the bottom group (Quality, Variations, Jobs, Evaluation, Instrument preview). 3. Most capabilities are hidden behind tabs with equal weight. | Constant; medium impact on discoverability; persistent. | Task-oriented workspaces (Compose, Edit, Arrange, Analyze, History) with advanced panels behind progressive disclosure. | MG-393, MG-399 |
| F09 | 2 | H3, H6 | Closing docks; View menu | `src/gui/mainwindow.cpp:287` `src/gui/mainwindow.cpp:290` `actionInstrumentPreview` `actionComposerWorkbench` | 1. Close the Tracks dock with its title-bar close button. 2. Open the View menu: only Instrument preview and Composer workbench can be reopened there. 3. Other docks can be restored only through the framework's context menu on the menu or dock area, which is not advertised. | Occasional; medium impact (a panel seems lost); persistent until found. | List every panel in a View > Panels submenu and offer Reset layout. | MG-399 |
| F10 | 2 | H3, H5 | File > New (actionNew) | `src/gui/mainwindow.cpp:209` `src/gui/document.h:123` `actionNew` `detachPath` | 1. Open or edit a saved project. 2. Choose File > New: the song is replaced immediately with no unsaved-changes question. 3. Undo brings the notes back but the project path has been detached, so the next Save asks for a new file. | Occasional; medium impact; one-time per incident. | Ask before discarding unsaved work, or open the new song as a separate workspace or branch. | MG-342, MG-380 |
| F11 | 2 | H10, C2 | Help menu | `src/gui/mainwindow.cpp:295` `actionAbout` | 1. Open the Help menu. 2. Only About is available; there is no shortcut reference, guide link or context help. | Occasional; medium impact for new users; persistent. | Add a shortcut reference, a local guide entry and short in-context help. | MG-538, MG-573 |
| F12 | 2 | H2, H4 | Provider configuration split between docks | `src/gui/mainwindow.cpp:101` `src/gui/mainwindow.cpp:154` `dockModels` `dockProviderStudio` `providerSettings` | 1. Look for where to choose Claude or a local model: the provider choice is read from the Models dock. 2. A separate Provider studio dock also concerns providers. 3. The user must learn which of the two controls what. | Occasional; low-medium impact; persistent. | One provider settings surface with per-role routing, named in the user's terms. | MG-479, MG-483 |
| F13 | 2 | H1 | Piano roll drag feedback | `src/gui/editors.cpp:120` `mouseMoveEvent` | 1. Press on a note in the piano roll and drag. 2. The note does not follow the pointer; the result appears only on release. | Frequent; low-medium impact (imprecise placement); persistent. | Live drag preview with snapped position readout; commit once on release. | MG-421 |
| F14 | 2 | H1, C8 | Locked-note rendering | `src/gui/editors.cpp:104` `locked` `palette().mid()` | 1. Lock one note or a track. 2. In the roll the locked notes differ from editable notes only by colour (mid versus highlight); there is no icon, outline or pattern. | Frequent when locks are used; medium impact for low-vision and colour-blind users; persistent. | Add a noncolour cue (lock glyph, hatch or outline) and expose lock state to assistive technology. | MG-532 |
| F15 | 2 | H1, C8 | Dark theme note contrast | `src/gui/mainwindow.cpp:343` `src/gui/mainwindow.cpp:345` `src/gui/editors.cpp:105` `setAlpha` `Highlight` | 1. Choose View > Dark theme. 2. Notes are drawn in the highlight colour with opacity 80+velocity over the dark base. 3. By calculation a velocity-96 note is about 2.68:1 against the base and a velocity-1 note about 1.51:1, below the 3:1 target for graphics. | Constant in dark theme; medium impact; persistent. | Keep note fill contrast at or above 3:1 at every velocity and show velocity by a separate cue. | MG-410, MG-533 |
| F16 | 1 | H9 | Status bar error text | `src/gui/mainwindow.cpp:252` `src/gui/mainwindow.cpp:662` `select a bar range in the timeline first` `st.error().message` | 1. Choose Generate > Regenerate selection without a timeline bar range. 2. The status bar shows the guard text (here a helpful one: select a bar range in the timeline first), but refusals from the regeneration engine itself are passed through unchanged, and every message disappears with the next one. | Occasional; low impact; transient. | Map engine error codes to user-facing text with a next step, and keep a viewable message history. | MG-313 |
| F17 | 1 | H1 | Compose job progress | `src/gui/mainwindow.cpp:385` `src/gui/mainwindow.cpp:477` `progress->store(5)` `progress->store(40)` | 1. Start Generate > Compose with model planning. 2. The Jobs dock shows fixed stage values (5, 40, 100) as percentages that do not reflect remaining work. | Frequent for compose jobs; low impact; transient. | Show named task states (queued, running, waiting review) instead of synthetic percentages. | MG-400, MG-469 |

## Positive observations

- Undo and Redo use the platform standard shortcuts (`actionUndo`, `actionRedo` in `src/gui/mainwindow.cpp`) and document edits are single undo steps.
- The composer session explains cancellation clearly: staged changes remain pending until approved or rejected (`src/gui/composer_session.cpp`).
- The workbench applies an approval as one undo step and says so in its status (`src/gui/composer_workbench.cpp`).
- Widgets carry accessible names and the piano roll has an accessible description of its mouse and key gestures (`src/gui/editors.cpp`).
- Network use is opt-in with a consent step before any provider request (`src/gui/consentdialog.cpp`).

## Limitations

- One evaluator, source inspection only; NN/g recommends 3-5 evaluators, so problems are likely missed and severities
  are single-rater judgements (S316, S317).
- Reproduction steps are derived from code paths and were not executed in a running studio in this pass.
- Heuristic violations are probable issues, not proven difficulties (S317).
- Panels outside the stated scope (library, generators, evaluation, extensions) were not reviewed in depth.

## Evidence status

No statement in this note is observed MidiGenesis user evidence. Findings are inspection results tied to source
lines; contrast values are calculations from code constants. Confirmation belongs to automated task tests
(MG-552..MG-557) and an optional owner walkthrough (MG-569), reported separately.

<!-- note: MG-306 -->
# MG-306 DAW editing research: multi-track note editing conventions

Round 3 research note. Access date for every source: 2026-11-30. Validate with
`mg_repo_check round3-research --feature MG-306` (CTest `research.round3_mg306`).

## Scope and non-goals

Scope: how established DAWs document editing notes of several tracks/clips/parts in one note editor (active or target
layer, context display, edit scope, switching, locks, insertion target, view history versus undo, audition) and how
they document project alternatives and backups, to inform the layered piano roll (MG-407..MG-431) and persistent
versions (MG-377..MG-391).

Non-goals: no claim about which DAW is easier to use; no copying of any vendor asset, text or behaviour detail beyond
naming documented concepts; no implementation in this feature.

## Sources

| ID | DAW | Document | Verification | Exact section |
|---|---|---|---|---|
| S320 | Ableton Live 12 | Reference Manual chapter 10 Editing MIDI | official page (first ~100k of ~158k characters) | 10.8 Multi-Clip Editing, 10.8.1 Focus Mode, 10.4.2 Previewing Notes |
| S321 | Cubase Pro 16 | Operation Manual, Handling Several MIDI Parts | official page (one block not read) | Multiple Part Controls: Show Part Borders, Part Editing Mode, Activate Part for Editing |
| S322 | Logic Pro | User Guide (Logic Pro for Mac 13.0), Use project alternatives and backups | official page (read by the lead in a browser on 2026-11-30; automated fetches returned navigation only) | Use project alternatives and backups |
| S323 | Bitwig Studio | User Guide chapter 11, Layered Editing Mode | official page (guide predates 6.0) | Detail Editor Panel, Layered Editing Mode |
| S324 | Bitwig Studio | 6.0 Release Notes | official page | Detail Editor: layer headers, edit only selected layers, layer list, editor history |
| S325 | FL Studio | Online Manual, Piano roll | official page (no version stated) | Ghost notes, ghost channels, editable ghosts |

## Method

The pages above were fetched read-only on 2026-11-30 and paraphrased. Each convention cell restates what the page
documents; where the pages read do not describe a behaviour the cell says "not documented in pages read" instead of
guessing. Vendor manuals describe intended behaviour, not usability evidence. Third-party forum material was not
used for any decision. The MidiGenesis decision column is our design proposal, aligned with the approved Round 3
layered piano roll description (AutoCreator section 4).

## Convention comparison

| Convention | Ableton Live 12 | Cubase Pro 16 | Bitwig Studio | FL Studio | Logic Pro | MidiGenesis decision | Sources | Features |
|---|---|---|---|---|---|---|---|---|
| Active or target layer | One active clip among up to eight shown; clicking its notes or loop bar makes it active | One active part among the opened parts | One target layer receives new or pasted notes; backed in clip colour (6.0) | The current channel is edited; others appear as ghosts | not documented in pages read (S322 covers alternatives and backups only) | One active track, shown in front with header label, outline and colour; identity follows stable track ID | S320, S321, S323, S324, S325 | MG-409, MG-411, MG-413 |
| Context display | Inactive clips' notes greyed when Focus Mode is on | Other parts greyed when part borders are shown | Non-target headers dimmed; locked layers heavily dimmed | Same-pattern channels solid; overlapping patterns as outlines | not documented in pages read (S322 covers alternatives and backups only) | Ghost layers drawn dimmed with a noncolour cue (outline or hatch), per-track show/hide independent of mute and solo | S320, S321, S323, S325 | MG-412, MG-532 |
| Edit scope control | Focus Mode toggle (button or N, hold N for one edit) | Part Editing Mode: active part or all parts on the active track | Edit only selected layers filter (6.0); otherwise all unlocked visible layers editable | Editable ghosts option, off by default | not documented in pages read (S322 covers alternatives and backups only) | Default edits active track only; explicit multitrack edit mode with visible indicator and temporary hold modifier | S320, S321, S324, S325 | MG-413, MG-414 |
| Switching the active layer | Click a clip's notes or loop bar; no dedicated key found in pages read | Choose a part from a searchable pop-up grouped by track | Click a dimmed header, edit notes in another clip, or use the layer list | Double-right-click a solid ghost note | not documented in pages read (S322 covers alternatives and backups only) | Click track header or use keyboard next/previous track and a searchable track chooser; clicking a ghost note never silently switches | S320, S321, S324, S325 | MG-413, MG-527 |
| Locks | not documented in pages read | not documented in pages read | Per-layer lock: visible but not selectable or editable | not documented in pages read | not documented in pages read (S322 covers alternatives and backups only) | Track, region and note locks shown with lock glyph plus dimming; hit testing skips locked notes and explains refusals | S323 | MG-443, MG-532 |
| Insertion target for new notes | Active clip | Active part | Target layer, separate from editability | Current channel | not documented in pages read (S322 covers alternatives and backups only) | New notes go to the active track only, even in multitrack edit mode | S320, S321, S323, S325 | MG-420 |
| View history versus undo | not documented in pages read | not documented in pages read | Editor remembers last ten view states with back and forward, separate from edits (6.0) | not documented in pages read | not documented in pages read (S322 covers alternatives and backups only) | View and active-track changes are not score revisions; optional view back/forward separate from persistent undo | S324 | MG-379, MG-404 |
| Audition while editing | Preview switch plays a note when clicked, added or moved | not documented in pages read | not documented in pages read | not documented in pages read | not documented in pages read (S322 covers alternatives and backups only) | Optional note audition on click and edit, off by default, honouring the selected instrument preview | S320 | MG-520 |
| Shared or linked copies | not documented in pages read | Editing a shared copy changes every copy | not documented in pages read | not documented in pages read | not documented in pages read (S322 covers alternatives and backups only) | No linked copies in Round 3; duplicates are independent with provenance to their source | S321 | MG-422 |
| Project alternatives and backups | not documented in pages read | not documented in pages read | not documented in pages read | not documented in pages read | Named alternatives saved inside the project and sharing its assets; main alternative cannot be removed; up to ten backups per alternative, newest first, revert with confirmation (S322) | Named versions and branches share the content store; bounded automatic backups per branch listed newest first; restore asks for confirmation and creates a new revision; main line never removed; original never overwritten | S322 | MG-380, MG-381, MG-386 |

## Alternatives

| ID | Option | Description | Benefits | Costs | Decision |
|---|---|---|---|---|---|
| A1 | Active-track-only editing by default | Hit testing and edits limited to the active track; others are context | Prevents accidental edits to context tracks; matches documented focus/active-part defaults | Extra step to edit across tracks | adopt |
| A2 | All visible layers editable | Bitwig-style editing of every unlocked visible layer | Fast cross-track edits | Higher risk of accidental changes, harder accessibility semantics | adopt as option |
| A3 | Separate insertion target from editability | Target layer receives new notes while several layers stay editable | Precise control for experienced users | Two concepts to learn and display | defer |
| A4 | Editable ghosts | Ghost notes editable without switching | Fewer mode switches | Conflicts with read-only ghost layers in the AutoCreator | reject |
| A5 | Colour-only distinction of active and context layers | Rely on colour saturation alone | Visually simple | Fails noncolour-cue requirement (WCAG 1.4.1 via MG-308) | reject |
| A6 | View changes as undo steps | Record active-track and scroll changes in undo | One history | Pollutes undo; contradicts one gesture one edit | reject |

## Assets and copying

No vendor screenshots, icons, artwork, manual text or code are reproduced in this note. DAW and feature names are used
only to identify the documented concepts; all descriptions are paraphrased. MidiGenesis visuals and code are original.

## Limitations

- Manuals document intent, not effectiveness; none of these sources is usability evidence.
- Not every part of the Ableton and Cubase pages was read; undocumented cells may hide behaviour described elsewhere.
- Logic Pro (S322) was read by the lead in a browser, not by an automated fetch, and only the alternatives and
  backups article was read; Logic note-editor conventions remain undocumented here.
- Bitwig guide and 6.0 release notes describe different versions; both are recorded as such.
- REAPER, Studio One and others were not reviewed in this pass.

## Evidence status

No statement in this note is observed MidiGenesis user evidence. Conventions are taken from vendor documentation and
decisions are design hypotheses to be verified by the owning features' automated tests (hit testing, scope, locks,
undo) and an optional owner walkthrough.

<!-- note: MG-307 -->
# MG-307 Music co-creation research: musician agency, iterative generation and audition

Round 3 research note. Access date for every source: 2026-11-30. Validate with
`mg_repo_check round3-research --feature MG-307` (CTest `research.round3_mg307`).

## Scope and non-goals

Scope: primary empirical studies of people making music with generative AI, read for what they report about agency
and control, iterative generation and curation, audition and comparison, and ownership; each finding is turned into
a MidiGenesis design implication owned by Round 3 features (AI composer workspace MG-447..MG-466, candidate
comparison and audition MG-497..MG-511, provenance MG-467..MG-481).

Non-goals: no systematic literature review; no claim that these results transfer to MidiGenesis users; no
participant study of our own (owner decision); no artist imitation or copying of example songs in any "by example"
implication.

## Sources

| ID | Study | Venue | Verification |
|---|---|---|---|
| S326 | Huang, Koops, Newton-Rex, Dinculescu, Cai: AI Song Contest: Human-AI Co-Creation in Songwriting | ISMIR 2020 | full text (arXiv/ar5iv) |
| S327 | Louie, Coenen, Huang, Terry, Cai: Novice-AI Music Co-Creation via AI-Steering Tools for Deep Generative Models | CHI 2020 | abstract |
| S328 | Suh, Youngblom, Terry, Cai: AI as Social Glue | CHI 2021 | abstract |
| S329 | Frid, Gomes, Jin: Music Creation by Example | CHI 2020 | abstract |
| S330 | Newman, Morris, Lee: Human-AI Music Creation (perceptions and experiences of music creators) | ISMIR 2023 | abstract |
| S331 | Bougueng Tchemeube, Ens, Plut, Pasquier, Safi, Grabit, Rolland: Evaluating Human-AI Interaction for MMM-C | IJCAI 2023 | full text (arXiv HTML) |
| S332 | Louie, Engel, Huang: Expressive Communication | IUI 2022 | full text (arXiv preprint; published version not read) |

## Method

Each study was verified on 2026-11-30 through the DOI record (Crossref or OpenAlex abstract), the publisher or
proceedings page, and an open full text where one was readable as text (arXiv, ar5iv). ACM full texts and the
Zenodo PDF were not readable, so four studies are summarized at abstract level and their rows claim nothing beyond
the abstract. All content is paraphrased. Primary means the paper reports its own study data; surveys and position
papers were excluded. Details seen only in search-engine snippets are labelled unverified.

## Studies

| Source | Study | Method | Sample | Verification | Key findings | Limits | Design implications | Features |
|---|---|---|---|---|---|---|---|---|
| S326 | AI Song Contest 2020 | Post-contest survey of teams with inductive thematic analysis | 13 teams, 61 participants (team size 2-15, median 4) | full text | Teams split songs into parts handled by separate models and recombined them; they generated many samples, discarded most and edited the rest; steering was hard, so they used workarounds such as fine-tuning and priming | One self-selected contest, technically skilled teams, self-report, 2020-era models, no measured outcomes | Generate per track and section with recombination; support bulk candidates with fast audition and ranking; allow editing candidates before acceptance | MG-457, MG-497, MG-500, MG-456 |
| S327 | Cococo steering tools for novices | Needfinding study, then a summative user study of steering tools against a baseline | Summative N=21 (abstract); needfinding sample not stated in verified text | abstract | Novices were overwhelmed by output volume and frustrated by non-determinism; voice restriction, example-based and semantic sliders and multiple alternatives raised trust, control, comprehension, ownership and self-efficacy | Abstract level only; study design details unverified; novices; one chorale-style model | Scoped generation by track, voice and bar; a bounded, seeded set of alternatives side by side; semantic adjustment controls | MG-453, MG-457, MG-443 |
| S328 | AI as social glue | Qualitative lab study of pairs composing a short phrase with and without AI | 30 participants in 15 pairs (abstract) | abstract | AI helped set common ground, acted as a safety net that encouraged risk-taking, helped groups move past stalls and shifted collaborators' roles; it could also impede or alter social creativity | Abstract level; pairs only; short lab task; participant backgrounds unverified | Treat AI output as discardable drafts: draft branches, retained rejected candidates and approval before changes to accepted music | MG-369, MG-509, MG-454 |
| S329 | Music creation by example | Iterative design with studies at several design stages | 104 video creators across studies (abstract); per-study breakdown unverified | abstract | An example-driven regenerate-and-mix interface suited creators without audio-editing skills and gave insight into mixed-initiative creative interfaces | Abstract level; population is video creators needing background music, not composers | Let users condition on their own material (an existing section of the current song) and regenerate components partially; never imitate artists or copied songs | MG-453, MG-505 |
| S330 | Perceptions of music creators | Exploratory case studies with thematic analysis | not stated in verified text (six cases appears only in search snippets, unverified) | abstract | Reactions to AI music tools are polarized; the authors identify opportunities and challenges from creators' perspective and argue for a middle path of productive and ethical collaboration | Abstract level; small qualitative sample; roles and interview basis unverified | Let musicians choose per role and task what to delegate; show provenance on every AI contribution | MG-479, MG-471, MG-475 |
| S331 | MMM-C evaluation in a DAW | Mixed-methods field study over 4-5 weeks with SUS, adapted CSI, TAM and open questions | 18 composers (8 hobbyist, 10 professional) completed at least one task; CSI answered by 13 | full text | Usability was rated acceptable but ease of control was low while desire for more control was high; repeated regeneration, non-determinism and surprise were recurring themes; participants felt they kept authorship | Minimal one-parameter interface; single recruitment pool of vendor beta testers; modified CSI; inconclusive acceptance results; one DAW | Expose musically meaningful constraints (range, density, rhythm, harmony, tracks, bars) instead of one creativity knob; keep a persistent candidate history so re-rolls are cheap | MG-457, MG-363, MG-497 |
| S332 | Expressive communication | Within-subjects composer study (think-aloud, questionnaires, interviews) plus crowdsourced pairwise listener study | 26 composers (largely non-musicians); 20 crowd listeners rating 51 pairs | full text | Chunk-wise steering gave composers more ownership, control and efficacy than picking from random samples, and listeners judged steered pieces better at conveying the target; a stronger model helped independently | Mostly non-musicians; short solo piano; picture-card goals; preprint read, published text may differ | Section-by-section generation with choice and continuation; blind A/B audition kept separate from symbolic metrics | MG-375, MG-500, MG-502 |

## Synthesis

| Theme | Studies | Decision | Features |
|---|---|---|---|
| Agency and control through scoped steering | S327, S331, S332, S326 | Every AI request carries an explicit scope (tracks, bars, roles) and musical constraints; locks always apply; no single opaque creativity control | MG-453, MG-457, MG-443 |
| Iterative generation and curation | S326, S331, S327 | Generation produces a bounded, seeded set of candidates stored durably; re-generation is cheap and history is kept | MG-363, MG-457, MG-497 |
| Audition and comparison | S332, S326, S331 | Fast A/B audition of candidates, optionally blind, with symbolic metrics shown separately from listening | MG-500, MG-502, MG-501 |
| Ownership, delegation and provenance | S330, S328, S331 | Users choose what to delegate per role; every change shows its source; AI output stays a draft until approved | MG-471, MG-479, MG-454 |
| Editing rather than accept-or-reject | S326, S329, S332 | Candidates can be edited, partially accepted or used as the basis for a revision request | MG-456, MG-505, MG-508 |

## Limitations

- Seven studies, not a systematic review; four were verified at abstract level only.
- Populations differ from MidiGenesis's intended users (contest teams, novices, pairs, video creators, beta-testing
  composers, non-musicians); transfer is a hypothesis.
- Models in these studies are neural generators; MidiGenesis uses native algorithms and general-purpose language
  model providers, so results about model quality do not transfer.
- Search-snippet details are labelled unverified and are not used for decisions.

## Evidence status

No statement in this note is observed MidiGenesis user evidence. The findings come from other teams' studies of
other tools and people; the implications are design hypotheses that Round 3 features will test with automated
checks and an optional owner walkthrough, reported separately.

<!-- note: MG-308 -->
# MG-308 Accessibility research: native desktop checklist for Qt Widgets on Windows

Round 3 research note. Access date for every source: 2026-11-30. Validate with
`mg_repo_check round3-research --feature MG-308` (CTest `research.round3_mg308`).

## Scope and non-goals

Scope: keyboard operation, focus, contrast, colour redundancy, screen-reader exposure, status announcements, target
size, motion and Windows high contrast for MidiGenesis Studio 2.0 (Qt 6 Widgets, Windows x64), with special attention
to the custom-painted piano roll and timeline. The checklist gives measurable design targets and the Qt mechanism and
test for each; owning features are MG-527..MG-541 plus the UI features that must comply.

Non-goals: no claim of WCAG conformance; no code change in this feature; no Narrator, Accessibility Insights or
contrast-theme review was performed here (those are manual checks for MG-540); no participant study.

## Sources

| ID | Source | Verification | Used for |
|---|---|---|---|
| S335 | W3C WCAG 2.2 Recommendation (12 December 2024) | full text | success criteria, thresholds, luminance and contrast formulas |
| S336 | W3C WCAG2ICT Group Note (11 December 2025) | official page (text for 1.4.3 and 2.4.13 not read) | applying WCAG to non-web software; CSS pixel to platform unit |
| S337 | Qt 6 Accessibility for QWidget Applications | official page | QAccessibleInterface, child elements, events, factories |
| S338 | Qt 6 Accessibility overview | official page | system palette and fonts, keyboard, no colour-only cues |
| S339 | Qt 6 QStyleHints and QAccessibilityHints | official page | colour scheme, contrast and motion preferences (Qt 6.10/6.12) |
| S340 | Microsoft UI Automation Overview | official page | providers, Name, ControlType, control patterns, events |
| S341 | Microsoft Complete guide to Narrator (Appendix B, scan mode) | official page | Narrator commands for the manual smoke script |
| S342 | Microsoft High contrast parameter (SPI_GETHIGHCONTRAST) | official page | detecting high contrast and using system colour pairs |
| S343 | Microsoft Contrast themes | official page | four built-in themes, system colour pairs, testing guidance |
| S344 | Accessibility Insights for Windows overview | official page | manual inspection and automated FastPass rule checks |

## Method

WCAG 2.2 success criteria (S335) were read through WCAG2ICT (S336): "web page" is read as the software program, and
CSS pixels are mapped to Windows effective (device-independent) pixels at 100% scaling, scaling with the display
factor. Each relevant criterion and platform requirement was turned into a measurable criterion and mapped to the Qt
mechanism (S337-S339) and the Windows interfaces (S340-S343). Tests marked `Automated:` are to be implemented by the
owning feature as Qt tests; tests marked `Manual:` need a person with Narrator, Accessibility Insights (S344) or the
Windows contrast themes and are never counted as automated passes.

Contrast formula (S335 glossary): each 8-bit channel c is scaled to c/255 and linearized as c/12.92 when at most
0.04045, else ((c+0.055)/1.055)^2.4; relative luminance L = 0.2126 R + 0.7152 G + 0.0722 B; contrast ratio =
(L1 + 0.05)/(L2 + 0.05) with L1 the lighter colour. Targets: 4.5:1 for normal text, 3:1 for large text (18 pt, or 14
pt bold) and for UI component and graphic boundaries (1.4.11). The contrast table recomputes these from the colour
constants in the current code. Semi-transparent note fills are computed as integer-rounded linear blends of the 8-bit
sRGB channels (opacity = (80 + velocity)/255, as set in the piano roll), which assumes gamma-space compositing as in
Qt's default raster painting; values are calculations, not screen measurements. The light theme uses the platform
style palette rather than code constants, so its pairs are not computed here and belong to the runtime contrast
validation of MG-533.

## Desktop checklist

| ID | Requirement | Reference | Measurable criterion | Qt mapping | Test | Features |
|---|---|---|---|---|---|---|
| A11Y-01 | Every icon-only control and image has a text alternative | WCAG 1.1.1; S337 | 100% of icon-only buttons and actions have a non-empty accessible Name | setAccessibleName on widgets, QAction text or tooltip for icon actions | Automated: walk all widgets and actions of the main window and assert a non-empty Name for each icon-only control | MG-529 |
| A11Y-02 | Structure shown visually (track lists, tables, sections) is exposed programmatically | WCAG 1.3.1; S336; S340 | Track list, note list and proposal tables expose table or list roles with row and column count equal to the visible data | Standard item views (QTableView, QListView) instead of painted lists; header labels set | Automated: compare accessible row count with the model row count for fixture projects | MG-529, MG-531 |
| A11Y-03 | Colour is never the only cue for track identity, active/ghost layer, lock, selection or proposal state | WCAG 1.4.1; S338 | Each of the 5 states has at least 1 noncolour cue (text label, glyph, outline or pattern) | Painted cues in the roll and timeline; state words in accessible names | Automated: render each state to an image in grayscale and assert the states remain pairwise distinguishable; enumerate states with cues | MG-532, MG-412 |
| A11Y-04 | Text contrast meets the minimum | WCAG 1.4.3; S335 | Text against its background at least 4.5:1, large text at least 3:1, for every theme token pair | Theme tokens applied through QPalette; no literal colours in paint code | Automated: compute ratios for all token pairs of every built-in theme | MG-533, MG-403 |
| A11Y-05 | UI component boundaries, focus indicators and note graphics meet non-text contrast | WCAG 1.4.11; S335 | Note fill, outline or edge against roll background at least 3:1 at every velocity; control borders at least 3:1 | Velocity shown by a separate cue (bar or label) rather than fill opacity alone | Automated: compute fill or outline contrast for velocities 1-127 in every theme | MG-533, MG-410 |
| A11Y-06 | Everything works from the keyboard, including note creation, selection, move, resize, velocity and track switching | WCAG 2.1.1; S336 | Each of the 7 piano-roll operations has a documented key binding and succeeds in a keyboard-only test | Focus policy StrongFocus; key handling for a note cursor; QAction shortcuts | Automated: keyboard-only fixture script creates, selects, moves, resizes and deletes a note and switches track | MG-527, MG-530 |
| A11Y-07 | Focus can always leave every widget | WCAG 2.1.2 | From every focusable widget, Tab or Shift+Tab or Esc moves focus out within 1 key press (documented exceptions only) | Canvases must not swallow Tab; QWidget::focusNextPrevChild honoured | Automated: tab-cycle test asserts no focus trap across the main window | MG-528 |
| A11Y-08 | Single-character shortcuts can be turned off or remapped or are scoped to the focused widget | WCAG 2.1.4 | All printable-key shortcuts (e.g. Space for play, N for focus mode) are either focus-scoped or remappable in the keyboard action map | Qt::WidgetWithChildrenShortcut context or user-editable key map | Automated: list shortcuts without modifiers and assert scope or remap entry | MG-527, MG-538 |
| A11Y-09 | Moving or auto-updating content (playhead follow, meters, progress) can be paused, stopped or hidden | WCAG 2.2.2; S339 | Every animation or auto-scroll longer than 5 seconds has a pause or off control; reduced motion stops non-essential animation | Reduced-motion setting from QAccessibilityHints motionPreference (Qt 6.12+) or the existing user toggle | Automated: with reduced motion on, assert follow-scroll and animated transitions are disabled | MG-536, MG-428 |
| A11Y-10 | Focus order follows the visual and task order | WCAG 2.4.3 | Tab order of the main window matches the documented order (header, track list, roll, inspector, inbox) with 0 out-of-order stops | QWidget::setTabOrder per workspace layout | Automated: record the Tab sequence and compare with the documented order | MG-528 |
| A11Y-11 | Keyboard focus is always visible | WCAG 2.4.7; S335 | Focused control and focused note show an indicator whose changed pixels contrast at least 3:1 with the unfocused state and are at least 2 px thick (2.4.13 stretch) | Focus frame from style; painted focus outline in canvases | Automated: render focused vs unfocused widget and compute indicator contrast and thickness | MG-528, MG-533 |
| A11Y-12 | Focused element is not hidden by docks, overlays or popups | WCAG 2.4.11 | Focused widget rectangle is at least partly visible (intersection area greater than 0) after each focus move | Ensure-visible scrolling in roll and lists; overlays never cover the focus target | Automated: after each Tab, assert the focus widget's visible region is not empty | MG-528, MG-402 |
| A11Y-13 | Dragging actions have a single-pointer or keyboard alternative | WCAG 2.5.7 | Note move, note resize, region selection and dock rearrangement each have a non-drag alternative (inspector fields, key commands or menu) | Inspector spin boxes for start, length and pitch; key commands | Automated: perform each operation without drag events in a fixture | MG-421, MG-419, MG-399 |
| A11Y-14 | Pointer targets are large enough | WCAG 2.5.8; S336 | Interactive controls at least 24 x 24 effective pixels at 100% scaling, or spaced so a 24 px circle does not overlap another target; notes smaller than that have an equivalent in the note list | Minimum sizes in the design system; note list equivalent for small notes | Automated: enumerate visible controls and check size or spacing at 100% scaling | MG-534, MG-312 |
| A11Y-15 | Input errors are identified in text | WCAG 3.3.1 | Every refused edit or invalid field shows a text message naming the item and the reason within 1 interaction | Status text near the editor plus accessible alert; never silent refusal | Automated: a locked-note edit attempt produces a text message and an announcement event | MG-537, MG-313 |
| A11Y-16 | Custom-painted canvases expose name, role, value and children | WCAG 4.1.2; S337; S340 | Piano roll exposes 1 child element per visible note with role, Name containing pitch, bar and beat, length, velocity, track and lock state; ControlType visible in UIA | QAccessibleInterface for the roll with child interfaces, installed via QAccessible::installFactory; value and selection events after commits | Automated: query the roll's accessible interface and compare child count and names with the fixture notes | MG-530, MG-531 |
| A11Y-17 | Status messages are announced without moving focus | WCAG 4.1.3; S336 | Save state, task completion and refusal messages raise an accessibility announcement event while focus stays put (0 focus changes) | Status label with accessible role plus announcement or value-change events | Automated: trigger a status change and assert an event is emitted and focus is unchanged | MG-537, MG-400 |
| A11Y-18 | Windows high contrast is honoured | S342; S343 | When the system high-contrast flag is on, 100% of painted colours come from system pairs (WindowText on Window, HighlightText on Highlight); track identity remains visible through labels and patterns | Detect via QAccessibilityHints contrastPreference (Qt 6.10+) or SPI_GETHIGHCONTRAST in GUI code (never mg_core); react to palette change events | Automated: simulate the high-contrast flag and assert palette-derived paint colours; Manual: run all 4 Windows contrast themes | MG-533, MG-403 |
| A11Y-19 | Text scales with the platform | WCAG 1.4.4; S336 | At 200% Windows text scaling, no text is clipped in the main window, dialogs and inspector (0 clipped labels) | Layouts with size policies; no fixed pixel heights for text | Manual: set Windows text size to 200% and review each workspace | MG-535 |
| A11Y-20 | Reduced motion is respected | WCAG 2.3.3; S339 | With the reduced-motion setting on, 0 non-essential animations run (menu, dock, scroll easing) | QApplication effects disabled; motionPreference or the existing user toggle | Automated: assert animation flags are off when reduced motion is set | MG-536 |
| A11Y-21 | Screen-reader smoke test of the main journey | S341; S340 | With Narrator on (Windows logo + Ctrl + Enter), the window title, focused track, focused note and a status message are read; Narrator + Tab reads the current item | Accessible names, roles and events from A11Y-01, A11Y-16, A11Y-17 | Manual: Narrator script on a fixture project; results recorded as manual evidence | MG-540 |
| A11Y-22 | UI Automation tree is complete and named | S340; S344 | Accessibility Insights FastPass reports 0 failures for name, role and keyboard rules on the main window | Qt UI Automation bridge with the interfaces above | Manual: FastPass and Live Inspect runs recorded with tool version | MG-540 |
| A11Y-23 | Changes of context only on explicit action | WCAG 3.2.1 | Moving focus never opens a dialog, switches workspace or starts playback (0 context changes on focus) | No side effects in focusInEvent handlers | Automated: tab through all widgets and assert no dialog or workspace change | MG-528 |

## Contrast measurements

| ID | Context | Foreground | Background | Ratio | Target | Result | Colour source |
|---|---|---|---|---|---|---|---|
| C01 | Dark theme window text | #FFFFFF | #252526 | 15.31:1 | 4.5:1 | meets | `specs/533-mg-533-contrast-validation/research.md:30` `QPalette::WindowText` |
| C02 | Dark theme editor text | #FFFFFF | #1E1E1E | 16.67:1 | 4.5:1 | meets | `specs/533-mg-533-contrast-validation/research.md:31` `QPalette::Text` |
| C03 | Dark theme button text | #FFFFFF | #353535 | 12.27:1 | 4.5:1 | meets | `specs/533-mg-533-contrast-validation/research.md:32` `QPalette::ButtonText` |
| C04 | Dark theme highlighted text | #000000 | #2A82DA | 5.30:1 | 4.5:1 | meets | `specs/533-mg-533-contrast-validation/research.md:33` `QPalette::HighlightedText` |
| C05 | High-contrast theme editor text | #FFFF00 | #000000 | 19.56:1 | 4.5:1 | meets | `specs/533-mg-533-contrast-validation/research.md:36` `Qt::yellow` |
| C06 | High-contrast theme window text | #FFFFFF | #000000 | 21.00:1 | 4.5:1 | meets | `specs/533-mg-533-contrast-validation/research.md:35` `QPalette::WindowText` |
| C07 | High-contrast theme highlighted text | #000000 | #00FFFF | 16.75:1 | 4.5:1 | meets | `specs/533-mg-533-contrast-validation/research.md:38` `Qt::cyan` |
| C08 | Dark theme note fill, velocity 1, on roll base | #223E5A | #1E1E1E | 1.51:1 | 3:1 | below | `src/gui/editors.cpp:104` `src/gui/editors.cpp:105` `src/gui/mainwindow.cpp:345` `setAlpha` |
| C09 | Dark theme note fill, velocity 96, on roll base | #2663A0 | #1E1E1E | 2.68:1 | 3:1 | below | `src/gui/editors.cpp:105` `src/gui/mainwindow.cpp:343` `setAlpha` |
| C10 | Dark theme note fill, velocity 127, on roll base | #286FB7 | #1E1E1E | 3.21:1 | 3:1 | meets | `src/gui/editors.cpp:105` `src/gui/mainwindow.cpp:345` `setAlpha` |
| C11 | High-contrast theme note fill, velocity 1 | #005151 | #000000 | 2.30:1 | 3:1 | below | `src/gui/editors.cpp:105` `src/gui/mainwindow.cpp:350` `setAlpha` |
| C12 | High-contrast theme note fill, velocity 64 | #009090 | #000000 | 5.39:1 | 3:1 | meets | `src/gui/editors.cpp:105` `src/gui/mainwindow.cpp:350` `setAlpha` |
| C13 | High-contrast theme locked note, velocity 1 | #515151 | #000000 | 2.65:1 | 3:1 | below | `src/gui/editors.cpp:104` `specs/533-mg-533-contrast-validation/research.md:39` `QPalette::Mid` |

Reading: theme text pairs in the dark and high-contrast themes exceed 4.5:1, but note fills drawn with
velocity-dependent opacity fall below the 3:1 graphics target at low velocities (by calculation: dark theme below
velocity 116, high-contrast theme below velocity 20), which is why A11Y-05 asks for a separate velocity cue. The dark theme does not set the Mid colour used for
locked notes, so that pair depends on the platform style and is left to runtime validation (MG-533).

MG-533 update (2026-12-01): rows C01-C07 and C13 measure the baseline palette, which MG-533 replaced with the design
tokens; their colour source now cites the baseline code as recorded in the MG-533 research notes. The current
studio palette is audited in [contrast-audit.md](../../../../tools/repo_check/data/ux/contrast-audit.md).

## Limitations

- WCAG is normative only for web content; desktop use follows the informative WCAG2ICT note, and its text for 1.4.3
  and 2.4.13 was not read in this pass.
- Qt accessibility documentation read is for Qt 6.12; MidiGenesis baselines Qt 6.5+, so contrast and motion hints need
  version-gated fallbacks. That Qt uses UI Automation on Windows is known from Qt sources, not from the pages read.
- Contrast values assume gamma-space compositing and integer rounding; on-screen results can differ with display
  colour management.
- No manual review (Narrator, Accessibility Insights, contrast themes) was done here; those items stay open for MG-540.
- Passing automated checks does not establish conformance or usability for any person.

## Evidence status

No statement in this note is observed MidiGenesis user evidence. Criteria are design targets derived from standards
and platform documentation; contrast values are calculations from code constants; manual checks are labelled
`Manual:` and are pending, owner-only activities reported separately from automated results.

<!-- note: MG-310 -->
# Research notes: MG-310 User mental model

Sources: S380, S384, S327, S310 (docs/lab/engineering/research/sources.json). Paraphrased; design inputs only.

| Source | What it says (paraphrase) | Design hypothesis | Alternatives considered | Test |
|---|---|---|---|---|
| S384 Chan (NN/g), Mental models | Users predict a system from beliefs formed by other products; models resist change; fix mismatches with clearer labels | Reuse familiar words (song, version, draft); one-sentence explanations for new concepts (role, proposal, candidate) | Storage vocabulary as UI labels (attempt, branch head, revision token) | Glossary checker: every term has a definition of at most 40 words and a "Not" line for the common confusion |
| S380 Nielsen heuristics 2 and 4 | Use the users' language; same words for the same things | One label per concept; Avoid lists enforced across docs/lab/engineering/rounds/round3/ux | Free wording per panel (today: Variations vs alternatives, Jobs vs tasks, Approve vs accept) | Label scan of quoted labels and discovery paths |
| S327 Louie et al. CHI 2020 | Generative tools can overwhelm with output; multiple alternatives and scoped steering improved reported trust, control and ownership in a 21-person study | Distinguish candidate (kept result), proposal (offered for review, scoped to tracks and bars) and alternative (option to audition) | A single "AI result" word | Workflows 2 and 3 use the three words distinctly |
| S310 Amershi et al. CHI 2019 | 18 guidelines for human-AI interaction, practitioner-validated | Words for state must make clear what the AI did and what is accepted: draft vs accepted, uncertain vs failed | Hiding drafts until accepted | Workflow 4 (uncertain task) and 5 (draft branch) |

## Findings from today's studio

Today's labels mix synonyms: "Variations" and "Make variations" (alternatives), "Jobs" (tasks), "Approve" in two
panels (accept), "Composer session" and "Composer workbench" (session and proposal review), window-title " *" for
unsaved changes. The mapping table in glossary.md records each; verify against the MG-302 inventory when merged.

## Limits

No comprehension testing with people (owner decision: no participant study). The workflow check proves internal
consistency of the vocabulary only.

<!-- note: MG-314 -->
# MG-314 research note: usability baseline

Sources: S430..S434. The full records are in [register/sources.jsonl](../../../../tools/repo_check/data/research/register/sources.jsonl) and the
[source register](../../../../tools/repo_check/data/research/source-register.md). The baseline itself is
[usability-baseline.md](../../../../tests/resources/generated/engineering/rounds/round3/ux/usability-baseline.md). It is an automated measurement, not user research.

| Source | Section | Paraphrase | Design hypothesis | Alternative considered | Test |
|---|---|---|---|---|---|
| S430 Card, Moran and Newell (1980), "The Keystroke-Level Model for User Performance Time with Interactive Systems", CACM 23(7) | Abstract; Section 1 | Expert, error-free task time can be predicted by counting keystrokes and other low-level operations, adding mental preparation and system response. Across 10 systems the prediction error was about 21% for single tasks. | A labelled model prediction next to the measured software time lets later Round 3 designs be compared without claiming human data. | Raw counts only, with no time estimate. | `ux.usability_baseline` recomputes the prediction from the recorded gestures through `verify`. |
| S431 Kieras (1993), "Using the Keystroke-Level Model to Estimate Execution Times" | Operators and Times | Operator values: K 0.28 s (Shift and Control count as keystrokes), P 1.1 s, B 0.1 s per press or release, H 0.4 s, M about 1.2 s. Placing the M operators is the hardest part. | Fixed constants with one M before each primary step give a stable, explained estimate. | Card et al. M = 1.35 s, which is mentioned in the report. | The constants and their sources are printed in the report and checked by the negative suite. |
| S432 Qt Test, QTest namespace | mouseClick, mouseDClick, keyClick, keyClicks | These functions simulate clicks, double-clicks, keys with modifiers and typed strings on widgets. | Driving the real menus, shortcuts and dialogs counts the clicks and keystrokes of the actual UI paths. | Triggering actions directly, rejected because it bypasses menus and dialogs. | The rerun must reproduce every count exactly. |
| S433 Qt, QElapsedTimer | Reference Clocks | A monotonic clock that is unaffected by wall-clock changes. Values are comparable only on the same machine. | Timing each run, then reporting min, median, max and standard deviation over 10 runs, gives an honest software-time baseline. | A single run, rejected because it shows no variance. | The statistics are recomputed from the samples. A single run is only checked against a 30 s ceiling. |
| S434 Budiu, Nielsen Norman Group (2017), "Quantitative vs. Qualitative Usability Testing" | Definitions, goals, metrics | Quantitative studies with participants benchmark task success, time, errors and satisfaction. Qualitative studies explain why problems occur. Numbers need a reference point. | Labelling the replay as automated measurement and listing what it cannot show keeps it from being read as a usability study. It is still useful as the reference point for later versions. | None. A participant study is out of scope by owner decision. | The checker fails if the label is missing from the JSON or the Markdown. |

Limitations. A scripted replay knows every step, never hesitates, never makes mistakes, and moves the pointer
instantly. Its times are software response times. Its error count is zero by construction, apart from the replayed MG-303
failure points. The model prediction covers expert, error-free execution only. Nothing here says how people
learn, search or feel. MG-315 plans optional owner walkthroughs. Human evidence, if any is ever gathered, stays separate from
this baseline.

<!-- note: MG-315 -->
# MG-315 Evaluation protocol: research note

Round 3 research note. Access date for every source: 2026-11-30 (read-only page fetches). The protocol itself is
[docs/lab/engineering/rounds/round3/evaluation/protocol.md](../rounds/round3/evaluation/protocol.md); validate with
`mg_repo_check evaluation-protocol` (CTest `governance.evaluation_protocol`).

## Scope and non-goals

Scope: choose accessibility thresholds and assistive-technology commands for owner checks, a method for optional
consenting sessions, and the evidence classes that keep automation, owner walkthroughs and participant sessions
apart. Non-goals: no participant study (owner decision), no product code, no accessibility or usability result.

## Sources

| ID | Source | Verification | Used for |
|---|---|---|---|
| S410 | W3C, WCAG 2.2 Recommendation (12 December 2024) | official page (status block and six success criteria read) | contrast 4.5:1 / 3:1, non-text 3:1, use of colour, keyboard, focus visible, focus not obscured (A1..A4, A7) |
| S411 | Microsoft Support, Complete guide to Narrator | official page (landing page and chapter list read) | Narrator start command, Narrator key, scan mode (W7, A5, A6) |
| S412 | Microsoft, Accessibility Insights for Windows overview | official page (tool not downloaded or run) | optional automated FastPass and tab-stops test (A8) |
| S413 | Nielsen, Thinking Aloud: The #1 Usability Tool (NN/g, 2012) | official page | method and limits of the optional consenting session |

Full register entries (claim, locator, method, limitations, decision, alternatives, test) are in
[source-register.md](../../../../tools/repo_check/data/research/source-register.md).

## Method

Each page was fetched once, read for the sections listed in its locator, and paraphrased. Thresholds were mapped to
checks only where the source gives a testable criterion; anything that needs a person (Narrator announcements,
colour-independent meaning, keyboard path completeness) was assigned the owner-walkthrough evidence class, anything
computable to the automated class. The optional session method was chosen for its low cost and because its source
states it does not support statistics, which matches the "no generalised claims" rule.

## Design decisions

- WCAG 2.2 criteria are design targets for a desktop application, never a conformance claim (S410 limitation).
- Narrator steps cite only commands seen in S411; the exit command was not in the excerpt read and is not cited.
- Accessibility Insights (S412) is optional, installed only by the owner; its output is automation evidence.
- Thinking aloud (S413) is used only in the optional consenting session; results stay qualitative with n stated.
- The wording checker encodes the evidence-class rule so later reports cannot quietly upgrade automation or an owner
  walkthrough into participant research.

## Limitations

WCAG is written for web content; Narrator and Accessibility Insights documentation are living vendor pages without
update dates; the thinking-aloud article is practitioner guidance, not a controlled study. The checker detects known
inflated phrasings only; the lead's review of raw records remains necessary.

## Evidence status

No statement in this note is observed MidiGenesis user evidence. No walkthrough, accessibility check or session has
been performed for MG-315; all are pending.

<!-- note: MG-316 -->
# MG-316 Research review gate: Round 3 evidence register and decision map

Round 3 research note. Access date for every source: 2026-11-30. Validate with
`mg_repo_check research-review` (CTest `research.review_gate`, negative suite
`research.review_gate_negative`). Register: `docs/lab/engineering/research/sources.json` and `docs/lab/engineering/research/source-register.md`.

## Scope and method

Scope: every Round 3 source (IDs S300 and above) in the register, the 13 evidence rows of the AutoCreator section-3
table, and the design decisions of AutoCreator sections 3-6. For each decision the map below names the sources that
support it, a falsifiable test hypothesis and the owning Round 3 features.

Method: (1) inventory of the register after merging the MG-302..MG-313, MG-317..MG-321 and MG-482..MG-484 research;
(2) URL-by-URL match of the section-3 table against the register; (3) read-only page fetches on 2026-11-30 for the
missing plan sources and for decisions in sections 4-6 that had no source (S450-S465; S455 and S462 were withdrawn after merging because MG-495 had registered the same pages as S414 and S419); (4) a critical re-read of the
other agents' entries (claims, verification levels, samples, duplicates) recorded under "Independent review findings";
(5) an offline checker that enforces the thresholds and the traceability rules.

Thresholds: at least 40 verified Round 3 sources (verification level other than "bibliographic record"), counted also
as distinct URLs so duplicate registrations do not inflate the count; at least five primary music co-creation
studies; all 13 section-3 rows present. Result at the time of writing: 101 Round 3 sources, 101 verified, 96 distinct
URLs; 9 primary co-creation studies; 13/13 plan rows present.

Non-goals: this is not a systematic full-text literature review; it contains no legal opinion and no statement that
any asset, dependency or output is free of third-party rights; it reports no human-participant, listening, DAW or
hardware result. No statement in this note is observed MidiGenesis user evidence.

## Source inventory

Every Round 3 register entry with its verification level, access date and the features it informs. URL, exact
section (locator), paraphrased claim and limitations of each entry are in the register; the checker requires all of
them to be non-empty.

| ID | Title | Verification | Accessed | Informs |
|---|---|---|---|---|
| S300 | QWidget Class (Qt 6 documentation): grab() and accessibleName | official page | 2026-11-30 | MG-302, MG-520 |
| S301 | QGuiApplication Class (Qt 6 documentation): supported command line ... | official page | 2026-11-30 | MG-302 |
| S302 | QKeySequence Class (Qt 6 documentation): SequenceFormat and standar... | official page | 2026-11-30 | MG-302 |
| S303 | Task Analysis: Support Users in Achieving Their Goals | official page | 2026-11-30 | MG-303 |
| S310 | Guidelines for Human-AI Interaction | full text | 2026-11-30 | MG-304, MG-310, MG-313 |
| S311 | HAX Toolkit Design Library: Guidelines for Human-AI Interaction (G1... | official page | 2026-11-30 | MG-304 |
| S312 | HAX Toolkit: Guidelines for Human-AI Interaction overview and toolk... | official page | 2026-11-30 | MG-304 |
| S313 | 10 Usability Heuristics for User Interface Design | official page | 2026-11-30 | MG-305 |
| S314 | 10 Usability Heuristics Applied to Complex Applications | official page | 2026-11-30 | MG-305 |
| S315 | 8 Design Guidelines for Complex Applications | official page | 2026-11-30 | MG-305 |
| S316 | Severity Ratings for Usability Problems | official page | 2026-11-30 | MG-305 |
| S317 | How to Conduct a Heuristic Evaluation | official page | 2026-11-30 | MG-305 |
| S320 | Live 12 Reference Manual, chapter 10 Editing MIDI (10.8 Multi-Clip ... | official page | 2026-11-30 | MG-306 |
| S321 | Cubase Pro 16 Operation Manual: Handling Several MIDI Parts (Multip... | official page | 2026-11-30 | MG-306 |
| S322 | Logic Pro User Guide for Mac: Use project alternatives and backups | official page | 2026-11-30 | MG-306 |
| S323 | Bitwig Studio User Guide, chapter 11 Working with Note Events: Laye... | official page | 2026-11-30 | MG-306 |
| S324 | Bitwig Studio 6.0 Release Notes (Detail Editor layered editing and ... | official page | 2026-11-30 | MG-306 |
| S325 | FL Studio Online Manual: Piano roll (ghost notes, ghost channels, e... | official page | 2026-11-30 | MG-306 |
| S326 | AI Song Contest: Human-AI Co-Creation in Songwriting | full text | 2026-11-30 | MG-307 |
| S327 | Novice-AI Music Co-Creation via AI-Steering Tools for Deep Generati... | abstract | 2026-11-30 | MG-307, MG-310, MG-313 |
| S328 | AI as Social Glue: Uncovering the Roles of Deep Generative AI durin... | abstract | 2026-11-30 | MG-307 |
| S329 | Music Creation by Example | abstract | 2026-11-30 | MG-307 |
| S330 | Human-AI Music Creation: Understanding the Perceptions and Experien... | abstract | 2026-11-30 | MG-307 |
| S331 | Evaluating Human-AI Interaction via Usability, User Experience and ... | full text | 2026-11-30 | MG-307 |
| S332 | Expressive Communication: Evaluating Developments in Generative Mod... | full text | 2026-11-30 | MG-307 |
| S335 | Web Content Accessibility Guidelines (WCAG) 2.2, W3C Recommendation... | full text | 2026-11-30 | MG-308 |
| S336 | Guidance on Applying WCAG 2 to Non-Web Information and Communicatio... | official page | 2026-11-30 | MG-308 |
| S337 | Qt 6 documentation: Accessibility for QWidget Applications | official page | 2026-11-30 | MG-308 |
| S338 | Qt 6 documentation: Accessibility (overview) | official page | 2026-11-30 | MG-308 |
| S339 | Qt 6 documentation: QStyleHints (colorScheme, accessibility) and QA... | official page | 2026-11-30 | MG-308 |
| S340 | UI Automation Overview (Win32) | official page | 2026-11-30 | MG-308 |
| S341 | Complete guide to Narrator: Appendix B Narrator keyboard commands a... | official page | 2026-11-30 | MG-308 |
| S342 | High contrast parameter (SPI_GETHIGHCONTRAST) | official page | 2026-11-30 | MG-308 |
| S343 | Contrast themes (Windows apps design guidance) | official page | 2026-11-30 | MG-308 |
| S344 | Accessibility Insights for Windows: overview (Live Inspect, FastPas... | official page | 2026-11-30 | MG-308 |
| S360 | Write-Ahead Logging | official page | 2026-11-30 | MG-317, MG-319 |
| S361 | Pragma statements supported by SQLite | official page | 2026-11-30 | MG-317, MG-319 |
| S362 | SQLite Foreign Key Support | official page | 2026-11-30 | MG-317, MG-319 |
| S363 | SQLite Online Backup API | official page | 2026-11-30 | MG-317 |
| S364 | SQLite Copyright | official page | 2026-11-30 | MG-317 |
| S365 | SQL Database Drivers (QSQLITE) | official page | 2026-11-30 | MG-317 |
| S366 | Thread-Support in Qt Modules | official page | 2026-11-30 | MG-317 |
| S367 | RFC 9562: Universally Unique IDentifiers (UUIDs) | official page | 2026-11-30 | MG-318 |
| S368 | How To Corrupt An SQLite Database File | official page | 2026-11-30 | MG-317 |
| S369 | Limits In SQLite | official page | 2026-11-30 | MG-319, MG-321 |
| S370 | RFC 8785: JSON Canonicalization Scheme (JCS) | official page | 2026-11-30 | MG-320 |
| S371 | FIPS 180-4 Secure Hash Standard (SHS) | official page | 2026-11-30 | MG-320, MG-321 |
| S372 | Pro Git, 10.2 Git Internals - Git Objects | official page | 2026-11-30 | MG-321 |
| S373 | Git hash function transition | official page | 2026-11-30 | MG-321 |
| S374 | SQLite Over a Network, Caveats and Considerations | official page | 2026-11-30 | MG-317 |
| S375 | SQLite As An Application File Format | official page | 2026-11-30 | MG-317 |
| S376 | BEGIN TRANSACTION | official page | 2026-11-30 | MG-317 |
| S377 | STRICT Tables | official page | 2026-11-30 | MG-319 |
| S380 | 10 Usability Heuristics for User Interface Design | official page | 2026-11-30 | MG-309, MG-310, MG-313 |
| S381 | Progressive Disclosure | official page | 2026-11-30 | MG-309 |
| S382 | Ableton Live 12 Reference Manual: Live Concepts | official page | 2026-11-30 | MG-309, MG-311 |
| S383 | QMainWindow Class (saveState/restoreState, dock widgets) | official page | 2026-11-30 | MG-309 |
| S384 | Mental Models and User Experience Design | official page | 2026-11-30 | MG-310 |
| S387 | Scalable Vector Graphics (SVG) 2: Document Structure | official page | 2026-11-30 | MG-311 |
| S388 | Web Content Accessibility Guidelines (WCAG) 2.2 | official page | 2026-11-30 | MG-311, MG-312 |
| S389 | Understanding Success Criterion 1.4.11: Non-text Contrast | official page | 2026-11-30 | MG-312 |
| S390 | Color Universal Design (CUD): How to make figures and presentations... | official page | 2026-11-30 | MG-312 |
| S391 | A Physiologically-based Model for Simulation of Color Vision Defici... | official page | 2026-11-30 | MG-312 |
| S392 | QPalette Class | official page | 2026-11-30 | MG-312 |
| S393 | QStyleHints Class (colorScheme, accessibility) | official page | 2026-11-30 | MG-312 |
| S394 | Typography in Windows | official page | 2026-11-30 | MG-312 |
| S395 | Contrast themes (Windows apps) | official page | 2026-11-30 | MG-312 |
| S396 | Error-Message Guidelines | official page | 2026-11-30 | MG-313 |
| S397 | Error Messages (Windows desktop UX guidelines) | official page | 2026-11-30 | MG-313 |
| S398 | Visibility of System Status (Usability Heuristic #1) | official page | 2026-11-30 | MG-313 |
| S400 | Claude API errors (HTTP errors, Retries) | official page | 2026-11-30 | MG-482, MG-484 |
| S401 | Server Side Request Forgery Prevention Cheat Sheet | official page | 2026-11-30 | MG-482 |
| S402 | QNetworkAccessManager Class (Qt 6) | official page | 2026-11-30 | MG-482 |
| S403 | Models overview (Claude API model IDs and the Models API) | official page | 2026-11-30 | MG-482, MG-483 |
| S404 | RFC 6454: The Web Origin Concept | full text | 2026-11-30 | MG-483 |
| S405 | Secrets Management Cheat Sheet | official page | 2026-11-30 | MG-483 |
| S406 | Choosing the right model | official page | 2026-11-30 | MG-484 |
| S410 | Web Content Accessibility Guidelines (WCAG) 2.2 | official page | 2026-11-30 | MG-315 |
| S411 | Complete guide to Narrator | official page | 2026-11-30 | MG-315 |
| S412 | Accessibility Insights for Windows: overview (Live Inspect, FastPas... | official page | 2026-11-30 | MG-315 |
| S413 | Thinking Aloud: The #1 Usability Tool | official page | 2026-11-30 | MG-315 |
| S414 | API and data retention (Claude Platform documentation) | official page | 2026-11-30 | MG-495 |
| S415 | How long do you store my organization's data? (commercial data rete... | official page | 2026-11-30 | MG-495 |
| S416 | Commercial Terms of Service | official page | 2026-11-30 | MG-495 |
| S417 | LM Studio: Offline Operation | official page | 2026-11-30 | MG-495 |
| S418 | LM Studio: Serve on Local Network | official page | 2026-11-30 | MG-495 |
| S419 | LM Studio: Server Settings | official page | 2026-11-30 | MG-495 |
| S420 | QPainter Class (Qt 6) | official page | 2026-11-30 | MG-407, MG-408 |
| S421 | QOpenGLWidget Class (Qt 6) | official page | 2026-11-30 | MG-407 |
| S422 | 2D Painting Example (Qt OpenGL) | official page | 2026-11-30 | MG-407 |
| S423 | Graphics View Framework (Qt 6) | official page | 2026-11-30 | MG-407 |
| S424 | Coordinate System (Qt 6) | official page | 2026-11-30 | MG-407, MG-408 |
| S425 | What Every Computer Scientist Should Know About Floating-Point Ar... | full text | 2026-11-30 | MG-408 |
| S426 | Live 12 Reference Manual: Editing MIDI, section 10.8 Multi-Clip E... | official page | 2026-11-30 | MG-409 |
| S427 | Understanding Success Criterion 1.4.1: Use of Color (WCAG 2.2) | official page | 2026-11-30 | MG-410 |
| S428 | High DPI (Qt 6) | official page | 2026-11-30 | MG-408 |
| S429 | QRhiWidget Class (Qt 6.8) | official page | 2026-11-30 | MG-407 |
| S430 | The Keystroke-Level Model for User Performance Time with Interact... | abstract | 2026-11-30 | MG-314 |
| S431 | Using the Keystroke-Level Model to Estimate Execution Times | full text | 2026-11-30 | MG-314 |
| S432 | QTest Namespace (Qt Test) | official page | 2026-11-30 | MG-314 |
| S433 | QElapsedTimer Class | official page | 2026-11-30 | MG-314 |
| S434 | Quantitative vs. Qualitative Usability Testing | official page | 2026-11-30 | MG-314 |
| S435 | How should we obtain, record and manage consent? | official page | 2026-11-30 | MG-486 |
| S436 | Secure Hash Standard (SHS), FIPS PUB 180-4 | official page | 2026-11-30 | MG-487 |
| S437 | LLM02:2025 Sensitive Information Disclosure | official page | 2026-11-30 | MG-487, MG-488 |
| S438 | Principle (c): Data minimisation | official page | 2026-11-30 | MG-488 |
| S439 | LLM01:2025 Prompt Injection | official page | 2026-11-30 | MG-489 |
| S440 | LLM05:2025 Improper Output Handling | official page | 2026-11-30 | MG-489 |
| S441 | Mitigate jailbreaks and prompt injections | official page | 2026-11-30 | MG-488, MG-489 |
| S442 | Define tools | official page | 2026-11-30 | MG-489 |
| S443 | The JavaScript Object Notation (JSON) Data Interchange Format (R... | full text | 2026-11-30 | MG-489 |
| S444 | JSON Schema Validation: A Vocabulary for Structural Validation o... | full text | 2026-11-30 | MG-489 |
| S450 | QPainter Class (Qt 6 documentation): Performance and paint devices | official page | 2026-11-30 | MG-316 |
| S451 | QOpenGLWidget Class (Qt 6 documentation) | official page | 2026-11-30 | MG-316 |
| S452 | 2D Painting Example (Qt OpenGL, Qt 6 documentation) | official page | 2026-11-30 | MG-316 |
| S453 | QRhiWidget Class (Qt 6.8 documentation) | official page | 2026-11-30 | MG-316 |
| S454 | CryptProtectData function (dpapi.h) | official page | 2026-11-30 | MG-316 |
| S456 | AI-Assisted Music Production: A User Study on Text-to-Music Models | full text | 2026-11-30 | MG-316 |
| S457 | Supporting Creative Ownership through Deep Learning-Based Music Var... | full text | 2026-11-30 | MG-316 |
| S458 | CredWriteW function (wincred.h) | official page | 2026-11-30 | MG-316 |
| S459 | Atomic Commit In SQLite | official page | 2026-11-30 | MG-316 |
| S460 | Model Context Protocol specification 2025-06-18: Transports | official page | 2026-11-30 | MG-316 |
| S461 | LM Studio: OpenAI Compatibility Endpoints | official page | 2026-11-30 | MG-316 |
| S463 | Response Times: The 3 Important Limits | official page | 2026-11-30 | MG-316 |
| S464 | Handling stop reasons (Claude API documentation) | official page | 2026-11-30 | MG-316 |
| S465 | Qt for Windows - Graphics Acceleration | official page | 2026-11-30 | MG-316 |
| S470 | QSqlDatabase Class (Qt 6) | official page | 2026-11-30 | MG-323, MG-324 |
| S471 | SQL Database Drivers (Qt 6), section QSQLITE for SQLite (Version ... | official page | 2026-11-30 | MG-323, MG-325 |
| S472 | QSqlQuery Class (Qt 6) | official page | 2026-11-30 | MG-323 |
| S473 | Isolation In SQLite | official page | 2026-11-30 | MG-322, MG-324, MG-326 |
| S474 | LockFileEx function (fileapi.h) | official page | 2026-11-30 | MG-325 |
| S475 | CreateFileW function (fileapi.h) | official page | 2026-11-30 | MG-325 |
| S476 | QLockFile Class (Qt 6) | official page | 2026-11-30 | MG-325 |
| S477 | std::atomic<std::shared_ptr> (C++20) | official page | 2026-11-30 | MG-326 |
| S478 | sqlite3 - DB-API 2.0 interface for SQLite databases (Python 3) | official page | 2026-11-30 | MG-323 |
| S480 | QAudioSink Class (Qt Multimedia 6) | official page | 2026-11-30 | MG-512, MG-517, MG-519 |
| S481 | Live 12 Reference Manual, chapter 6 Arrangement View (6.3 Transpo... | official page | 2026-11-30 | MG-512, MG-513 |
| S482 | FluidSynth API reference: MIDI Channel Messages | official page | 2026-11-30 | MG-514, MG-515 |
| S483 | FluidSynth API reference: SoundFont Management | official page | 2026-11-30 | MG-514 |
| S484 | General MIDI Level 1 | official page | 2026-11-30 | MG-515 |
| S485 | Live 12 Reference Manual, chapter 18 Mixing (18.1 The Live Mixer,... | official page | 2026-11-30 | MG-516 |
| S490 | Access keys design guidelines (Windows apps) | official page | 2026-11-30 | MG-527 |
| S491 | Keyboard accelerators (Windows apps) | official page | 2026-11-30 | MG-527, MG-528 |
| S492 | QShortcut Class (Qt 6) | official page | 2026-11-30 | MG-527 |
| S493 | QKeySequence Class (Qt 6) | official page | 2026-11-30 | MG-527 |
| S494 | Keyboard Focus in Widgets (Qt 6) | official page | 2026-11-30 | MG-528 |
| S495 | Keyboard accessibility (Windows apps) | official page | 2026-11-30 | MG-528 |
| S496 | Expose basic accessibility information (Windows apps) | official page | 2026-11-30 | MG-529 |
| S497 | QWidget Class: accessibleName and accessibleDescription (Qt 6) | official page | 2026-11-30 | MG-529 |
| S500 | FL Studio Online Manual: Piano roll (Ghost Notes, Ghost Note Menu... | official page | 2026-11-30 | MG-412, MG-413 |
| S501 | Logic Pro User Guide: View multiple MIDI regions in the Piano Rol... | official page | 2026-11-30 | MG-411, MG-414 |
| S502 | QUndoCommand Class (Qt 6): command compression (id, mergeWith) an... | official page | 2026-11-30 | MG-413, MG-414 |
| S503 | WAI-ARIA Authoring Practices Guide: Listbox Pattern (Keyboard Int... | official page | 2026-11-30 | MG-415 |
| S504 | Modes in User Interfaces: When They Help and When They Hurt Users | official page | 2026-11-30 | MG-413, MG-414 |
| S505 | Preventing User Errors: Avoiding Conscious Mistakes | official page | 2026-11-30 | MG-414, MG-415 |
| S510 | Live 12 Reference Manual: Arrangement View (6.1 Layout, 6.2 Navig... | official page | 2026-11-30 | MG-432, MG-433, MG-434, MG-435, MG-436 |
| S511 | A review of overview+detail, zooming, and focus+context interfaces | bibliographic record | 2026-11-30 | MG-432, MG-436 |
| S512 | The eyes have it: a task by data type taxonomy for information vi... | bibliographic record | 2026-11-30 | MG-436 |
| S513 | Understanding Success Criterion 2.5.7: Dragging Movements (WCAG 2.2) | official page | 2026-11-30 | MG-433, MG-435 |
| S514 | QAbstractScrollArea Class (Qt Widgets) | official page | 2026-11-30 | MG-436 |
| S520 | Optimistic Offline Lock (Patterns of Enterprise Application Archi... | official page | 2026-11-30 | MG-327 |
| S521 | QUndoStack Class (Qt 6) | official page | 2026-11-30 | MG-327 |
| S522 | Language Server Protocol Specification 3.17, Text Document Synchr... | official page | 2026-11-30 | MG-328 |
| S523 | RFC 9110 HTTP Semantics, section 13.1.1 If-Match | full text | 2026-11-30 | MG-327, MG-329 |
| S524 | Model/View Programming (Qt 6) | official page | 2026-11-30 | MG-330 |
| S525 | Model Context Protocol specification 2026-07-28: Server Tools | official page | 2026-11-30 | MG-331 |
| S530 | Partial Indexes | official page | 2026-11-30 | MG-485 |
| S531 | Rate limits (Claude Platform documentation) | official page | 2026-11-30 | MG-485, MG-493 |
| S532 | Logging Cheat Sheet (OWASP Cheat Sheet Series) | official page | 2026-11-30 | MG-490 |
| S533 | CryptUnprotectData function (dpapi.h) | official page | 2026-11-30 | MG-491 |
| S534 | PRAGMA secure_delete (SQLite pragma statements) | official page | 2026-11-30 | MG-491 |
| S540 | Loudness Metering: 'EBU Mode' metering to supplement EBU R 128 lo... | full text | 2026-11-30 | MG-517 |
| S541 | Live 12 Reference Manual, 38 Computer Audio Resources and Strateg... | official page | 2026-11-30 | MG-518 |
| S542 | QCache Class (Qt Core, Qt 6) | official page | 2026-11-30 | MG-518 |
| S543 | Low Latency Audio (Windows drivers) | official page | 2026-11-30 | MG-519 |
| S550 | Result and Error Codes | official page | 2026-11-30 | MG-337 |
| S551 | FlushFileBuffers function (fileapi.h) | official page | 2026-11-30 | MG-337, MG-338 |
| S552 | All File Systems Are Not Created Equal: On the Complexity of Craf... | abstract | 2026-11-30 | MG-337, MG-338 |
| S553 | How SQLite Is Tested | official page | 2026-11-30 | MG-338, MG-339 |
| S554 | TerminateProcess function (processthreadsapi.h) | official page | 2026-11-30 | MG-339, MG-340 |
| S555 | QProcess Class (Qt 6) | official page | 2026-11-30 | MG-339, MG-340 |
| S556 | The Idempotency-Key HTTP Header Field (draft-ietf-httpapi-idempot... | official page | 2026-11-30 | MG-340, MG-341 |
| S557 | Streaming messages (Claude API documentation) | official page | 2026-11-30 | MG-341 |
| S560 | Live 12 Reference Manual: Editing MIDI, 10.1 The MIDI Note Editor... | official page | 2026-11-30 | MG-416 |
| S561 | QKeyEvent Class (Qt 6): isAutoRepeat | official page | 2026-11-30 | MG-416 |
| S562 | Live 12 Reference Manual: 6.10 Using the Editing Grid; Editing MI... | official page | 2026-11-30 | MG-417 |
| S563 | Fender Studio Pro Manual: The Grid (Quantize Panel, Rhythmic Valu... | official page | 2026-11-30 | MG-417 |
| S564 | Live 12 Reference Manual: Editing MIDI, 10.2 Zooming and Navigati... | official page | 2026-11-30 | MG-418 |
| S565 | QWheelEvent Class (Qt 6): angleDelta, pixelDelta, position | official page | 2026-11-30 | MG-418 |
| S566 | Live 12 Reference Manual: Editing MIDI, 10.5.2 Selecting Notes an... | official page | 2026-11-30 | MG-419 |
| S567 | Windows Desktop Design Guidelines: List Views (Usage patterns; Mu... | official page | 2026-11-30 | MG-419 |
| S568 | Live 12 Reference Manual: Editing MIDI, 10.4.1 Draw Mode | official page | 2026-11-30 | MG-420 |
| S569 | Logic Pro X User Guide: Add notes in the Piano Roll Editor | official page | 2026-11-30 | MG-420 |
| S570 | Live 12 Reference Manual: Arrangement View (6.11 Using the ...Tim... | official page | 2026-11-30 | MG-437 |
| S571 | Dialog controls (Windows apps design guidance) | official page | 2026-11-30 | MG-438 |
| S572 | MusicXML 4.0 Reference: the <harmony> element | official page | 2026-11-30 | MG-439 |
| S573 | Algorithms for discovering repeated patterns in multidimensional ... | bibliographic record | 2026-11-30 | MG-440 |
| S580 | Tool use with Claude (section: Pricing) | official page | 2026-11-30 | MG-361 |
| S581 | Tool search tool | official page | 2026-11-30 | MG-361 |
| S582 | Structured outputs (sections: JSON Schema limitations; Schema com... | official page | 2026-11-30 | MG-361 |
| S583 | Strict tool use | official page | 2026-11-30 | MG-361 |
| S584 | Tool Use (LM Studio OpenAI-compatible API) | official page | 2026-11-30 | MG-361 |
| S585 | Model Context Protocol specification 2025-06-18: Server features ... | official page | 2026-11-30 | MG-361 |
| S586 | Less is More: Optimizing Function Calling for LLM Execution on Ed... | abstract | 2026-11-30 | MG-361 |
| S590 | MoveFileExW function (winbase.h) | official page | 2026-11-30 | MG-332 |
| S591 | Write-Ahead Logging, section 5 Read-Only Databases | official page | 2026-11-30 | MG-332 |
| S592 | RFC 6901 JavaScript Object Notation (JSON) Pointer | full text | 2026-11-30 | MG-333 |
| S593 | Distributed Link Tracking and Object Identifiers | official page | 2026-11-30 | MG-334 |
| S594 | GetDiskFreeSpaceExW function (fileapi.h) | official page | 2026-11-30 | MG-335 |
| S595 | PRAGMA integrity_check and PRAGMA quick_check (SQLite pragma statements) | official page | 2026-11-30 | MG-335 |
| S596 | Technology Radar: Architectural fitness function | official page | 2026-11-30 | MG-336 |
| S600 | midiInOpen function (mmeapi.h) | official page | 2026-11-30 | MG-521 |
| S601 | MIM_DATA message (Mmsystem.h) | official page | 2026-11-30 | MG-521, MG-522 |
| S602 | Windows MIDI Services overview | official page | 2026-11-30 | MG-521, MG-523 |
| S603 | midiOutShortMsg function (mmeapi.h) | official page | 2026-11-30 | MG-523 |
| S604 | midiOutReset function (mmeapi.h) | official page | 2026-11-30 | MG-523 |
| S605 | Live 12 Reference Manual, 10.5.11 Quantizing Notes | official page | 2026-11-30 | MG-522 |
| S606 | Confirmations (Windows desktop design guidelines) | official page | 2026-11-30 | MG-524 |
| S607 | Wizards (Windows desktop design guidelines) | official page | 2026-11-30 | MG-524 |
| S608 | Understanding SC 4.1.3: Status Messages (WCAG 2.2) | official page | 2026-11-30 | MG-525 |
| S609 | QAccessible Class (Qt 6) | official page | 2026-11-30 | MG-525 |
| S610 | Live 12 Reference Manual: Editing MIDI, 10.5.4 Moving Notes and 1... | official page | 2026-11-30 | MG-421 |
| S611 | Logic Pro X User Guide: Move notes in the Piano Roll Editor | official page | 2026-11-30 | MG-421 |
| S612 | Live 12 Reference Manual: Editing MIDI, 10.5.1 Editing Notes (cop... | official page | 2026-11-30 | MG-422 |
| S613 | Logic Pro X User Guide: Copy notes in the Piano Roll Editor | official page | 2026-11-30 | MG-422 |
| S614 | Live 12 Reference Manual: Editing MIDI, 10.5.12 Editing Velocities | official page | 2026-11-30 | MG-423 |
| S615 | Logic Pro X User Guide: Edit note velocity in the Piano Roll Editor | official page | 2026-11-30 | MG-423 |
| S616 | MIDI 1.0 Control Change Messages (Data Bytes) | official page | 2026-11-30 | MG-424 |
| S617 | Live 12 Reference Manual: Clip Envelopes, 27.4 MIDI Controller Cl... | official page | 2026-11-30 | MG-424 |
| S618 | Live 12 Reference Manual: Editing MIDI, 10.6 Folding and Scales (... | official page | 2026-11-30 | MG-425 |
| S619 | Understanding Success Criterion 1.4.1: Use of Color (WCAG 2.2) | official page | 2026-11-30 | MG-425 |
| S620 | Logic Pro X User Guide (10.4): Edit arrangement markers | official page | 2026-11-30 | MG-442, MG-443 |
| S621 | Fender Studio Pro manual: Lock Tracks or Events | official page | 2026-11-30 | MG-443 |
| S622 | Progress Indicators Make a Slow System Less Insufferable | official page | 2026-11-30 | MG-444 |
| S623 | Considerations for Visualizing Comparison | official page | 2026-11-30 | MG-445 |
| S624 | PROV-DM: The PROV Data Model | official page | 2026-11-30 | MG-446 |
| S630 | Input Validation Cheat Sheet | official page | 2026-11-30 | MG-362 |
| S631 | Handle tool calls (tool_result blocks and is_error) | official page | 2026-11-30 | MG-362 |
| S633 | GNU make manual, 2.3 How make Processes a Makefile | official page | 2026-11-30 | MG-364 |
| S634 | git-rebase documentation (DESCRIPTION) | official page | 2026-11-30 | MG-365, MG-366 |
| S640 | QTimer Class (Qt 6) | official page | 2026-11-30 | MG-342, MG-343 |
| S641 | What is AutoSave? (Microsoft 365 support) | official page | 2026-11-30 | MG-342 |
| S642 | Help protect your files in case of a crash (Microsoft 365 support) | official page | 2026-11-30 | MG-343 |
| S643 | QElapsedTimer Class (Qt 6) | official page | 2026-11-30 | MG-343 |
| S644 | Checkpoint a database (sqlite3_wal_checkpoint_v2) | official page | 2026-11-30 | MG-344 |
| S645 | PRAGMA journal_size_limit and PRAGMA wal_checkpoint (SQLite pragm... | official page | 2026-11-30 | MG-344 |
| S646 | WM_QUERYENDSESSION message (WinUser.h) | official page | 2026-12-01 | MG-345 |
| S647 | QGuiApplication Class (Qt 6): session management, commitDataRequest | official page | 2026-12-01 | MG-345 |
| S648 | Application Recovery and Restart (Win32) | official page | 2026-12-01 | MG-346 |
| S649 | Registering for Application Recovery (Win32) | official page | 2026-12-01 | MG-346 |
| S650 | git-merge-base: find as good common ancestors as possible for a m... | official page | 2026-11-30 | MG-377 |
| S651 | Atomic Commit In SQLite | official page | 2026-11-30 | MG-377 |
| S652 | Pro Git, section 10.2 Git Internals - Git Objects | official page | 2026-11-30 | MG-377, MG-381 |
| S653 | PROV-DM: The PROV Data Model (W3C Recommendation) | official page | 2026-11-30 | MG-378 |
| S654 | GNU Emacs Manual, section Undo | official page | 2026-11-30 | MG-379 |
| S655 | git-tag: create, list, delete or verify tags | official page | 2026-11-30 | MG-380 |
| S656 | git-branch: list, create, or delete branches | official page | 2026-11-30 | MG-381 |
| S657 | git-check-ref-format: ensures that a reference name is well formed | official page | 2026-11-30 | MG-380 |
| S660 | General MIDI Level 1 (GM1) specification page | official page | 2026-12-01 | MG-426 |
| S661 | MIDI Chapter Three: Non-code MIDI Extensions (General MIDI) | official page | 2026-12-01 | MG-426 |
| S662 | Qt Namespace (Qt 6): Qt::BrushStyle enum | official page | 2026-12-01 | MG-427 |
| S663 | Track changes in Word | official page | 2026-12-01 | MG-427 |
| S664 | Live 12 Reference Manual: Arrangement View, 6.2 Navigation and Zo... | official page | 2026-12-01 | MG-428 |
| S665 | Logic Pro X User Guide: Control how windows change as the playhea... | official page | 2026-12-01 | MG-428 |
| S666 | GetSystemMetrics function (winuser.h): SM_REMOTESESSION and SM_RE... | official page | 2026-12-01 | MG-429 |
| S667 | Qt for Windows - Graphics Acceleration (dynamic OpenGL loading, s... | official page | 2026-12-01 | MG-429 |
| S668 | QPainter Class (Qt 6): Performance section | official page | 2026-12-01 | MG-430 |
| S669 | Nested Containment List (NCList): a new algorithm for acceleratin... | abstract | 2026-12-01 | MG-430 |
| S670 | Presentation Model | official page | 2026-12-01 | MG-392 |
| S671 | QAction Class (Qt 6 documentation) | official page | 2026-12-01 | MG-392 |
| S672 | Tabs, Used Right | official page | 2026-12-01 | MG-393 |
| S673 | QTabBar Class (Qt 6 documentation) | official page | 2026-12-01 | MG-393 |
| S674 | Wizards: Definition and Design Recommendations | official page | 2026-12-01 | MG-394 |
| S675 | Designing Empty States in Complex Applications: 3 Guidelines | official page | 2026-12-01 | MG-394 |
| S676 | QDockWidget Class (Qt 6 documentation) | official page | 2026-12-01 | MG-395 |
| S677 | Customization vs. Personalization in the User Experience | official page | 2026-12-01 | MG-395 |
| S678 | Live 12 Reference Manual: Live Concepts, 3.1 The Control Bar and ... | official page | 2026-12-01 | MG-396 |
| S679 | Understanding Success Criterion 1.4.2: Audio Control (WCAG 2.2) | official page | 2026-12-01 | MG-396 |
| S680 | Principles of Mixed-Initiative User Interfaces | full text | 2026-12-01 | MG-367, MG-370, MG-371 |
| S681 | A model for types and levels of human interaction with automation | bibliographic record | 2026-12-01 | MG-367, MG-368, MG-369 |
| S682 | About protected branches | official page | 2026-12-01 | MG-368 |
| S683 | Building effective agents | official page | 2026-12-01 | MG-369 |
| S684 | Sagas | full text | 2026-12-01 | MG-370 |
| S685 | Cancellation in Managed Threads | official page | 2026-12-01 | MG-371 |
| S686 | std::stop_token | official page | 2026-12-01 | MG-371 |
| S690 | Understanding Success Criterion 2.1.1: Keyboard (WCAG 2.2) | official page | 2026-12-01 | MG-531 |
| S691 | WAI-ARIA Authoring Practices Guide: Grid Pattern (keyboard intera... | official page | 2026-12-01 | MG-531 |
| S692 | Understanding Success Criterion 1.4.3: Contrast (Minimum) (WCAG 2.2) | official page | 2026-12-01 | MG-533 |
| S693 | High DPI Desktop Application Development on Windows | official page | 2026-12-01 | MG-534 |
| S694 | Text scaling (Windows apps) | official page | 2026-12-01 | MG-534 |
| S700 | VACUUM (SQLite SQL language reference): VACUUM with an INTO clause | official page | 2026-12-01 | MG-347 |
| S701 | MoveFileExW function (winbase.h) | official page | 2026-12-01 | MG-347 |
| S702 | Removing backup snapshots (restic documentation) | official page | 2026-12-01 | MG-348 |
| S703 | Back up your Mac with Time Machine (Apple Support) | official page | 2026-12-01 | MG-348 |
| S704 | Database File Format (SQLite): 1.3 The Database Header | official page | 2026-12-01 | MG-349 |
| S705 | git-fsck documentation | official page | 2026-12-01 | MG-349 |
| S706 | System Error Codes (0-499) (WinError.h) | official page | 2026-12-01 | MG-350 |
| S707 | File Locking And Concurrency In SQLite Version 3 | official page | 2026-12-01 | MG-350 |
| S708 | TerminateProcess function (processthreadsapi.h) | official page | 2026-12-01 | MG-351 |
| S709 | FlushFileBuffers function (fileapi.h) | official page | 2026-12-01 | MG-351 |
| S710 | ListItem Control Type (UI Automation) | official page | 2026-12-01 | MG-530 |
| S711 | QAccessibleInterface Class (Qt 6) | official page | 2026-12-01 | MG-530 |
| S712 | Text scaling (Windows apps) | official page | 2026-12-01 | MG-535 |
| S713 | SystemParametersInfoW function (winuser.h): SPI_GETCLIENTAREAANIM... | official page | 2026-12-01 | MG-536 |
| S714 | QAccessibleAnnouncementEvent Class (Qt 6) | official page | 2026-12-01 | MG-537 |
| S715 | Keyboard (Windows UX guidelines for Win32 apps) | official page | 2026-12-01 | MG-538 |
| S720 | Visibility of System Status (Usability Heuristic #1) | full text | 2026-12-01 | MG-397 |
| S721 | Status Bars (Design basics), Windows app design guidelines | official page | 2026-12-01 | MG-397 |
| S722 | Logic Pro 10.2.1 Help: Inspector | official page | 2026-12-01 | MG-398 |
| S723 | Maintain Consistency and Adhere to Standards (Usability Heuristic... | full text | 2026-12-01 | MG-399 |
| S724 | Understanding Success Criterion 4.1.3: Status Messages (WCAG 2.2) | official page | 2026-12-01 | MG-400 |
| S725 | Windows Terminal Command Palette | official page | 2026-12-01 | MG-401 |
| S760 | QSplitter Class (Qt 6) | official page | 2026-12-01 | MG-402 |
| S761 | Screen sizes and breakpoints for responsive design (Windows apps) | official page | 2026-12-01 | MG-402 |
| S762 | Icons in Windows apps | official page | 2026-12-01 | MG-403 |
| S763 | QIconEngine Class (Qt 6) | official page | 2026-12-01 | MG-403 |
| S764 | UPSERT (SQLite SQL language) | official page | 2026-12-01 | MG-404 |
| S765 | Store and retrieve settings and other app data (Windows apps) | official page | 2026-12-01 | MG-404 |
| S766 | Positioning Objects on Multiple Display Monitors (Win32 apps) | official page | 2026-12-01 | MG-405 |
| S767 | QScreen Class (Qt 6) | official page | 2026-12-01 | MG-405 |
| S730 | git-switch documentation (DESCRIPTION, OPTIONS --merge and --disc... | official page | 2026-12-01 | MG-382 |
| S731 | git-diff documentation (OPTIONS -M/--find-renames similarity index) | official page | 2026-12-01 | MG-383 |
| S732 | git-merge-file documentation (DESCRIPTION, OPTIONS) | official page | 2026-12-01 | MG-384 |
| S733 | Visual Studio Code documentation: Merge conflicts (3-way merge ed... | official page | 2026-12-01 | MG-385 |
| S734 | git-revert documentation (DESCRIPTION, EXAMPLES) | official page | 2026-12-01 | MG-386 |
| S740 | Claude API errors (HTTP errors; Retries) | official page | 2026-12-01 | MG-372 |
| S741 | RFC 9110 HTTP Semantics, section 9.2.2 Idempotent Methods | official page | 2026-12-01 | MG-372 |
| S742 | Timeouts, retries, and backoff with jitter (Amazon Builders' Libr... | official page | 2026-12-01 | MG-372 |
| S743 | File Locking And Concurrency In SQLite Version 3 | official page | 2026-12-01 | MG-373 |
| S744 | Event Sourcing | official page | 2026-12-01 | MG-374 |
| S745 | Writing effective tools for agents - with agents | official page | 2026-12-01 | MG-375 |
| S750 | PROCESS_MEMORY_COUNTERS_EX structure (psapi.h) | official page | 2026-12-01 | MG-542 |
| S751 | GetSystemTimes function (processthreadsapi.h) | official page | 2026-12-01 | MG-542 |
| S752 | Standard MIDI File (SMF) Format Description (fdd000119) | official page | 2026-12-01 | MG-543 |
| S753 | PCG: A Family of Simple Fast Space-Efficient Statistically Good A... | publisher page | 2026-12-01 | MG-543 |
| S754 | Measure performance with the RAIL model | official page | 2026-12-01 | MG-544, MG-545 |
| S755 | Acquiring high-resolution time stamps | official page | 2026-12-01 | MG-544, MG-545 |
| S756 | Response Times: The 3 Important Limits | official page | 2026-12-01 | MG-545 |
| S757 | QCoreApplication Class (Qt 6): sendEvent and postEvent | official page | 2026-12-01 | MG-545 |
| S758 | EXPLAIN QUERY PLAN | official page | 2026-12-01 | MG-546 |
| S759 | The SQLite Query Optimizer Overview | official page | 2026-12-01 | MG-546 |
| S770 | ALTER TABLE | official page | 2026-12-01 | MG-352 |
| S771 | APPNOTE.TXT - .ZIP File Format Specification, version 6.3.10 | official page | 2026-12-01 | MG-353, MG-354 |
| S772 | Naming Files, Paths, and Namespaces | official page | 2026-12-01 | MG-354 |
| S773 | A better zip bomb | abstract | 2026-12-01 | MG-354 |
| S774 | Recommendation for Password-Based Key Derivation: Part 1: Storage... | abstract | 2026-12-01 | MG-355 |
| S780 | Keyboard accessibility - Windows apps | official page | 2026-12-01 | MG-539 |
| S781 | Understanding Success Criterion 2.1.2: No Keyboard Trap (WCAG 2.2) | official page | 2026-12-01 | MG-539, MG-541 |
| S782 | Understanding Success Criterion 1.3.3: Sensory Characteristics (W... | official page | 2026-12-01 | MG-539 |
| S783 | Contrast themes - Windows apps | official page | 2026-12-01 | MG-540 |
| S784 | Change color contrast in Windows | official page | 2026-12-01 | MG-540 |
| S785 | QEvent Class (Qt 6): QEvent::ShortcutOverride | official page | 2026-12-01 | MG-541 |
| S790 | Non-Determinism of "Deterministic" LLM Settings | abstract | 2026-12-01 | MG-494 |
| S791 | Idempotent requests (Stripe API reference) | official page | 2026-12-01 | MG-494 |
| S792 | Events and Event History (Temporal documentation) | official page | 2026-12-01 | MG-494 |
| S793 | Parallel tool use (Claude Platform documentation) | official page | 2026-12-01 | MG-496 |
| S794 | Mocks Aren't Stubs | official page | 2026-12-01 | MG-496 |
| S768 | QSettings Class (Qt 6) | official page | 2026-12-01 | MG-406 |
| S769 | QMainWindow Class (Qt 6) | official page | 2026-12-01 | MG-406 |
| S800 | Prompting best practices: Structure prompts with XML tags (Claude... | official page | 2026-12-01 | MG-447, MG-449 |
| S801 | Naming Files, Paths, and Namespaces (Win32 apps) | official page | 2026-12-01 | MG-448 |
| S802 | Trojan Source: Invisible Vulnerabilities | abstract | 2026-12-01 | MG-449 |
| S803 | UTS #55: Unicode Source Code Handling (Version 2, Revision 5) | official page | 2026-12-01 | MG-449 |
| S804 | Right to erasure (UK GDPR guidance) | official page | 2026-12-01 | MG-450 |
| S805 | SQL Language Expressions: The LIKE, GLOB, REGEXP, MATCH, and extr... | official page | 2026-12-01 | MG-450 |
| S806 | Designing Creative AI Partners with COFI: A Framework for Modelin... | abstract | 2026-12-01 | MG-451 |
| S807 | People + AI Guidebook: Explainability + Trust | official page | 2026-12-01 | MG-451 |
| S810 | Preventing User Errors: Avoiding Conscious Mistakes | official page | 2026-12-01 | MG-452 |
| S811 | Ableton Live 12 Reference Manual: MIDI Tools | official page | 2026-12-01 | MG-453 |
| S812 | Reviewing proposed changes in a pull request (GitHub Docs) | official page | 2026-12-01 | MG-454 |
| S813 | Language Models Don't Always Say What They Think: Unfaithful Expl... | abstract | 2026-12-01 | MG-455 |
| S814 | PROV-DM: The PROV Data Model | official page | 2026-12-01 | MG-456 |
| S815 | QThreadPool Class (Qt 6) | official page | 2026-12-01 | MG-547 |
| S816 | Threads and QObjects (Qt 6) | official page | 2026-12-01 | MG-547 |
| S817 | TerminateThread function (processthreadsapi.h) | official page | 2026-12-01 | MG-547 |
| S818 | Memory Limits for Windows and Windows Server Releases | official page | 2026-12-01 | MG-548 |
| S819 | Detecting the Remote Desktop Services environment | official page | 2026-12-01 | MG-549 |
| S820 | QSpinBox Class (Qt Widgets, Qt 6 documentation) | official page | 2026-12-01 | MG-457 |
| S821 | User Control and Freedom (Usability Heuristic #3) | official page | 2026-12-01 | MG-459 |
| S822 | Guidelines for progress controls - Windows apps | official page | 2026-12-01 | MG-460 |
| S823 | Confirmation Dialogs Can Prevent User Errors (If Not Overused) | official page | 2026-12-01 | MG-461 |
| S830 | People + AI Guidebook: Errors + Graceful Failure | official page | 2026-12-01 | MG-462 |
| S831 | Token counting (Claude Platform documentation) | official page | 2026-12-01 | MG-463 |
| S832 | Confirmation Dialogs Can Prevent User Errors (If Not Overused) | official page | 2026-12-01 | MG-464 |
| S833 | Understanding SC 4.1.3: Status Messages (Level AA), WCAG 2.2 | official page | 2026-12-01 | MG-465 |
| S840 | HAX Toolkit Guideline 1: Make clear what the system can do | official page | 2026-12-01 | MG-467 |
| S841 | Cards: UI-Component Definition | official page | 2026-12-01 | MG-468 |
| S842 | HAX Toolkit Guideline 11: Make clear why the system did what it did | official page | 2026-12-01 | MG-468, MG-471 |
| S843 | Guidelines for progress controls (Windows apps) | official page | 2026-12-01 | MG-469 |
| S844 | Understanding Success Criterion 2.5.8: Target Size (Minimum) (WCA... | official page | 2026-12-01 | MG-470 |
| S845 | IPTC Photo Metadata User Guide: Applying Metadata to AI-generated... | official page | 2026-12-01 | MG-471 |
| S850 | People + AI Guidebook: Explainability + Trust | official page | 2026-12-01 | MG-472 |
| S851 | Visual Studio Code documentation: Code navigation and editing (Er... | official page | 2026-12-01 | MG-472 |
| S852 | PROV-O: The PROV Ontology | official page | 2026-12-01 | MG-473 |
| S853 | About merge conflicts (GitHub Docs) | official page | 2026-12-01 | MG-474 |
| S854 | About pull request reviews (GitHub Docs) | official page | 2026-12-01 | MG-475 |
| S855 | Event Sourcing pattern (Azure Architecture Center) | official page | 2026-12-01 | MG-476 |
| S860 | Search User Interfaces, Chapter 8: Integrating Navigation with Se... | full text | 2026-12-01 | MG-477 |
| S861 | Understanding Success Criterion 4.1.3: Status Messages (WCAG 2.2) | official page | 2026-12-01 | MG-477 |
| S862 | DAGs: Control Flow - Trigger Rules and Branching (Apache Airflow ... | official page | 2026-12-01 | MG-478 |
| S863 | Using jobs in a workflow: Defining prerequisite jobs (GitHub Docs... | official page | 2026-12-01 | MG-478 |
| S864 | The Power of Defaults | official page | 2026-12-01 | MG-479 |
| S866 | TestCoverage | official page | 2026-12-01 | MG-480 |
| S867 | Qt Test Overview (Qt 6 documentation) | official page | 2026-12-01 | MG-481 |
| S870 | git-log: show commit logs | official page | 2026-12-01 | MG-387 |
| S871 | Pro Git, section 5.3 Distributed Git - Maintaining a Project | official page | 2026-12-01 | MG-388 |
| S872 | SQLite: VACUUM | official page | 2026-12-01 | MG-389 |
| S873 | git-gc: cleanup unnecessary files and optimize the local repository | official page | 2026-12-01 | MG-389 |
| S874 | git-bundle: move objects and refs by archive | official page | 2026-12-01 | MG-390 |
| S880 | Filters vs. Facets: Definitions | official page | 2026-12-01 | MG-497 |
| S881 | git-diff Documentation (--color-moved) | official page | 2026-12-01 | MG-498 |
| S882 | Staging and committing changes (Review changes with the diff editor) | official page | 2026-12-01 | MG-499 |
| S883 | Recommendation ITU-R BS.1770: Algorithms to measure audio program... | full text | 2026-12-10 | MG-500 |
| S884 | Pre-Roll and Post-Roll (WaveLab Cast 2 help) | official page | 2026-12-01 | MG-501 |
| S890 | Evaluation of measurement data - Guide to the expression of uncer... | full text | 2026-12-01 | MG-502 |
| S891 | Web Annotation Data Model | official page | 2026-12-01 | MG-503 |
| S892 | Deep reinforcement learning from human preferences | abstract | 2026-12-01 | MG-504 |
| S893 | AI Chains: Transparent and Controllable Human-AI Interaction by C... | abstract | 2026-12-01 | MG-505 |
| S894 | The Use of MMR, Diversity-Based Reranking for Reordering Document... | full text | 2026-12-01 | MG-506 |
| S900 | git-branch: list, create, or delete branches | official page | 2026-12-01 | MG-507 |
| S901 | Logic Pro 10.1 Help: Create and save comps | official page | 2026-12-01 | MG-508 |
| S902 | git-add: add file contents to the index (patch mode) | official page | 2026-12-01 | MG-508 |
| S903 | User Control and Freedom (Usability Heuristic #3) | official page | 2026-12-01 | MG-509 |
| S904 | RFC 8493: The BagIt File Packaging Format (V1.0) | full text | 2026-12-01 | MG-510 |
| S905 | CreateHardLinkW function (winbase.h) | official page | 2026-12-01 | MG-510 |
| S906 | Human-Centered Artificial Intelligence: Reliable, Safe & Trustworthy | abstract | 2026-12-01 | MG-511 |
| S910 | Terminating a Process (Win32 apps) | official page | 2026-12-01 | MG-558, MG-559, MG-560, MG-561, MG-562 |
| S911 | Crash-Only Software | abstract | 2026-12-01 | MG-558, MG-559, MG-560 |
| S912 | Torturing Databases for Fun and Profit | abstract | 2026-12-01 | MG-558, MG-561, MG-562 |
| S913 | ARIES: A Transaction Recovery Method Supporting Fine-Granularity ... | bibliographic record | 2026-12-01 | MG-561 |
| S920 | How AccessCheck Works | official page | 2026-12-01 | MG-563 |
| S921 | Database File Format (section 4, The Write-Ahead Log) | official page | 2026-12-01 | MG-564 |
| S922 | Finding and Reproducing Heisenbugs in Concurrent Programs | full text | 2026-12-01 | MG-565 |
| S923 | A Randomized Scheduler with Probabilistic Guarantees of Finding Bugs | abstract | 2026-12-01 | MG-565 |
| S924 | Regulation (EU) 2016/679 (General Data Protection Regulation), Ar... | full text | 2026-12-01 | MG-566 |
| S925 | Single File Database | official page | 2026-12-01 | MG-567 |
| S930 | 10 Things To Know About Task Times | official page | 2026-12-01 | MG-552 |
| S931 | Success Rate: The Simplest Usability Metric | official page | 2026-12-01 | MG-552 |
| S932 | Local-first software: you own your data, in spite of the cloud | full text | 2026-12-01 | MG-553 |
| S933 | Flexibility and Efficiency of Use (Usability Heuristic #7) | official page | 2026-12-01 | MG-554 |
| S940 | ctest(1) command-line reference | official page | 2026-12-01 | MG-570 |
| S941 | SKIP_RETURN_CODE test property | official page | 2026-12-01 | MG-570 |
| S942 | gh run view | official page | 2026-12-01 | MG-570 |
| S970 | Qt for Windows - Deployment | official page | 2026-12-01 | MG-579 |
| S971 | Redistribute Visual C++ Files | official page | 2026-12-01 | MG-579 |
| S972 | Windows Sandbox | official page | 2026-12-01 | MG-579 |
| S990 | List Models (Claude API reference) | official page | 2026-12-01 | MG-583, MG-587, MG-588, MG-590, MG-591 |
| S991 | Get a Model (Claude API reference) | official page | 2026-12-01 | MG-583, MG-588, MG-590 |
| S992 | Context windows (Claude Platform documentation) | official page | 2026-12-01 | MG-583, MG-588, MG-590 |
| S993 | Effort (Claude Platform documentation) | official page | 2026-12-01 | MG-583, MG-588 |
| S994 | LM Studio REST API: List models (GET /api/v1/models) | official page | 2026-12-01 | MG-583, MG-589 |
| S995 | Command Palette (VS Code extension UX guidelines) | official page | 2026-12-01 | MG-583, MG-598 |
| S996 | Walkthroughs (VS Code extension UX guidelines) | official page | 2026-12-01 | MG-583, MG-599, MG-603 |
| S997 | Views (VS Code extension UX guidelines), including Welcome views | official page | 2026-12-01 | MG-583, MG-584, MG-597, MG-599, MG-605 |
| S998 | User interface (Visual Studio Code documentation) | official page | 2026-12-01 | MG-583, MG-584, MG-597, MG-598 |
| S999 | Custom layout (Visual Studio Code documentation) | official page | 2026-12-01 | MG-583, MG-584, MG-596, MG-597 |
| S1000 | Onboarding Tutorials vs. Contextual Help | official page | 2026-12-01 | MG-583, MG-599, MG-603, MG-605 |
| S1001 | Mobile-App Onboarding: An Analysis of Components and Techniques | official page | 2026-12-01 | MG-583, MG-586, MG-606 |
| S1002 | Errors + Graceful Failure (People + AI Guidebook) | official page | 2026-12-01 | MG-583, MG-586, MG-590, MG-592, MG-595 |
| S1003 | Onboarding (Apple Human Interface Guidelines) | official page | 2026-12-01 | MG-583, MG-585, MG-586, MG-599, MG-603, MG-606 |
| S1004 | Tab View (Windows apps design guidance) | official page | 2026-12-01 | MG-583, MG-596, MG-597, MG-608 |
| S1005 | Teaching tips (Windows apps design guidance) | official page | 2026-12-01 | MG-583, MG-599, MG-603, MG-605 |
| S1006 | Bitwig Studio User Guide: The Window Body | official page | 2026-12-01 | MG-583, MG-584, MG-597 |
| S1007 | Bitwig Studio User Guide: The Window Footer | official page | 2026-12-01 | MG-583, MG-584, MG-597 |
| S1008 | A Survey of Software Learnability: Metrics, Methodologies and Guidelines | abstract | 2026-12-01 | MG-583, MG-584, MG-597, MG-598, MG-602, MG-607 |
| S1009 | Mental Models (People + AI Guidebook) | official page | 2026-12-01 | MG-583, MG-584, MG-585, MG-586, MG-592, MG-602, MG-604 |
| S1030 | List Models | official page | 2026-12-01 | MG-587, MG-588 |
| S1031 | Claude API errors | official page | 2026-12-01 | MG-587 |
| S1032 | Models overview | official page | 2026-12-01 | MG-588 |
| S1033 | Effort | official page | 2026-12-01 | MG-588 |
| S1040 | List Models (LM Studio REST API v1) | official page | 2026-12-01 | MG-589 |
| S1041 | REST API v0 (LM Studio) | official page | 2026-12-01 | MG-589 |
| S1042 | Understanding Success Criterion 4.1.3: Status Messages | official page | 2026-12-01 | MG-590 |
| S1043 | CredDeleteW function (wincred.h) | official page | 2026-12-01 | MG-591 |
| S1060 | Menus and context menus - Windows apps | official page | 2026-12-01 | MG-594 |
| S1061 | QContextMenuEvent Class | official page | 2026-12-01 | MG-594 |
| S1062 | HAX Toolkit Design Library: Guidelines for Human-AI Interaction (... | official page | 2026-12-01 | MG-594, MG-595 |
| S1063 | QStatusBar Class | official page | 2026-12-01 | MG-595 |
| S1064 | Visibility of System Status (Usability Heuristic #1) | official page | 2026-12-01 | MG-595 |
| S1065 | Guidelines for progress controls - Windows apps | official page | 2026-12-01 | MG-595 |
| S1100 | ComposerX: Multi-Agent Symbolic Music Composition with LLMs | abstract | 2026-12-02 | MG-614 |
| S1101 | MuseCoco: Generating Symbolic Music from Text | abstract | 2026-12-02 | MG-619, MG-625, MG-637 |
| S1102 | CoComposer: LLM Multi-agent Collaborative Music Composition | abstract | 2026-12-02 | MG-614 |
| S1103 | ByteComposer: a Human-like Melody Composition Method based on Lan... | abstract | 2026-12-02 | MG-633 |
| S1104 | ChatMusician: Understanding and Generating Music Intrinsically with LLM | abstract | 2026-12-02 | MG-628 |
| S1105 | Can LLMs "Reason" in Music? An Evaluation of LLMs' Capability of ... | abstract | 2026-12-02 | MG-613, MG-628 |
| S1106 | Exploring GPT's Ability as a Judge in Music Understanding | abstract | 2026-12-02 | MG-625 |
| S1107 | CSyMR: Benchmarking Compositional Music Information Retrieval in ... | abstract | 2026-12-02 | MG-626, MG-627 |
| S1108 | Libretto: Giving LLM Agents a Sense of Musical Structure | abstract | 2026-12-02 | MG-613, MG-619, MG-622 |
| S1109 | Self-Refine: Iterative Refinement with Self-Feedback | abstract | 2026-12-02 | MG-625 |
| S1110 | Large Language Models Cannot Self-Correct Reasoning Yet | abstract | 2026-12-02 | MG-625 |
| S1111 | The algorithmic nature of song-sequencing: statistical regulariti... | abstract | 2026-12-02 | MG-629 |
| S1112 | An album is a story: Feature arcs in sequences of tracks | abstract | 2026-12-02 | MG-629, MG-630 |
| S1113 | Automatic Album Sequencing | abstract | 2026-12-02 | MG-629 |
| S1114 | Hooked: A Game for Discovering What Makes Music Catchy | abstract | 2026-12-02 | MG-615, MG-623, MG-632 |
| S1115 | Corpus Analysis Tools for Computational Hook Discovery | abstract | 2026-12-02 | MG-623 |
| S1116 | On Repeat: How Music Plays the Mind | publisher page | 2026-12-02 | MG-615, MG-630 |
| S1117 | Judging LLM-as-a-Judge with MT-Bench and Chatbot Arena | abstract | 2026-12-02 | MG-631 |
| S1118 | Large Language Models are not Fair Evaluators | abstract | 2026-12-02 | MG-631 |
| S1119 | Judging the Judges: A Systematic Study of Position Bias in LLM-as-a-Judge | abstract | 2026-12-02 | MG-631 |
| S1120 | The melodic-harmonic 'divorce' in rock | abstract | 2026-12-02 | MG-620, MG-621, MG-623, MG-635 |
| S1121 | Statistical Analysis of Harmony and Melody in Rock Music | bibliographic record | 2026-12-02 | MG-623, MG-635 |
| S1122 | MM algorithms for generalized Bradley-Terry models | abstract | 2026-12-02 | MG-632 |
| S1123 | sccache - Shared Compilation Cache (README) | official page | 2026-12-02 | MG-639 |
| S1124 | <LANG>_COMPILER_LAUNCHER (target property) | official page | 2026-12-02 | MG-639 |
| S1125 | CMAKE_MSVC_DEBUG_INFORMATION_FORMAT | official page | 2026-12-02 | MG-639 |
| S1126 | Qwen3.8-27B model card (thinking control) | official page | 2026-12-02 | MG-625, MG-642 |
| S1127 | Batch processing (Message Batches API) | official page | 2026-12-02 | MG-633 |
| S1128 | How-to guides (Diataxis) | official page | 2026-12-02 | MG-640 |
| S1250 | Lo-fi Today | full text | 2026-12-03 | MG-635 |
| S1251 | Beats to Relax/Study To: Contradiction and Paradox in Lofi Hip Hop | abstract | 2026-12-03 | MG-635 |
| S1252 | Swing Rhythm in Classic Drum Breaks From Hip-Hop's Breakbeat Canon | abstract | 2026-12-03 | MG-635 |
| S1253 | Shaping rhythm: timing and sound in five groove-based genres | full text | 2026-12-03 | MG-635 |
| S1254 | Visualizing trap beats with the Groove Pizza | official page | 2026-12-03 | MG-635 |
| S1255 | Good things come in threes: triplet flow in recent hip-hop music | abstract | 2026-12-03 | MG-635 |
| S1256 | Reverse Extensions and Multi-Layered Experiences of Harmony in Drake's Harmonic Loops | abstract | 2026-12-03 | MG-635 |
| S1257 | Embracing Ambiguity in the Analysis of Form in Pop/Rock Music, 1982-1991 | full text | 2026-12-03 | MG-635 |
| S1258 | A corpus analysis of rock harmony | abstract | 2026-12-03 | MG-635 |
| S1259 | What Is a Paraphrase? | full text | 2026-12-05 | MG-713 |
| S1260 | Pitch Distributions in Melodies and Harmonies of Major and Minor Keys (key-finding profiles) | bibliographic record | 2026-12-06 | MG-876 |

## URL equivalences

Plan URLs in the section-3 table that differ from the registered URL of the same document. All other plan URLs equal
a registered URL (ignoring scheme, `www.`, trailing slash and fragment) or the `https://doi.org/` form of a registered
DOI (Amershi et al. via S310).

| Plan URL | Source | Reason |
|---|---|---|
| (https://research.google/pubs/ai-song-contest-human-ai-co-creation-in-songwriting/) | S326 | Google Research publication record of the same paper; the register cites the arXiv full text. The record was re-read on 2026-11-30 and confirms 13 teams and 61 participants. |
| (https://support.apple.com/en-lamr/guide/logicpro/lgcpa158ef77/10.7/mac/11.0) | S322 | Locale and version-pinned (10.7) URL of the same Apple article; it now redirects to the current Logic Pro 13.0 guide recorded in S322. Automated fetches of this URL returned navigation only (two more retries in MG-316); the content was read by the lead in a browser. |

## Primary music co-creation studies

Empirical studies of people making music with a generative AI system. Studies that share authors (Huang, Cai, Louie,
Terry: S326, S327, S328, S332) are not fully independent; see finding R-06.

| Source | Study design | Population | What it supports |
|---|---|---|---|
| S326 | Post-contest survey with inductive thematic analysis (full text) | 13 teams, 61 participants of the 2020 AI Song Contest | Modular per-part generation, generate-and-curate, need for steerable and decomposable tools |
| S327 | Needfinding plus summative comparison of a steering interface (abstract only) | Novice composers (sample not verified) | Scoped steering and a bounded set of alternatives; overload from unbounded generation |
| S328 | Qualitative lab study of pairs composing with and without AI (abstract only) | 30 participants in 15 pairs | AI output as a discardable starting point and social safety net |
| S329 | Iterative design with several user studies (abstract only) | 104 video creators across studies | Conditioning on the user's own example material; partial regeneration |
| S330 | Exploratory case studies with thematic analysis (abstract only) | Music creators; number of cases not verified | Choice of what to delegate; ethical and provenance concerns |
| S331 | Mixed-methods field study, SUS, adapted CSI and TAM (full text of the arXiv version) | 18 hobbyist and professional composers in a DAW | Desire for far more control than one generation parameter; repeated regeneration and curation |
| S332 | Within-subjects composer study plus crowdsourced listener study (full text of the preprint) | Composers, largely non-musicians; online listeners | Section-wise steering raises ownership and control; model and interface improvements are complementary |
| S456 | Single-session user study, questionnaires and semi-structured interviews (full text) | 17 music producers | Need for explicit tempo, key and length control, partial re-generation and editing in the editor |
| S457 | Four-week ecological evaluation with journals, logs and interviews (full text) | 8 practising musicians | User-seeded material, harvesting fragments, ownership through effort |

## Decision map

Each row: decision (paraphrasing the approved plan), the sources it rests on, a falsifiable test hypothesis and the
owning features. D-301..D-313 correspond one-to-one to the 13 rows of the section-3 table. A decision whose sources
are vendor documentation rests on documented intent, not on usability evidence.

| ID | Decision | Sources | Test hypothesis | Owners |
|---|---|---|---|---|
| D-301 | Set expectations, show scope, support correction, dismissal, control and granular feedback for every AI action | S310, S311, S312 | Start, revise, reject, pause and recover journeys each reach their end state with the scope and status visible at every step; a consent or status test fails if any AI result is applied without an explicit user action | MG-304, MG-459, MG-486 |
| D-302 | Visibility of status, familiar language, error prevention, undo and progressive disclosure across the studio | S313, S314, S380, S381 | A heuristic review using the 10 heuristics plus the complex-application guidance finds no severity-3 or 4 problem left unassigned to a feature, and the click/task baseline does not regress | MG-305, MG-309, MG-314 |
| D-303 | Preserve creative control: generate alternatives, iterate with audition and editing | S326 | A candidate can be generated for one track and bar range, auditioned A/B and edited before approval; the owner walkthrough is reported separately and is not proof of usability | MG-307, MG-457, MG-500 |
| D-304 | Multi-clip style editing with an active layer, focus mode, audition and visible ghost layers | S320 | With several tracks shown, edits affect only the active track unless explicit multitrack mode is on | MG-306, MG-413, MG-412 |
| D-305 | Active part scope and explicit multi-part editing conventions | S321 | Hit testing on an overlapping note of a non-active track does not select it by default; explicit mode selects it | MG-306, MG-414, MG-415 |
| D-306 | Named alternatives and restore without losing the original; bounded backups, revert with confirmation, main line never removed | S322 | Restoring a version creates a new revision and the previous head remains reachable; deleting the main branch is refused; automatic backups are bounded | MG-380, MG-386, MG-389 |
| D-307 | Colour plus noncolour cues, keyboard operability and contrast as desktop design targets, not a conformance claim | S335, S388, S336, S389 | Every token pair meets its contrast target; each colour-coded state also has a pattern, outline, icon or text; no document claims WCAG conformance | MG-308, MG-532, MG-533 |
| D-308 | QAccessible interfaces and an accessible equivalent note list for the custom-painted piano roll | S337, S338, S340 | Every note in the roll is reachable and editable through the accessible note list with a keyboard only; UI Automation exposes names and roles | MG-529, MG-530 |
| D-309 | Shared scene and render backend, viewport-relative drawing, optional GPU acceleration | S450, S451, S452 | The raster backend renders the 100k-note fixture within the documented targets on the reference host or the shortfall is reported; the accelerated backend produces equivalent hit-test results | MG-407, MG-411, MG-429 |
| D-310 | QRhiWidget is research only: newer Qt and limited QRhi compatibility; not mandated | S453, S465 | The piano roll builds and runs on the Qt 6.5 baseline without QRhi headers; the render ADR lists the supported Qt matrix | MG-407 |
| D-311 | Local transaction durability with WAL and synchronous FULL; consistent backups that include committed WAL data | S360, S361, S363 | Effective pragmas read back as wal/FULL/foreign_keys=1; a backup taken while WAL holds committed frames restores them; fault-injection crashes lose no acknowledged transaction | MG-337, MG-323, MG-347 |
| D-312 | Encrypt optional redacted transcripts with user-scope DPAPI; not portable | S454 | Decryption fails for another Windows user or altered entropy; archives exclude transcripts by default; there is no plaintext fallback | MG-491, MG-355 |
| D-313 | Distinguish local saving from remote retention; no blanket zero-retention promise | S414 | Consent and privacy text name the provider and applicable terms and contain no zero-retention promise; payload review shows exactly what leaves the machine | MG-495, MG-486, MG-487 |
| D-314 | Research yields decisions: 40+ verified sources, at least five primary music co-creation studies, every entry with limits | S326, S327, S328, S329, S330, S331, S332, S456, S457 | The review gate check fails if verified sources, distinct URLs or co-creation studies drop below threshold or any entry lacks limits | MG-316, MG-307 |
| D-315 | Original UI assets and independently implemented patterns; no copied commercial UI, artwork or music; licences reviewed without clearance claims | S364, S320, S325 | Research notes contain the no-copy statement and the register contains no clearance wording; design assets are original files in the repository | MG-306, MG-312 |
| D-401 | One shared project, transport, selection, history and command dispatcher behind five workspaces and two presentation levels | S381, S314, S382, S383 | Switching workspace or presentation level never changes the score, selection or undo history; every command is reachable from the dispatcher | MG-392, MG-393, MG-394, MG-395 |
| D-402 | The global header always shows song/version, durable revision, saved/saving/failed state, provider status and draft vs accepted | S398, S313, S310 | Every state change of the save pipeline is reflected in the header within one UI update; a draft is never labelled accepted | MG-397, MG-400 |
| D-403 | Show actual task counts and states, never invented progress or ETA | S463, S398 | Progress views expose only counts of tasks per real state; no percentage or ETA appears unless computed from completed tasks | MG-400, MG-469 |
| D-404 | Error banners state what is safe, what remains unsaved and what to do | S396, S397, S313 | Every save, provider and recovery error message in the catalogue has the four parts and no blame wording | MG-313, MG-537, MG-350 |
| D-405 | Keep generator catalogue, evaluation, MGL editor, library, extensions and diagnostics reachable through advanced views; hiding docks removes no feature | S381, S315 | The capability map shows every baseline feature reachable from the new shell | MG-309, MG-399 |
| D-406 | Accessible names, keyboard navigation, visible focus, contrast, DPI, reduced motion, theme and colour-blind palettes | S335, S337, S339, S341, S342, S390, S391 | Tab traversal reaches every control without traps; focus is visible; track palette pairs stay distinguishable under simulated colour-vision deficiency | MG-527, MG-528, MG-534, MG-536 |
| D-407 | Layered piano roll: all tracks visible, active track in front, ghosted context, optional explicit multitrack editing | S320, S321, S323, S324, S325 | With N tracks visible only the active track accepts edits by default; turning on multitrack mode is visible and reversible | MG-409, MG-412, MG-413, MG-414 |
| D-408 | Track colour follows stable track IDs; locks, proposals and selection also use patterns, outlines, icons or text | S335, S389, S390 | Reordering tracks does not change their colours; each state remains identifiable in a greyscale render | MG-410, MG-532 |
| D-409 | Hit testing limited to the active track by default; overlap selection and explicit bulk editing | S320, S321, S324 | A click on overlapping notes of two tracks selects only the active track's note; an explicit overlap chooser lists both | MG-413, MG-415 |
| D-410 | Proposal overlays are read-only until an approved patch; before/after compared in synchronized rolls and audio | S310, S326, S327 | Editing gestures on overlay notes are refused; approval applies exactly the previewed patch as one revision | MG-427, MG-498, MG-499 |
| D-411 | One gesture commits one edit; drag state is transient with no database write per mouse event | S313, S324, S376 | A drag with hundreds of mouse events produces exactly one revision and one transaction; view changes create none | MG-421, MG-342 |
| D-412 | Shared scene and interval index, offscreen culling, batched rectangles, cached grid and labels; no per-note widgets | S450, S452 | Paint cost on the stress fixture scales with visible notes, not total notes; widget count is independent of note count | MG-411, MG-430, MG-543 |
| D-413 | Software rendering fully functional including remote desktop; acceleration optional | S465, S452, S451 | With acceleration disabled or software GL forced every piano-roll feature passes its tests; remote-desktop behaviour is recorded as separate manual evidence | MG-549, MG-429 |
| D-414 | The UI thread only paints and handles input; provider and generation work run elsewhere | S366, S402, S463 | While a slow provider or generation job runs, input feedback stays within the 100 ms target | MG-547, MG-545 |
| D-415 | Quantitative design targets (16.7 ms p95 visible rendering, 33 ms fallback, 100 ms input feedback) are targets reported with hardware and variance, not observed facts | S463, S450 | Benchmarks report p95 and variance with the actual host; a missed target is reported, not hidden | MG-542, MG-544, MG-545 |
| D-501 | The workspace service is the single source of truth; music, MGL and orchestration contracts stay Qt-free; storage is a separate adapter | S375, S365, S366 | The core-only build links no Qt or network library; GUI, CLI and MCP read and write through the same service contract | MG-317, MG-322, MG-336 |
| D-502 | One serialized writer per workspace, thread-owned connections, immutable published read models | S366, S376, S360 | Concurrent writers are serialized in submission order and readers never observe a partially applied revision | MG-324, MG-326 |
| D-503 | A project lock makes a second instance read-only | S374, S360 | A second process opening the same workspace gets read-only mode and cannot commit | MG-325 |
| D-504 | An exact revision token over score, AST, constraints, locks and stable IDs plus a sequence number; content-addressed blobs | S370, S371, S372, S373 | Equal canonical content yields equal hashes across runs; an A-B-A change is detected by the sequence | MG-320, MG-321 |
| D-505 | Manual edits, locks, MGL compile, undo, agent patches, merges and approvals share one compare-and-commit path; plans are marked detached instead of silently recompiled | S376, S360 | A stale base revision is rejected on every entry point; a manual edit not representable in the plan marks the plan detached | MG-322, MG-338, MG-366 |
| D-506 | Workspace directory with a database plus a single-file portable archive; MIDI, JSON and WAV are derivatives; library is a rebuildable index | S375, S374 | Deleting the library index and rebuilding it loses nothing; exports never become a second master | MG-317, MG-334, MG-353 |
| D-507 | Schema with constraints, indices, foreign keys, strict typing, quotas and versioned migrations | S362, S377, S361, S369 | foreign_key_check and integrity_check pass after every migration test; a constraint violation aborts the transaction | MG-319, MG-352 |
| D-508 | Store opaque provider profile IDs, never credentials | S458, S405 | A scan of the database, archive and logs finds no key-shaped secret, account e-mail or user-profile path | MG-483, MG-319 |
| D-509 | Commit brief, task, base revision, consent reference, attempt ID and budget reservation before dispatch; a crash around dispatch is uncertain, never assumed unsent | S400, S464 | Killing the process after intent commit and before response marks the attempt uncertain and requires explicit retry | MG-340, MG-341, MG-559 |
| D-510 | Validate the complete response and the musical patch before committing a candidate; raw response optional, musical result mandatory | S464, S400 | Truncated, refused or schema-invalid responses are never committed as candidates and are kept only as safe diagnostics | MG-362, MG-339 |
| D-511 | Approval revalidates against the current revision, locks and dependencies and commits score, plan, graph node, decision and branch head in one transaction | S376, S310 | An approval against a stale revision fails or shows a conflict preview; a crash mid-approval leaves either the old or the new head | MG-338, MG-388, MG-561 |
| D-512 | Gestures commit on completion or after a short debounce; 10-second checkpoints; save failures are sticky and pause paid requests | S396, S398, S459 | With the disk made read-only, the header shows a sticky failure and no new paid request is dispatched | MG-342, MG-343, MG-350 |
| D-513 | WAL, synchronous FULL and foreign keys verified after opening; no hardware-level zero-loss promise; power-cut results reported separately | S360, S361, S362, S459 | The process-kill matrix recovers every acknowledged transaction; documentation contains no hardware-level guarantee | MG-337, MG-351 |
| D-514 | Backups use the online backup API or a consistent snapshot, are verified by hash and integrity check, and are never silently deleted | S363, S361, S368 | A backup taken during writes passes integrity_check and restores to an equal revision hash | MG-347, MG-349 |
| D-515 | Archive import validates paths, symlinks, duplicate names, limits and hashes and always extracts into a new workspace | S369, S371 | Crafted archives with traversal paths, duplicates or hash mismatches are rejected before any file is written | MG-354, MG-567 |
| D-516 | Keep live workspaces on local disks; warn about network shares and sync folders; use the archive for transfer | S374, S459, S368 | Opening a workspace on a network path shows the warning; the archive round-trips between machines | MG-350, MG-572 |
| D-517 | Full DAG of immutable revisions with branches, three-way diff by stable IDs, no automatic merge of conflicts and no history rewriting | S372, S322 | Conflicting edits on two branches produce a conflict preview, never an automatic merge; history is append-only | MG-377, MG-381, MG-384, MG-385 |
| D-518 | Rejected candidates are kept by default; deletion and retention are explicit with a storage quota | S328, S326, S457 | A rejected candidate remains retrievable after restart until explicitly deleted | MG-509, MG-389 |
| D-519 | Transcripts default off; opt-in, redacted, DPAPI-encrypted with TTL and deletion; restoration never needs a transcript | S454 | A workspace with transcripts disabled restores and resumes fully; enabling them writes only ciphertext | MG-491, MG-492 |
| D-520 | Prefer Credential Manager; keep the legacy key file explicitly warned and excluded from workspace and export | S458, S405 | Exports never contain the key file; the legacy option shows a warning each time it is enabled | MG-576, MG-490 |
| D-521 | Hashes cannot replay AI outputs and replay cannot guarantee an equivalent model answer | S403, S406 | Replay results are labelled as new attempts with their own model ID; no test asserts identical model output | MG-390, MG-362 |
| D-522 | Provider retention is separate from local saving; local endpoints may forward data; no blanket privacy guarantee | S414, S461, S419 | Privacy text for each provider kind states where data goes and that provider or local-server settings govern it | MG-495, MG-576 |
| D-523 | Named versions share content; automatic backups are bounded and listed newest first; restore asks for confirmation | S322, S363 | Backup rotation keeps the configured number per branch and never deletes a named version | MG-380, MG-348, MG-386 |
| D-601 | A durable task DAG of roles (plan, foundation, track and section tasks, orchestration, critique, bounded revision, approval) with honest runnable status | S326, S310 | Each of the 20 role profiles is reported as runnable, assigned or skipped; dependencies block dispatch until met | MG-357, MG-358, MG-467 |
| D-602 | Native, Claude or local Qwen selectable per role and per task | S406, S330 | Role and task overrides are persisted and the dispatch records the exact profile and model | MG-484, MG-479 |
| D-603 | Provider handoff reads durable structured musical state, not prior raw conversation | S414, S403 | A task dispatched after restart sends a payload built from the database state; no transcript is required | MG-361, MG-461 |
| D-604 | Context minimization by scope, payload preview, consent, endpoint allowlist, credential redaction and persisted rate, cost and token budgets | S401, S404, S405, S414 | Payload preview equals the bytes sent; requests to non-allowlisted hosts and over-budget requests are refused, also after restart | MG-485, MG-486, MG-487, MG-488 |
| D-605 | All outbound paths use the same factory wrapping transport, consent, privacy, budget, audit and validation | S401, S402 | Every network entry point is constructed by the factory; a static check finds no other network client | MG-482, MG-496 |
| D-606 | No silent remote fallback, background network or account switching; a declined request never picks another remote provider | S310, S400 | Declining consent or a provider error leaves the task paused with explicit choices; no other remote host is contacted | MG-493, MG-462, MG-566 |
| D-607 | Unknown costs are labelled unknown; uncertain outcomes keep a conservative reservation; retries need explicit authorization | S400, S464 | After an uncertain attempt the budget keeps the reservation and the retry button is the only path to a new request | MG-372, MG-485 |
| D-608 | On reopen show pending tasks, provider issues and a Resume action; nothing is sent automatically | S310, S398 | Reopening a workspace with pending tasks performs zero network requests until Resume is chosen | MG-346, MG-370 |
| D-609 | No unrestricted tools or execution of model-generated code; MCP stays local stdio with capability grants and no arbitrary path access | S460 | The MCP bridge opens no socket and rejects tools and paths outside its grants | MG-331 |
| D-610 | Guided, collaborative and autonomous modes; autonomous work stays on a draft branch until the user promotes it; locks always enforced | S310, S327, S328, S330 | In autonomous mode the accepted main branch is unchanged until an explicit promotion; locked notes are never modified | MG-367, MG-368, MG-369 |
| D-611 | Pause or cancel at any time and continue offline or with another provider for unfinished tasks | S310, S463 | Cancel stops new dispatch, keeps completed results and lets unfinished tasks be reassigned | MG-370, MG-371 |
| D-612 | Progress map of tracks by sections, role cards with source provider and model, provenance badges | S398, S330, S463 | Every note change carries a provenance badge; the progress map counts only real task states | MG-468, MG-469, MG-471 |
| D-613 | Findings link to bars; proposed note overlays; A/B audition; accept, reject, revise or accept part of a candidate | S326, S327, S332, S456, S457 | A subset of bars of a candidate can be accepted as one revision; findings navigate to their bars | MG-472, MG-500, MG-505, MG-508 |
| D-614 | Show concise rationale, structured output and tool actions, not purported private reasoning | S310, S464 | Role summaries contain rationale and tool actions only; no field stores or displays hidden reasoning | MG-475, MG-473 |
| D-615 | Symbolic metrics are reported separately from taste and human listening | S331, S332 | Comparison views label metrics as symbolic; no view presents a metric as a listening or quality judgement | MG-502, MG-480 |
| D-616 | Scoped generation with explicit musical constraints and a bounded set of alternatives | S327, S331, S332, S456 | A region request with constraints regenerates only that region and returns at most the configured number of alternatives | MG-453, MG-457 |

## Limitations

- Not a systematic review: sources were chosen to answer the plan's decisions. Search was read-only and limited to
  pages that render as text; several ACM and publisher pages refused automated access.
- Four co-creation studies (S327, S328, S329, S330) are verified at abstract level only; their samples, conditions and
  stated limitations beyond the abstract are not verified and must not be quoted as effect sizes.
- Most HCI sources are heuristics or vendor guidance (S310-S317, S380-S398, S396, S397, S463); they support review
  criteria, not measured usability of MidiGenesis.
- Vendor documentation (Qt, Microsoft, SQLite, Anthropic, LM Studio, DAW manuals) documents intended behaviour of one
  version on one date; living pages (S403, S406, S414, S461, S419, S464) can change without notice.
- S322 (Logic Pro) rests on one browser reading by the lead because automated fetches returned navigation only; it
  covers project alternatives and backups, not note editing.
- The co-creation literature is small-sample, mostly lab or short-session, with many non-expert or novice participants
  and audio-domain tools (S456); generalisation to experienced symbolic composers is uncertain.
- No source justifies the 16.7 ms rendering target specifically; S463 supports 100 ms feedback only. The frame target
  is an engineering choice to be measured (D-415).
- Several automated summaries were produced by a page-reading tool that only read the first 100k characters of long
  pages (S361, S450, S464); unread tails are noted in the entries.

## Contradicting evidence

- Volume of alternatives: S326 reports teams generating large numbers of samples and curating, while S327 reports
  novices overwhelmed by the amount of generated music. Resolution in D-616: bulk generation remains possible but the
  default is a bounded set with scoping and ranking.
- Imperfect output: S457 argues that imperfect, fragmentary outputs encourage active co-creation and ownership, while
  S327 and S331 show users wanting more control and predictability; S457 itself notes the effect may disadvantage
  novices. Resolution: selective acceptance (D-613) plus scoped steering (D-616); no claim about which suits whom.
- GPU acceleration: S450 and S452 present OpenGL painting as accelerated, but S451 documents an extra composition
  step and recommends QOpenGLWindow for speed, S452 says drivers may fall back to software, and S465 shows software GL
  on VMs. Acceleration is therefore not assumed faster (D-309, D-413): it must be benchmarked.
- Durability: S360 and S361 state that WAL with synchronous FULL is durable, while S459 shows durability depends on
  the storage stack honouring flushes (FlushFileBuffers can be disabled on Windows). Resolution in D-513: claim only
  what process-kill and fault-injection tests show; report power-cut separately.
- Privacy of local models: "local" suggests data stays on the machine, but S419 documents serving on the local network
  and S461 says nothing about model-side network access. Resolution in D-522: no blanket privacy guarantee.
- Zero retention: a zero-retention arrangement exists (S414), yet some models require 30-day retention, many features
  are excluded and flagged content may be kept for up to 2 years. Resolution in D-313: no zero-retention promise.
- Control vs simplicity: NN/g progressive disclosure (S381) favours hiding advanced controls, while S331 and S456 show
  musicians wanting many more controls. Resolution in D-401/D-405: two presentation levels with nothing removed.

## Independent review findings

Critical review of the Round 3 entries added by the other research agents (S300-S303, S310-S344, S360-S377,
S380-S398, S400-S406, S410-S419). Severity: high = could support a wrong decision; medium = inflates or misstates evidence;
low = presentation or traceability.

| ID | Sources | Issue | Severity | Resolution |
|---|---|---|---|---|
| R-01 | S313, S380 | Same NN/g article registered twice under two IDs (MG-305 and MG-309), so a raw count overstates distinct evidence | medium | Checker now also counts distinct URLs (96 of 101); both IDs kept because notes cite them; future features should cite S313 |
| R-02 | S335, S388 | WCAG 2.2 registered twice with different verification levels (full text vs official page) | medium | Counted once by URL; S335 is the more complete entry; no rewrite of either |
| R-03 | S343, S395 | Windows contrast-themes page registered twice | low | Counted once by URL; recorded here |
| R-04 | S322 | Was a bibliographic record and could not support any decision; the plan's section-3 row relied on it | high | Two further automated retries in MG-316 failed; the lead read the page in a browser and S322 was upgraded to official page with that provenance stated; D-306 and D-523 now cite it, with D-517 also resting on S372 |
| R-05 | S331 | verified_via presents the 2025 arXiv paper as the IJCAI-23 full text; the arXiv page does not mention IJCAI and its study numbers (18 participants) may differ from the proceedings | medium | Treat numbers as from the arXiv version; claim wording is unchanged because title and authors match; flagged for the MG-307 owner |
| R-06 | S326, S327, S328, S332 | Four of the co-creation studies share authors and one research group, so their agreement is not independent replication | medium | Two independent studies from other groups (S456, S457) added; the co-creation table notes the overlap |
| R-07 | S327, S328, S329, S330 | Abstract-only studies back specific design decisions (for example bounded alternatives); outcomes such as "higher trust" are reported without effect sizes or conditions | medium | Decisions cite them together with a full-text study where possible (D-616 with S331, S332, S456); no effect size is quoted anywhere |
| R-08 | S332 | Composer study participants were largely non-musicians; the decision text applies the result to all composers | low | Limitation already in the entry; D-613 and D-616 do not claim results for experts |
| R-09 | S326 | Register venue says the 21st ISMIR; the Google Research record read on 2026-11-30 says the 20th; the paper was presented at ISMIR 2020 | low | Register value kept (ISMIR 2020); discrepancy recorded, no decision depends on the ordinal |
| R-10 | S339, S393 | S339 is titled for QStyleHints and QAccessibilityHints but its URL is the QAccessibilityHints page; S393 is the QStyleHints page, so the pair overlaps | low | No change needed for decisions; recorded for traceability |
| R-11 | S400, S403, S406 | Provider documentation is used for routing and retry decisions; it says nothing about musical quality and is a living page | low | Decisions using it are limited to protocol behaviour (D-509, D-521, D-602); no quality claim is derived |
| R-12 | AutoCreator section 3, S453 | The plan cites QRhiWidget for Qt 6.8; the class exists since Qt 6.7 | low | The decision (research only under the 6.5 baseline) is unaffected; S453 records the 6.7 origin |
| R-13 | Round 3 notes in docs/lab/engineering/rounds/round3/research | A text search found no wording that presents design intent or automation as user evidence; the evidence-status marker sentence is enforced only for the MG-304..MG-308 notes, and eleven other notes (MG-302, MG-303, MG-309..MG-313, MG-317..MG-321 storage, MG-482..MG-484) do not carry it | low | Recorded for the lead; no other agent's note was rewritten here |
| R-14 | S335, S388, S410 | WCAG 2.2 is now registered three times (MG-308, MG-312, MG-315) | medium | Counted once by URL; future features should cite S335 |
| R-15 | S344, S412 | Accessibility Insights overview registered twice (MG-308, MG-315) | low | Counted once by URL |
| R-16 | S414, S419 | MG-316 had registered the same Anthropic retention and LM Studio settings pages (as S455, S462) in parallel with MG-495 | low | MG-316 withdrew its duplicates before merging and cites S414 and S419; the shared register needs a URL-uniqueness check for new entries |

## Evidence status

No statement in this note is observed MidiGenesis user evidence. The decision map links approved plan decisions to
published sources and to the automated tests that will check them; passing those tests will show the behaviour
exists, not that it is usable or musically good.

<!-- note: MG-337 -->
# MG-337 Durability policy: research notes

Round 3 research note (one file per feature). New sources S550, S551 and S552 are registered in
docs/lab/engineering/research/sources.json and docs/lab/engineering/research/source-register.md; each was read live on 2026-11-30 as a read-only page
fetch. Reused: S360 (WAL), S361 (pragma statements: journal_mode, synchronous), S368 (how to corrupt), S459 (atomic
commit). Claims are paraphrased. Nothing was downloaded or committed.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S361 (reused) | SQLite pragma statements | PRAGMA journal_mode; PRAGMA synchronous | journal_mode returns the mode actually in effect; FULL syncs at the critical moments and in WAL mode makes commits durable; EXTRA is stronger. | Read every setting back and classify the effective values, never the requested ones. | Trust the request (rejected: silent no-op, e.g. an in-memory target stays "memory"). | `test_workspace_durability` memoryTargetRefused |
| S459 (reused) | SQLite atomic commit | Rollback journal commit sequence | The rollback-journal design commits atomically with synced journal and database writes. | A rollback journal with synchronous FULL is an acceptable, explicitly chosen fallback. | Automatic fallback (rejected: hides a behaviour change). | simulatedWalRefusal |
| S550 | SQLite result and error codes | Sections 2 and 6 | The low 8 bits give the primary code (BUSY, IOERR, FULL, CANTOPEN, READONLY). | Typed save failures from primary codes keep the status actionable. | Raw messages (rejected: unstable, may contain paths). | faultAtCommitIsSticky |
| S551 | Microsoft Learn, FlushFileBuffers | Remarks | Writes go to OS buffers first; a flush pushes one file's buffered data to the device; disk caching complicates guarantees. | Claim process-level durability only. | Zero-loss claim (rejected). | limits below |
| S552 | Pillai et al., OSDI 2014 | Abstract | Crash consistency depends on file-system persistence properties that vary; 60 vulnerabilities found in 11 applications. | Rely on one verified transactional engine instead of hand-written multi-file protocols. | Own journal (rejected). | MG-338 fault matrix |

## Decision summary

- Durable: WAL + synchronous FULL/EXTRA + foreign keys on. Fallback: rollback journal DELETE + FULL/EXTRA + foreign keys,
  only with the explicit `allowRollbackFallback` option. Everything else is refused (`ws.store.durability` for the
  journal mode, `ws.store.pragma` for synchronous or foreign keys). Read-only opens report and write nothing.
- Each writable open appends a `durability.verified` event (engine, journal mode, synchronous, foreign keys, class,
  warnings; never the path). UNC paths add a `network_location` warning (pure text check).
- The save status reaches "saved" only from a successful commit result; failures are sticky and make critical
  persistence unavailable until a later commit succeeds.

## Limits (observed vs not claimed)

- Observed on this host: the effective modes through Qt 6.11.1 QSQLITE (SQLite 3.53.0) and a fault injected at the
  final COMMIT statement (test hook) inside one process.
- Not observed and not claimed: power-cut behaviour, drive cache behaviour, network share behaviour, mapped network
  drive letters, cloud-sync folders. The rollback-journal fallback on a real file is reached through a test option
  that simulates a WAL refusal; the in-memory target is the only unsimulated refusal tested.

<!-- note: MG-339 -->
# MG-339 Durable proposal receipt: research notes

Round 3 research note (one file per feature). New sources S554 and S555 are registered in docs/lab/engineering/research/sources.json
and docs/lab/engineering/research/source-register.md (read live on 2026-11-30, read-only page fetches). Reused: S459 (atomic commit),
S553 (SQLite crash testing runs the operation in a child process), S551/S552 (limits). Claims are paraphrased. Nothing
was downloaded or committed.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S554 | Microsoft Learn, TerminateProcess | Remarks | Unconditional exit of all threads; the process cannot prevent it; asynchronous when used on another process. | An external kill at a printed marker reproduces the worst application crash without cleanup. | abort()/exceptions; random kills. | `test_workspace_crash` |
| S555 | Qt 6, QProcess | kill(), terminate(), waitForReadyRead() | kill() uses TerminateProcess on Windows; terminate() is only a polite request. | The test always uses kill(). | terminate(). | `test_workspace_crash` |
| S553 (reused) | How SQLite Is Tested | 3.3 Crash Testing | A child process runs the operation and the parent inspects the database afterwards. | Same structure at application level: the child records, the parent reopens and recovers. | In-process simulation only. | `test_workspace_crash` |

## Observed result (this host, 2026-11-30)

- Kill after the receipt commit: the reopened workspace lists exactly one pending proposal whose candidate id,
  candidate document hash and envelope hash equal the values the child printed before it was killed; the attempt is
  completed with unknown usage; integrity and foreign-key checks pass; recovery changes nothing.
- Kill after validation but before the commit: no candidate exists, the attempt is still dispatched; recovery marks it
  uncertain (task uncertain, one event) and a second recovery changes nothing; no request is sent by recovery.

## Limits

Process kill only (TerminateProcess). No power-cut, drive-cache or file-system ordering behaviour is exercised or
claimed (S551, S552). The child creates the workspace itself and uses a native/test provenance label; no provider was
contacted. Request intent and dispatch are MG-340; the user choice for uncertain requests is MG-341.

<!-- note: MG-351 -->
# MG-351 Power-loss testing: research notes

Round 3 research note (one file per feature). New sources S708 and S709 are registered in docs/lab/engineering/research/sources.json
and docs/lab/engineering/research/source-register.md (read live on 2026-12-01, read-only page fetches). Claims are paraphrased. Nothing
was downloaded or committed. Existing sources reused: S360/S361 (WAL, synchronous FULL), S368 (how to corrupt: drives
that acknowledge unsynced writes), S708 here.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S708 | Microsoft "TerminateProcess function" | Remarks | Unconditionally ends a process; DLL state may be inconsistent; pending I/O is cancelled or completed; self-termination does not return. | Terminating from inside the statement hook reproduces a crash at each exact transaction boundary with no clean-up code. | Random-time kills only; debugger breakpoints. | `test_workspace_powerloss` |
| S709 | Microsoft "FlushFileBuffers function" | Remarks | Writes buffered file data to the device; disk caching interacts with flushing; critical data needs write-through I/O. | Power-loss durability depends on flushes reaching persistent media, which process tests cannot observe; hardware evidence must be separate. | Claiming power-loss safety from kill tests (rejected). | none (scope statement) |

## What is tested (process level only)

- A helper process saves versions through the workspace service and acknowledges each save after the commit returned.
  It terminates itself before and after every statement of its third save's write transaction; the file is reopened
  and checked: every acknowledged version present with the same content, the in-flight version present only when the
  commit statement had run (and then complete), integrity clean, the next save works.
- Ten cycles of killing the helper from outside right after READY or an acknowledgement on one file.
- In-process simulated write failure at every statement of one commit: nothing partial, previous head kept, retry works.

## Hardware power cut: NOT performed, NOT claimed

Optional owner procedure (separate real validation): on a spare machine with the drive's write caching as shipped, run
`workspace_powerloss_child <file> 100000` on a local SSD, cut mains power while it prints ACK lines (record the last ACK
on a second machine through a serial or network console), power on, run the reopen checks of the test against the
file, repeat at least ten times, and report the drive model, its cache setting and every result.

## Limits

Process termination leaves the operating system's file cache intact; it does not model drive caches or power loss. A
termination inside the store's open (pragma setup) is not targeted; kills right after READY cover the opened state.

<!-- note: MG-355 -->
# MG-355 Portable transcripts: research notes and deferred design

One new source (S774) and one registered source (S454) inform MG-355.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S454 | Microsoft Learn, CryptProtectData | Remarks | Usually only the same user on the same computer can decrypt (roaming profiles excepted); a MAC detects tampering. | Account-bound ciphertext is useless elsewhere, so a song must never depend on it and archives exclude it by default. | DPAPI with CRYPTPROTECT_LOCAL_MACHINE (still machine-bound). | `test_workspace_portable_transcripts` |
| S774 | NIST SP 800-132 (2010), Password-Based Key Derivation, Part 1: Storage Applications | Abstract | Master keys derived from passwords or passphrases protect stored data or the keys protecting it. | A future portable scheme would derive a key from a passphrase the musician holds; it needs approval and key-handling design first. | Shipping a key inside the archive (no protection). | none (deferred design) |

## What ships (MG-355)

- Default `excluded`: archives carry no transcript rows, settings, ciphertext or plaintext.
- Explicit `protected` (API only): rows and settings kept exactly as stored; readable only where the original Windows
  account's protection is available; the song opens without them.
- No readable policy: export takes no cipher and never decrypts.

## Deferred: portable transcript encryption (needs owner approval)

Not implemented. A future design must meet all of the following before it can be proposed for approval:

1. Explicit opt-in per export, with a plain statement that a passphrase protects the transcripts and cannot be
   recovered by MidiGenesis.
2. Key derivation from a passphrase with a random salt and a work factor chosen from current guidance (S774 family or a
   memory-hard successor), parameters recorded in the archive manifest.
3. Authenticated encryption of each transcript (or of a transcript bundle) so tampering is detected; no unauthenticated
   mode, no silent fallback to plaintext or to account-bound ciphertext.
4. Passphrases and derived keys never stored in the workspace, archives, logs or settings; entered per operation.
5. Import keeps transcripts encrypted until the musician opens one and supplies the passphrase; the song never needs it.
6. Tests with fixed test vectors, wrong-passphrase refusal and tamper detection; no claim of security review without one.

Limitations: the tests use a test-only keyed transform in place of DPAPI; real DPAPI ciphertext was not moved to a second
machine or account (optional real validation). S774 was read at abstract level.

<!-- note: MG-495 -->
# MG-495 Provider privacy review

Round 3 research note. Access date for every source: 2026-11-30 (one read-only fetch each; no request to any
provider). User-facing result: [provider privacy notice](../../reference/guides/provider-privacy-notice.md). Validate with
`mg_repo_check provider-privacy` (CTest `governance.provider_privacy`; negative self-test
`governance.provider_privacy_negative`).

## Scope and non-goals

Scope: verify the current Anthropic API retention documentation and commercial terms and the documented behaviour of
the LM Studio local server used for local Qwen; disclose the actual data recipients per provider kind and what
remains unknown; write a provider-specific notice and a checker that refuses blanket privacy or retention claims.

Non-goals: no change to provider code, consent flow or the in-app retention text; no traffic capture or other
measurement of provider behaviour; no legal advice; no claim that any provider configuration is private.

## Divergence

MG-495 normally follows MG-494. The lead moved it forward on 2026-11-30 as documentation and a notice only, because
another agent is changing provider code (MG-482..MG-484) at the same time. No code was changed here; every
discrepancy with code or existing guides is a follow-up for its owning feature (table below). Downstream features
that change provider paths must re-run the checker and update the notice.

## Sources

| ID | Source | Verified | Limitations |
|---|---|---|---|
| S414 | Anthropic, API and data retention (platform.claude.com) | full page read | living page; contract prevails; arrangement of a given organization unknown |
| S415 | Anthropic Privacy Center, commercial data retention article (updated July 1, 2026) | full article read | default wording differs from S414 |
| S416 | Anthropic Commercial Terms of Service | sections B, C, E read | DPA not read; user's own agreement may differ |
| S417 | LM Studio, Offline Operation | full page read | vendor statement, not traffic-verified |
| S418 | LM Studio, Serve on Local Network (and server overview page) | full page read | default bind and port not stated explicitly |
| S419 | LM Studio, Server Settings | full page read | no statement on request logging or retention |

S414 supersedes the earlier reading registered as S072 (MG-179) for Round 3 purposes; S072 stays as historical
evidence. Full register entries: [source-register.md](../../../../tools/repo_check/data/research/source-register.md).

## Method

1. Fetched each page once (read-only) and paraphrased the statements relevant to data recipients, retention,
   training use, exposure and forwarding, with section locators.
2. Read the current provider code read-only to list what MidiGenesis sends: `src/qt/claude.cpp` posts to
   `/v1/messages` on `api.anthropic.com` with the model, messages, tool definitions (optionally strict) and an
   optional JSON-schema output format; `src/qt/localserver.cpp` defaults to `http://127.0.0.1:1234/v1`;
   `src/qt/netpolicy.cpp` allowlists `api.anthropic.com:443` and, in local-only mode, loopback plus approved
   local-network profiles; `src/ai/privacy.cpp` holds the redaction filter and the in-app retention disclosure.
3. Compared the in-app disclosure and the existing guides (`docs/guides/provider-operations.md`,
   `docs/guides/api-mcp-setup.md`) with the sources and listed every difference as a follow-up.
4. Wrote the notice so that every provider fact is an attributed provider statement with a source ID on the same
   line, and every unknown is named as unknown.

## Data recipients

| Provider | Recipient | Content sent | Retention as the provider states it | Retention known to MidiGenesis |
|---|---|---|---|---|
| Claude (Anthropic API) | Anthropic via api.anthropic.com (HTTPS 443), under the user's key and agreement; connection metadata such as IP address | instructions, brief, redacted minimal musical summary, schema and tool definitions, model name; key in a header | S414: content not kept by default except Covered Models (30 days); schemas up to 24 h; flagged up to 2 years. S415: API inputs/outputs deleted within 30 days, with exceptions; classification scores up to 7 years; feedback 5 years | unknown (depends on the organization's arrangement, model and flags) |
| Local server on this computer | whatever program listens at the configured loopback endpoint (default 127.0.0.1:1234, e.g. LM Studio) | same content over loopback HTTP; optional server token | LM Studio describes local chats and an offline-capable server (S417); no statement on server request logs (S419) | unknown (program, logging, MCP or proxy forwarding) |
| Approved server on another computer | the approved host and its operator; data leaves this computer | same content; optional token | for LM Studio on a network: exposure warning, authentication recommended (S418); other servers: no statement | unknown |
| Offline native algorithms | none | nothing | not applicable | not applicable (no provider) |

## Findings

1. The Anthropic retention page has changed since the MG-179 reading: it now names Covered Models (30-day retention
   required), distinguishes Legacy ZDR from a beta Enterprise Frontier Safeguards offering, and lists more stateful
   features outside ZDR (S414). MidiGenesis uses only `/v1/messages` features; none of the stateful features
   (Batch, Files API, code execution, MCP connector) are used.
2. Anthropic's two pages word the default differently: S414 says conversation content is not retained by default
   (Covered Models excepted) while S415 says API inputs and outputs are deleted within 30 days. Both are disclosed;
   effective retention per request is unknown to MidiGenesis.
3. S415 adds retention periods absent from the in-app disclosure: classification scores up to 7 years and feedback
   data 5 years.
4. MidiGenesis uses structured outputs and strict tools, so the schema caching statement (up to 24 hours, S414)
   applies; schemas contain no user text in current code, but future schema changes must keep it that way.
5. The in-app local summary in `src/ai/privacy.cpp` describes loopback requests with stays-local wording, which is
   stronger than documented behaviour: LM Studio settings can route requests to MCP servers, including remote ones
   (S419), a different program or proxy may listen on the port, and Serve on Local Network exposes the server (S418).
6. `docs/guides/provider-operations.md` paraphrases the Anthropic ZDR arrangement on a line without a source ID
   (attributed in the surrounding paragraph), and states a hybrid_run reasoning-text storage rule that is a
   MidiGenesis tool fact; neither is a provider claim, but both should be re-worded with explicit attribution or
   scope by the privacy guide feature. `docs/guides/api-mcp-setup.md` has no blanket wording.
7. The new notice is not yet linked from the app or the provider operations guide.

## Follow-ups

| ID | Discrepancy | Location | Owner | Status |
|---|---|---|---|---|
| F1 | In-app Claude disclosure lacks the S415 30-day statement, the 7-year and 5-year periods, and the new check date | src/ai/privacy.cpp `retentionDisclosure` | MG-487 | not changed in MG-495 |
| F2 | In-app local summary uses stays-local wording; replace with "goes to the program at this address; its retention is unknown" and mention forwarding settings | src/ai/privacy.cpp `retentionDisclosure` | MG-487 | not changed in MG-495 |
| F3 | Consent dialog should link the provider privacy notice for the provider being approved | consent gate UI | MG-486 | not changed in MG-495 |
| F4 | Add source IDs or scope to the ZDR paraphrase and the hybrid_run reasoning-text sentence | docs/guides/provider-operations.md | MG-576 | not changed in MG-495 |
| F5 | Link the notice from the provider operations and API/MCP setup guides | docs/guides/provider-operations.md, docs/guides/api-mcp-setup.md | MG-576 | not changed in MG-495 |
| F6 | Show a model's retention requirement (Covered Model) when it is chosen for a role, labelled as Anthropic's statement | provider profile and role routing | MG-483 | not changed in MG-495 |
| F7 | Re-verify S414..S419 and re-run this checker at the provider integration gate | docs and checker | MG-496 | not changed in MG-495 |

## Forbidden claims

The checker rejects these phrases in the notice and in this review (outside this section) unless the same line
cites a register source for MG-495 and attributes the words to the provider: "zero retention", "zero data
retention", "never stored", "never retained", "never logged", "never kept", "never saved", "fully private",
"completely private", "100% private", "totally private", "entirely private", "private by design", "guaranteed
privacy", "no data leaves", "nothing leaves", "never leaves", "nothing is stored", "nothing is retained", "stays on
this computer", "stays local", "stays on the device", "not used for training" (and close variants listed in
`mg_repo_check provider-privacy`). MidiGenesis itself makes none of these claims about any provider.

## Limitations

- All provider facts are the providers' own documentation on 2026-11-30; none was verified by observing provider
  systems or network traffic, and pages change without notice.
- The user's own Anthropic agreement, organization settings and the LM Studio configuration on their machine decide
  what actually happens; MidiGenesis cannot see them.
- The blanket-claim checker matches known phrasings; it does not prove a document is accurate. Review remains
  necessary.
- Not legal advice.

## Evidence status

No statement in this review is observed provider behaviour; all provider facts are the providers' own statements.
No provider was contacted and no code was changed for MG-495.

<!-- note: MG-496 -->
# MG-496 Provider integration gate: research notes

Round 3 research note. New sources S793-S794, read live on 2026-12-01 as read-only page fetches (register:
`docs/lab/engineering/research/sources.json`, `docs/lab/engineering/research/source-register.md`). Reused: S584 (LM Studio tool use), S631 (Claude
handle tool calls), S651 (SQLite atomic commit), S792 (event history, MG-494).

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S793 | Claude, Parallel tool use | Execution semantics; Disable parallel tool use | One response may hold several tool calls; order is the client's choice; all results return in one user message; parallel use can be limited to one call. | The client bounds calls per turn and turns per loop itself; the gate checks the bound for both providers. | Rely on the provider's limit. | `curatedToolLoopClaude/Qwen`: three calls in one turn -> `tool.too_many_calls`, nothing runs. |
| S794 | Fowler, Mocks Aren't Stubs | Test Doubles; State vs. Behavior Verification | Stubs return canned answers, spies record calls; verification concerns the system under test. | Scripted providers verify MidiGenesis's own state and calls only; the report keeps them apart from network and real-model evidence. | Count mock runs as model evidence. | `gateReport`: all exchanges mock, `real_provider_calls` 0, `real_smoke` owner_pending. |

Gate result of the agent run (scripted mocks; see `.autonomy/evidence/MG-496/`): 0 transport attempts, 0 host
lookups, 0 network objects; 8 Claude-like and 12 Qwen-like mock exchanges; refusals by consent (5), budget (1),
unknown tool (2), per-turn bound (2), locked track (1), stale base (1) and missing propose grant (1); every durable
record identical after reopen. These counts describe the protocol test only.

Limitations: no real Claude or LM Studio/Qwen call was made; real latency, billing, tool-selection quality and
streaming behaviour are untested here. The real smoke (MG-181 smoke tool against a real endpoint) needs the owner's
approval of consent and spend and is recorded as owner-pending.

<!-- note: MG-521 -->
# MG-521 MIDI input: research notes

These are Round 3 research notes. On 2026-11-30 the pages listed below were fetched read-only, and the exact sections named were read. All claims are paraphrased. S151 was already registered; its informs list now includes MG-521.

**API decision**: the native adapter uses WinMM (`midiIn*` in `mmeapi.h`, `Winmm.lib`) from the installed Windows SDK 10.0.26100.0. The Windows MIDI Services App SDK is not installed here. Only the older WinRT `Windows.Devices.Midi` headers are present, so that SDK was not used. Per S602, when Windows MIDI Services is installed on a machine, WinMM is routed through the new service.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S600 | Microsoft, midiInOpen function (mmeapi.h) | Parameters (fdwOpen), Return value, Remarks | A device is opened by an index between 0 and the device count minus one. Callback functions receive open, close, data and error messages. A device that is already in use fails with MMSYSERR_ALLOCATED. | The adapter stores the device name and looks up its current index just before opening, which avoids opening the wrong device after a hot-plug. Errors are reported as busy or missing. | Storing only the index (rejected: indices shift when devices are plugged or unplugged). | `test_midi_input` busyAndMissingDevices, duplicateNamesAndRemembered |
| S601 | Microsoft, MIM_DATA message | Parameters, Remarks | The packed message holds the status byte in its lowest byte. The timestamp is in milliseconds from midiInStart. Running status is expanded. System-exclusive data does not arrive as MIM_DATA. | The driver timestamp travels with every message, so recording timing (MG-522) does not depend on the UI thread. | Stamping messages on the Qt thread (rejected: adds jitter). | `core.midi_live_standalone`; `test_midi_input` deliversInOrderWithTimestamps |
| S602 | Microsoft, Windows MIDI Services overview | Changes from the past; Backwards compatibility | WinMM and WinRT MIDI 1.0 are routed through the MIDI service, so ports can be shared between applications. Newer features need the new SDK. | WinMM covers machines with and without the service. | App SDK (not installed); WinRT MIDI (offers no benefit for MIDI 1.0). | API decision recorded above; `winmmEnumerationSmoke` (API-ENUMERATION) |
| S151 | MIDI Association, Summary of MIDI 1.0 Messages | Channel Voice; System messages | Lists the channel voice message lengths and the status ranges. | Only channel voice messages are decoded; system messages are dropped. | Forwarding clock (rejected: a controller sending clock would flood the studio). | `core.midi_live_standalone` |

Limitations:

- Evidence labels:
  - MOCK: behaviour tests.
  - API-ENUMERATION: the real WinMM device list is read, but no device is opened.
  - ACTUAL: a real-device check. This is owner-pending and was not performed.
- The callback's thread and the calls permitted inside it are not described on these pages. The callback therefore only posts to the GUI thread and never calls `midiIn*`.
- Notes are not monitored (heard) while playing; MG-523 adds external output. MIDI 2.0 is out of scope.

<!-- note: MG-551 -->
# Research notes: MG-551 Performance gate

Sources: S755 (Microsoft, acquiring high-resolution time stamps; reused from MG-544/545), S756 (Nielsen, response-time
limits; reused from MG-545/550) and S751 (GetSystemTimes, host load; reused from MG-542/550). No new source IDs: the
range allocated to this branch was used up after the ID collision noted in the MG-547 section of
[measured-results.md](../rounds/round3/performance/measured-results.md). Paraphrased; design inputs only.

| Source | What it says (paraphrase) | Design hypothesis | Alternatives considered | Test |
|---|---|---|---|---|
| S755 time stamps | QueryPerformanceCounter is the steady, high-resolution clock for intervals; timer resolution and scheduling bound what short intervals mean | compare p95 with an absolute allowance (+5 ms) on top of the relative one, so sub-millisecond rows do not flag timer noise | relative only (flags 0.5 ms -> 0.9 ms) | `perf.performance_gate_checker` (doubled p95 flagged, baseline not) |
| S756 response limits | about 0.1 s feels instantaneous; about 1 s keeps the flow | the 100 ms input-feedback target is reported per row "on this host"; no new target is introduced | a single pass/fail gate number | recorded gate run |
| S751 GetSystemTimes | busy/idle time over all processors | every report carries load before/after; comparisons on a loaded host are labelled, not suppressed | skipping loaded runs (would hide data) | `perf.performance_gate_record` |

## What was built

- `tools/repo_check/data/performance/gate-manifest.json`: 60 gated metrics from six benchmark reports (MG-542 studio journeys,
  MG-544 frame budget on both render paths, MG-545 interaction latency after the drag-release fix, MG-546 workspace
  scale, MG-548 memory budgets, MG-550 startup/resume); each with its selector, unit, kind (time or memory), baseline
  read from the recorded report and, where section 7 sets one, its target (16.7 and 33 ms for raster frames, 100 ms for
  input feedback). The manifest also lists what is not gated (MG-543, MG-547, MG-549, with reasons) and the blockers.
- `cmake -P cmake/perf_gate.cmake` (MG-864; options `QUICK`, `OUT`, `ONLY`, `BUILD`, `MANIFEST`, `QT_BIN`, `STAMP`):
  runs every benchmark with the recorded arguments (or `-DQUICK=ON`, labelled) from the Release build into a new
  `run-<UTC>` folder (never reused), on the manifest's Qt platform (offscreen except the frame budget, whose widget is
  never mapped on the desktop), stops a benchmark after its timeout, records commands, exit codes, durations and the
  source revision, then evaluates. Benchmarks that live in the consolidated test runners are started as
  `<runner> <benchmark>`. The 2026-12-01 runs below were made with the earlier PowerShell runner.
- `mg_repo_check performance-gate` (MG-852, formerly a Python script): `run` extracts the metrics and writes
  `gate.json` + `gate.md`; `check` refuses a summary without host metadata, with a missing metric, with a target result
  that disagrees with the value, with a regression flag that disagrees with the rule or is not listed, without
  blockers, or with a personal path; `--selftest` runs the fixtures and the rule itself.
- Rule: time regresses above baseline x 1.5 + 5 ms; memory above baseline x 1.25 + 16 MiB; a different CPU (or a
  recorded, different processor count or memory size) is "different host" and never a regression; load above 0.5 labels
  the comparison "loaded host"; a run whose platform, OpenGL renderer, session or autosave settings differ from the baseline report is "different settings" and a report measured under another benchmark's load can be labelled "contaminated" (`--contaminated`); neither is compared. A row whose own status is failed is "not measured" with its error.

## Recorded gate run

Two runs on this host (`docs/lab/engineering/rounds/round3/performance/measured-results.md`, `.autonomy/evidence/MG-551/run-*`):

- run-20261201T175404Z, full: 60 metrics, no regressions, none missing; frame and interaction labelled contaminated by another agent's concurrent frame_budget_bench (reported, not compared); studio rows on the offscreen platform are 'different settings'.
- run-20261201T183644Z, frame and interaction alone: 30 metrics measured, 30 not run; renderer changed to the hardware GPU since the baseline, so frame rows are 'different settings'.
- Targets on this host: song160 raster frames meet 16.7 ms; notes100k raster scroll (18.7 ms) and overlay (32.4 ms) miss 16.7 ms and meet 33 ms, zoom (35.7 ms) misses both; notes1m misses both; input feedback meets 100 ms except notes1m commit (558 ms).
- Not counted but worth a quiet-host re-measurement: studio open p95 1.30 s (p50 216 ms) against a 72 ms windows-platform baseline.
- An earlier run (run-20261201T173942Z) was stopped: the frame bench's visible window showed '(Not Responding)' on the owner's Remote Desktop during 6 s notes1m frames; since then the measured widget is never mapped (Qt::WA_DontShowOnScreen), other benchmarks run offscreen, and every benchmark has a timeout (STOPPED.md).

## Limits

- One host, not a designated reference host; the accelerated path here is software OpenGL in a remote session.
- Baselines and the gate run were measured while other agents were building; spreads of 2x between runs of the same
  benchmark were observed (MG-542 run1/run2, MG-550 first/second run), which is why the allowance is wide; a quiet host
  would allow a tighter rule.
- The gate does not run in CI (tens of minutes); CTest checks the rules and the recorded summary only.

<!-- note: MG-568 -->
# MG-568 Accessibility usability test: research notes

No new external source. Registered sources reused: S410 (WCAG 2.2: keyboard operability SC 2.1.1 and visible focus SC
2.4.7 as desktop design targets), S411 (Narrator guide: start keys and scan mode named in the owner checks), S412
(Accessibility Insights: FastPass with tab stops, owner-run, FP1), S783/S784 (contrast themes, HC scripts), S785.

| Decision | Basis | Alternatives | Test |
|---|---|---|---|
| Automate W7 step 1 (keyboard only) in both shells with key events only and a pointer counter | S410 SC 2.1.1 as target; MG-539's pointer-counter pattern | Owner-only pass (slower feedback, no regression guard) | `test_keyboard_journey` |
| Soft per-step checks with a failure register that fails on new and on stale entries | "Failures tracked" acceptance; MG-315 rule that unperformed work stays pending | QEXPECT_FAIL in code (invisible to the owner) | `test_keyboard_journey`, `governance.keyboard_journey` |
| Owner checks KB1, NR1..NR5, HC1..HC3, FP1 stay pending | S411, S412 limitations: one machine and one voice, tools find only some problems | Claim the automated run as accessibility evidence (rejected) | `governance.keyboard_journey` |

Limitations:

- Offscreen key routing is Qt widget behaviour, not Windows UI Automation; no screen reader ran.
- One scripted path per shell; it shows that the path exists, not that people find it.
- Findings are tracked against owner features (MG-454, MG-530, MG-538); one finding (KJ-F8, MG-402) was fixed here.

<!-- note: MG-569 -->
# MG-569 Owner walkthrough protocol: research notes

No new external source. Registered sources reused: S410..S413 (evaluation protocol sources: WCAG targets, Narrator,
Accessibility Insights, thinking aloud) and the AI Song Contest co-creation study cited in autocreator.md section 3
(creative control, alternatives, iterative audition and editing; explicitly "not proof this UI is usable").

| Decision | Basis | Alternatives | Test |
|---|---|---|---|
| One-page checklist linking the existing scripts instead of copying them | Each script already has its own checker (protocol, accessibility review, keyboard journey, owner scripts); copies drift | Fold everything into owner-validation.md (that guide is about hardware scripts) | `governance.owner_walkthrough` (references must exist) |
| Audition items refine W8: listen, mark weak places, one revision with candidate/current audition, optional DAW and MIDI device | AI Song Contest row: alternatives and iterative audition; controls that exist in both windows today | A/B panel (MG-500) not yet in the windows (found by MG-568) | `governance.owner_walkthrough` |
| Owner feedback only with date and source | Acceptance "owner feedback if provided"; MG-315 forbidden wording | Free-text summary by an agent (rejected: paraphrase and generalisation) | `governance.owner_walkthrough_negative` |

Limitations: an owner walkthrough is one expert user's observation (n = 1); time estimates are planning estimates, not
measurements; no participant study is required (OD-E1).

<!-- note: MG-571 -->
# MG-571 Release readiness gate: research notes

No new external source. The gate aggregates the repository's own recorded evidence; its decisions rest on the MG-006
ledger schema, the MG-301 final reconciliation rules, the MG-551 performance gate manifest, the MG-570 gate evidence
reports (sources S940..S942) and the MG-299 packaging review (S170, S171, S200, S201).

| Decision | Basis | Alternative rejected | Test |
|---|---|---|---|
| Fixed area table with explicit ID lists | autocreator.md section 8 phases and the lead brief | derive from the ledger `phase` field (phases do not map onto readiness concerns) | `governance.release_readiness_negative` (nine areas) |
| Precedence no-go > pending > hold > go | constitution VI (no claim without evidence) | pending first (would hide a known failure) | failed + pending case |
| Owner sub-gates separate, never passed | constitution V/VI; real-validation kinds of `scripts/ledger.py` | count owner gates in the area status (blocks forever or counts them done) | owner-pending and mock-real cases |
| Manifest blockers and CI verdict block | MG-551 manifest `blockers`; MG-570 `verdict` | trust the MG-551 regression pass alone | performance blocker, CI refused, no verdict cases |
| Release decision constant HOLD | owner decision OD-4 | read a flag from a file (could be edited by automation) | all-go case still HOLD; tag and MG-135 cases |

Limitations:

- A status reflects the ledger as recorded; merged but ungated features are pending, not assumed passed.
- The gate does not re-run tests or benchmarks; it checks recorded logs and digests only.
- Automated evidence is not user research; nothing here is a usability or listening result.

<!-- note: MG-580 -->
# MG-580 Final reconciliation: research notes

No new external source. The extension builds on the repository's own MG-301 reconciliation (rules R1..R10, its
53-case suite), the ledger's Round 3 activation record (`round3` block; provenance `docs/lab/engineering/rounds/round3/ledger-append.json`),
the evidence index and owner review generators, and the MG-571 release readiness gate.

| Decision | Basis | Alternative rejected | Test |
|---|---|---|---|
| Scope from the ledger's `round3` declaration | activation record; keeps MG-301 fixtures unchanged | a `--scope` flag (a forgotten flag silently reconciles 301 IDs) | round3 suite: scope 581, inconsistent count, no block -> 301 |
| Round 3 IDs defined once in `autocreator.md` only | autocreator.md section 8 | accept duplicates across plans | duplicated heading, heading in an archive, missing row |
| Stale generated indexes are next actions; missing IDs are errors | indexes are regenerated after every ledger record | fail on staleness (would fail between every record and regeneration) | stale index/owner review; missing ID; missing file |
| Readiness reported, only its integrity errors fail | MG-571 statuses are known limitations, already recorded | fail on readiness no-go (would hide the identifier result behind performance/CI limits) | readiness unavailable, summary with HOLD, integrity error |

Limitations:

- The tool trusts recorded logs and digests; it re-runs nothing.
- Freshness of the evidence index and owner review is checked only when their generators are present in the root.
- "complete" is an identifier and evidence statement, not a quality, usability or release statement.

<!-- note: MG-581 -->
# MG-581 Handoff and next steps: research notes

No new external source. The handoff collects the repository's own records: ledger states, real-validation notes and
divergence notes; Round 3 evidence READMEs and research notes (limitations); the MG-551 gate manifest and report;
the MG-568 failure register; the MG-570 CI verification; the MG-571, MG-579 and MG-580 outputs; the CLAUDE.md resume
procedure and the existing checkpoint format.

| Decision | Basis | Alternative rejected | Test |
|---|---|---|---|
| Completeness checked against the live ledger | "no active task lost" while the lead keeps recording | frozen list (stale after the next record) | `governance.handoff_negative` (dropped open item, new pending feature, passed-since is info) |
| Every limitation cites existing evidence | constitution VI | free-text limitations | missing path, missing topic |
| Later checkpoints only need a "Next action" line | keeps the lead's checkpoint format valid | require every checkpoint to repeat the handoff | stale checkpoint, unlinked handoff checkpoint |
| Resume block plus one-shot prompt without attribution | CLAUDE.md resume procedure; no-attribution rule | prose instructions | missing command, attribution in prompt |

Limitations:

- The handoff's numbers are a snapshot (2026-12-01); the ledger and generated reports are authoritative.
- Items in progress in other sessions (MG-375 full, MG-286, MG-552..MG-557) are described from their ledger notes and
  the lead's brief only.

<!-- note: MG-583 -->
# MG-583 AI-first onboarding research: onboarding and information architecture

Round 4 research note (one file per feature). It turns official and primary sources into design decisions for the
owner's AI-first redesign (MG-584..MG-610). Checked by `mg_repo_check round4-research --feature MG-583` (CTest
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

<!-- note: MG-588 -->
# MG-588 Automatic provider parameters: research note

Sources:

- S1030: the List Models API reference
- S1032: the Claude models overview
- S1033: the Effort documentation

The full entries are in `docs/lab/engineering/research/sources.json` and `docs/lab/engineering/research/source-register.md`. Each source was read once,
read-only, on 2026-12-01. No API request was made.

## Questions and findings

| Question | Finding | Source | Design consequence |
|---|---|---|---|
| Where do token limits come from? | The model list reports `max_input_tokens`, `max_tokens` and `capabilities` per model. The overview tells readers to query it. | S1030, S1032 | Provider metadata comes first. |
| What happens when a field is missing? | The overview tables give a context window and a maximum output per model. | S1032 | A cited family table, matched by the display-name family the provider reports (never by model id). Conservative defaults otherwise (200K context, 32K output). |
| Which effort is sensible? | Medium is the default of the newest Opus. High is the default on most other models. `max_tokens` includes thinking. | S1033 | Effort is "medium" when the model offers it, and not sent otherwise. The output cap per request is modest (8,192). |
| Is tool use model-specific? | All current models support tool use. | S1032 | Tool use is on for Claude. Local models use the server's flag, or on when the server does not report one. |

## Modest budget defaults (owner decision: modest, editable)

| Setting | Claude | Local |
|---|---|---|
| Output tokens per request | 8,192 | min(max(context/4, 8,192), 32,768); reasoning: min(max(context/2, 16,384), 32,768); at least max(1,024, context/4) left for input; 8,192 unknown (owner follow-up 2026-12-02, was 4,096) |
| Timeout | 120 s | 300 s (MG-178 first-token latency) |
| Requests per session | 50 | no limit |
| Tokens per session | 2,000,000 | no limit |

The output limit per request is also capped at a quarter of a known context. Every default can be overridden in the
Advanced section.

## Limitations

- The table describes the lineup on the access date. It is a fallback only, and the model list wins whenever it
  reports a value.
- No real model list was observed. MG-606 performs the first real connect, under an owner cap.
- The effect of effort on musical output quality is not measured here.

<!-- note: MG-613 -->
# Round 5 song craft research register (MG-613)

Design note for Round 5 (MG-612..MG-643): every Round 5 decision traced to a published source in the register
(`docs/lab/engineering/research/sources.json`, IDs S1100..S1128 added here, older IDs reused) or to a lab measurement recorded by the
research lead under `docs/lab/`, with its limits and the test the owning feature uses. Checked by
`mg_repo_check round5-research` (CTest `docs.round5_research_mg613`, negative self-test
`docs.round5_research_negative`).

## Scope and method

- Inputs: the research lead's lab documents (index below) and the published literature they cite, mainly
  `docs/lab/literature-llm-composition.md` (implications L1..L15) and `docs/lab/engineering-plan.md` (proposals
  EP-1..EP-26, which the Round 5 plan turns into features).
- Published sources were re-verified on 2026-12-02 by one read-only fetch each (arXiv abstract pages, publisher
  pages, institutional repository records, a Crossref record, official documentation). Only what the fetched page
  showed is registered; lab details that the page did not show were dropped (see Sources added).
- Lab measurements are cited by repository path, never registered as published sources. They are quoted as the lab
  recorded them; this feature did not re-run them.
- This note proposes no product change; the owning features implement and test.

## No listening or user research

This feature performed no listening, no user research and no human study. Every lab number cited here is a symbolic
guard reading (gate, register collisions, strong-beat chord tones, stepwise ratio, interval entropy, motif
recurrence) or a provider-run log, not a judgement of quality. The only listening the lab records is the owner's first
blind ratings (metrics agreed with the owner in 1 of 3 decisive pairs, `docs/lab/engineering-plan.md` EP-11); it is
cited as the lab's record, with n = 3, and is not evidence produced here. Only the owner's blind listening judges
musical quality.

## Lab evidence index

| path | what it measured or proposed | limits |
|---|---|---|
| `docs/lab/literature-llm-composition.md` | literature review: LLM composition agents, hooks, melody-harmony fit, album sequencing, judge bias; implications L1..L15 | marks items verified, partly verified or unverified; several details from memory; re-verified subset registered here |
| `docs/lab/ai-songwriting-agenda.md` | probes F1..F6: prompt fallback, analysis profile, MGL as authoring surface, MCP cannot finish a song, missing genre presets, section contrast confidence 0 | one build, seed 1, single probes |
| `docs/lab/pipeline-map.md` | source reading of the AI song flow: 9 runnable coordinator roles, specialists never run, no album concept, unrealized plan directives | reading, not execution; paths for engineering to verify |
| `docs/lab/production-strategy.md` | stages S0..S8, Claude/Qwen division, album arc and checks, budget estimates, P0 corrections | strategy; costs are estimates until piloted |
| `docs/lab/engineering-plan.md` | proposals EP-1..EP-26 with evidence and acceptance | proposals; evidence is the lab trials below |
| `docs/lab/ep-pilot/REPORT.md` | pilot P0: 4-track EP by hand offline; all guards and album checks pass after at most 3 rounds; half of failures deterministic; analyzer reads first LEAD only | one planner (the research session), one EP, nobody listened, seeds indistinguishable by guards |
| `docs/lab/p1/RESULTS.md` | pilot P1a: product `aisong` with Qwen (2 of 4 plans refused, tempo overridden, 94% reasoning tokens, 0 tool calls) and Claude (2 of 2 accepted, 1.211896 USD, 31-36 tool calls) | one run per cell; Qwen runs before the tempo fix; not a controlled comparison; nobody listened |
| `docs/lab/songs/TRIAL.md` | song trial 1: AI-written vs engine melodies on 4 briefs; THEME loops ignore chords (49%); whole-mix registers cut clashes; theme recurrence reads 0 | melody metrics there read the first LEAD only; 3 seeds; nobody listened |
| `docs/lab/songs2/NOTES.md` | song trial 2: 4 more briefs; melody metrics see one track; silent gate failure on a D1 bass; engine 24-semitone minimums; collisions 0.39 to 0.03 | offline; symbolic descriptors only; nobody listened |
| `docs/lab/params/REPORT.md` | 2,592-run lead-engine parameter sweep: five chord-blind engines stay 0.43-0.60 strong-beat chord tones; only `search_cadence_target` with phrase_bars 4 and DENSITY 0.55 reaches 0.95 | four songs, three seeds; heuristic targets; partly from source reading |
| `docs/lab/engine-cookbook.md` | 10,926-generation engine sweep: melody metrics gameable (L-system leads), lead engine matters most, 221 errors in short sections | heuristic target bands, not calibrated; no listening |
| `docs/lab/mcp-trial.md` | MCP-only improvement of 4 corpus songs: 11-30 calls cold, about 8 primed; gamed search winner; degenerate corpus leads; tool faults P1..P12 | one session, one agent, symbolic improvements only |
| `docs/lab/prompt-kit/README.md` | stage prompts K1..K7 and a gap analysis against the product prompts | draft; nothing sent to a provider; token figures estimated |
| `docs/lab/prompt-kit/test-protocol.md` | P1/P2 protocol: fixed briefs, arms, logs, judge flip-rate stop rule, caps | protocol only; P2 not run, cap not approved |
| `docs/lab/songwriter-guide.md` | distilled rules for an AI writing MGL (theme length, strong beats, registers, engine limits, traps) | lab draft from the trials above; not A/B tested |

## Traceability matrix

Evidence: source IDs from the register and repository paths. Claim: what the evidence shows. Limit: what it does not
show. Test: how the owning feature demonstrates the decision.

| Feature | Decision | Evidence | Claim | Limit | Test |
|---|---|---|---|---|---|
| MG-612 | Make the Round 5 plan active with every feature carrying its lab proposal ID (EP-n) so traceability starts at the plan | `docs/lab/engineering/rounds/round5/round5-plan.md`; `docs/lab/engineering-plan.md`; `docs/lab/engineering/rounds/round4/handoff.md` | the plan maps EP-1..EP-24 and EP-26 plus the open build proposal to MG-614..MG-643 in the lab's suggested order | the order is the lab's suggestion, not a measured priority | governance checks green with 32 new pending records (MG-612 acceptance) |
| MG-613 | Carry lab findings into the register and this note; every Round 5 row cites a source or lab path with limits | `docs/lab/literature-llm-composition.md`; S1105; S1108 | the lab review separates verified from unverified claims; LLMs reason poorly about music without tools (S1105), and the closest analogue measures and revises against a calibrated space (S1108) | abstract-level verification for most papers; lab numbers not re-run | `docs.round5_research_mg613` and `docs.round5_research_negative` |
| MG-614 | Run the melody, bass, rhythm/percussion, orchestrator and form/genre specialists per track in the AI song flow, sharing the call budget | S1100; S1102; S683; `docs/lab/pipeline-map.md`; `docs/lab/p1/RESULTS.md` | multi-agent role splits with a separate reviewer are the published pattern (S1100, S1102); in P1a only the coordinator roles ran and critics staged 0-1 proposals that fixed none of the measured problems | ComposerX/CoComposer have the LLM write every note and evaluate by author studies or an audio aesthetics proxy; no benefit of specialists is measured | mocked-provider run invokes each specialist with tools and guard facts, stays in budget, reaches full length within 10%, records proposal counts per role |
| MG-615 | Register MGL THEMEs as motifs, tag their notes, report unknown instead of 0 when untagged | S1116; S1114; `docs/lab/songs/TRIAL.md` | repetition is central to how music is experienced (S1116) and hooks are studied through recognition (S1114), so recurrence should be measurable; the metric reads 0 for every MGL song because theme notes are untagged | no prescriptive repetition ratio exists; recognition of known songs is not first-listen appeal | corpus song with a chorus hook reports at least 0.3; untagged imported MIDI reports unknown |
| MG-616 | Give corpus songs REGISTERs and better lead engines so leads stay within 2 octaves and every song passes its gate | S120; `docs/lab/mcp-trial.md`; `docs/lab/songs/TRIAL.md` | three of four inspected corpus leads are degenerate (5-octave sweeps, 2-note trills); `contour_arch` without REGISTER spans MIDI 36-96; two songs fail their own gate on bass range; melodies stay within a tessitura (S120) | inspection of 4 of 9 songs; the 2-octave bound is a lab rule, not a perceptual threshold | all corpus songs pass the hard gate; lead range at most 24 semitones; fixture hash changes recorded |
| MG-617 | Score melody metrics over all melody tracks merged or per section; say when no lead exists; allow `IN <SECTION> { THEME ... }` | S032; `docs/lab/songs2/NOTES.md`; `docs/lab/ep-pilot/REPORT.md`; `docs/lab/songs2/melody.py` | the analyzer reads the first LEAD track only: P0 track 3 stepwise 0.53 (verse only) vs 0.69 over all leads, track 4 entropy 0.33 vs 0.50; editing a chorus theme changed nothing; descriptors are compared against reference sets (S032) | the merged line is a lab prototype; octave doublings inflate range | metrics match `melody.py` within 0.02; editing a chorus theme changes them; no-lead songs say so; grammar round-trip tests |
| MG-618 | List every gate failure reason; range check honours REGISTER and PROGRAM or names the range used; MCP lists all range errors | S397; `docs/lab/songs2/NOTES.md`; `docs/lab/mcp-trial.md`; `docs/lab/p1/RESULTS.md` | a D1 bass failed the gate silently (role default range from E1); the MCP gate reports one range error per run with an off-by-one track id; P1a Q4 failed the gate without a reason; error messages should say what happened and how to fix it (S397) | three observed cases; the S397 guidance is for Windows dialogs | every failed gate prints all reasons; REGISTER inside the PROGRAM range passes, outside fails naming the range; MCP returns all range errors with consistent ids |
| MG-619 | `mgl validate --lint` and an MCP lint tool for ranges, engine minimums, bands, theme/loop length, bar sums, strong beats, duplicate names, channel budget, each with a fix hint | S1108; S1101; `docs/lab/ep-pilot/REPORT.md`; `docs/lab/p1/RESULTS.md` | half of P0's failures were deterministic and found only after compiling; P1a refusals were duplicate names and channel exhaustion; an explicit checkable attribute layer (S1101) and gating revision on detected failures (S1108) are the published pattern | P0 is one planner; P1a one run per brief; Libretto results are not re-verified beyond the abstract | positive and negative fixture per rule; all P0 round-1 and P1a cases flagged before compile; final lab plans report nothing; lint never changes the plan |
| MG-620 | Warn when a THEME does not divide the harmony loop; optional FOLLOW HARMONY snaps strong beats or transposes per chord | S1120; S016; `docs/lab/songs/TRIAL.md`; `docs/lab/ep-pilot/REPORT.md` | a 3-bar hook over a 4-bar loop lands on chord tones on 49% of strong beats; hooks written against a declared harmonic context reach 1.00; rock melodies often depart from the harmony in verses (S1120), so the realization stays optional | 49% is one corpus song; strict chord-tone fit is a style norm, not universal | validator warns on a mismatch; FOLLOW HARMONY reaches at least 0.9 on the pinned pre-repair pop hook; songs without it compile byte-identically |
| MG-621 | Optional strong-beat snap for motif and phrase engines; fix 3/4 phrase_bars 3; DENSITY mode that lengthens notes; refuse fractional integers; warn on emptied strong beats | S1120; `docs/lab/params/REPORT.md`; `docs/lab/p1/RESULTS.md` | five chord-blind engines stay 0.43-0.60 strong-beat chord tones across 2,592 runs; only `search_cadence_target` with phrase_bars 4 reaches 0.95; P1a contour leads without REGISTER gave stepwise 0.04-0.14; fit norms vary by style (S1120) | sweep on 4 lab songs, 3 seeds; causes partly from source reading | with snap at least 0.85 strong-beat chord tones and motif recurrence at least 0.7; default output unchanged; 3/4 compiles; fractional params refused |
| MG-622 | Calibrated melody target bands as default guard objectives and an optional gate-pass requirement in evolve search, refine and rank | S1108; S032; S033; `docs/lab/engine-cookbook.md`; `docs/lab/mcp-trial.md` | "more is better" rankings favour repetitive L-system leads (entropy 0.31); the lofi search winner was an A4/G4 oscillation that failed the gate; percentiles are descriptive (S1108) and metrics have limited perceptual meaning (S032, S033) | bands are heuristic until calibrated; the gaming cases are single examples | top lead per genre has interval entropy at least 0.5; search winner passes the gate; stepwise ceiling 0.75 is a soft alarm; guards on by default, can be turned off |
| MG-623 | Chorus hook recurrence and distinctiveness, style- and section-aware melody-chord fit, section contrast with real confidence, energy curve against plan ENERGY | S1114; S1115; S1121; S1120; `docs/lab/songs/fit.py`; `docs/lab/ai-songwriting-agenda.md` | recognisability relates to corpus-relative (second-order) features (S1115); verses diverge from the harmony more than choruses in rock (S1120, S1121); section contrast confidence is 0 on a 160-bar piece | hook studies use audio of known commercial songs; no verified optimal contrast ratio; `fit.py` is a lab prototype | fixtures with known answers; fit matches `fit.py` within 0.02; contrast confidence above 0 on 160 bars; catalogue labels each metric descriptor or guard |
| MG-624 | Keep a refused LLM plan's MGL text as a local draft beside its reasons, same retention and privacy as other drafts | S313; S414; `docs/lab/p1/RESULTS.md` | P1a kept only codes and line numbers for refused plans, so they could not be studied or repaired; users need to diagnose and recover from errors (S313); provider-side retention is separate from local drafts (S414) | two refused runs; S414 concerns the provider, not local storage | refused run's workspace holds the text the reason lines point into; excluded from the portable archive by default; nothing resent |
| MG-625 | Upgrade plan, melody and critic prompts to the lab kit (harmony, bass, REGISTERs, loop and register rules, full lint in the repair turn, chord tones per beat, MGL-diff critique, album prompts, Qwen reasoning control) | S1101; S1106; S1109; S1110; S1126; `docs/lab/prompt-kit/README.md`; `docs/lab/p1/RESULTS.md` | P1a plans lacked bass, REGISTERs and hooks and Qwen spent 94% of output on reasoning; GPT judges improve with more concept information (S1106); revision helps with external feedback (S1109) but not intrinsic self-correction (S1110); Qwen3.8 thinking can be switched off or lowered per request (S1126) | no A/B yet; P1a one run per brief; Qwen control verified on the model card, not in LM Studio | prompt text versioned and tested; mocked runs show the lint report in the repair turn; 6-brief A/B defined before any benefit claim |
| MG-626 | `mgl.compile_candidate`, keep evolve_refine's best as a candidate, documented transaction ops, export after explicit approval or as a blob | S525; S1107; `docs/lab/mcp-trial.md`; `docs/lab/ai-songwriting-agenda.md` | nothing an agent does over MCP can leave the session; refine results are previews only; tool-augmented music agents beat LLM-only answers by 5-7 points (S1107); tools need human confirmation and input validation (S525) | S1107 is analysis, not composition; one MCP trial | MGL text to an approved exported candidate in at most 4 calls, no path arguments, locks respected, nothing written without approval |
| MG-627 | Section activity map, named failing gene, styles list, consistent track ids, per-track scope, compact outputs, score labels, roman numerals, band review | S745; S1107; `docs/lab/mcp-trial.md` | a cold agent needed 11-30 calls, mostly discovery; a primed agent about 7-9; tools should be evaluated on realistic tasks and return token-efficient output (S745) | one agent, four songs; call counts are the lab's estimate | scripted primed agent improves a corpus song in at most 8 calls with a guard moving into band and the gate passing; contract test per output change |
| MG-628 | Songwriter guide and model-reference rules in role prompts, versioned, with a plan-quality A/B defined | S1105; S1104; `docs/lab/songwriter-guide.md`; `docs/lab/prompt-kit/test-protocol.md` | general LLMs fail to apply music theory in multi-step song tasks (S1105) and need music-specific grounding (S1104); the guide distils the lab's measured rules | the guide was not A/B tested; ChatMusician is a fine-tuned model (out of scope) | prompt text versioned and hashed; no benefit claimed without the A/B; owner-capped runs listed separately |
| MG-629 | Album object with bible and track list, arc-template sequencing with key flow as soft tie-break, workspace storage, folder export with manifest | S1111; S1112; S1113; `docs/lab/ep-pilot/REPORT.md`; `docs/lab/pipeline-map.md` | professionals put tempo in an inverted U and valence/arousal/loudness in a U, agreed most on the opener and showed no key pattern (S1112); albums alternate energy and open strong (S1111); P0 defined energy as bar-weighted plan ENERGY plus notes per second and mean velocity | S1112 used 5-track sets of short clips and audio features; P0 is one 4-track EP; no album concept exists today | 4-track fixture round-trips, sequences deterministically, arc check reports the match with the defined energy and margin, exports a manifest |
| MG-630 | Album motif recurrence across tracks (transposed or inverted) and energy, tempo and density curves | S1112; S1116; `docs/lab/ep-pilot/REPORT.md`; `docs/lab/ep-pilot/build.py` | P0's interval-sequence search (transposition- and rhythm-invariant) found the album motifs in every track; arcs are computable from track features (S1112) | no primary study of cross-track motif recurrence was found; one EP | motif reused in at least 2 tracks of a fixture EP detected; curves match hand-computed values |
| MG-631 | Every LLM pairwise A/B in both orders; disagreement becomes a tie or escalation; flip rate recorded | S1117; S1118; S1119; `docs/lab/prompt-kit/07-pairwise-judge.md` | LLM judges show position bias (S1117); verdicts flip when order is swapped and balanced-position calibration helps (S1118); bias is systematic and grows when candidates are close (S1119) | text tasks, not music; no music judge flip rate measured yet | mocked judges produce a tie on disagreement; flip rate per provider on a fixed set; no real spend without an owner cap |
| MG-632 | Blind balanced A/B packages into Bradley-Terry ratings and variant weights; repeated pairs give a consistency rate; owner listening stays pending | S039; S1122; S037; S1114; `docs/lab/engineering-plan.md` | paired comparisons fit Bradley-Terry (S039) with convergent MM estimation (S1122); blind randomised presentation is standard (S037); people mispredict their own recall (S1114); metrics agreed with the owner in 1 of 3 decisive pairs | n = 3 owner pairs; no single-listener reliability figure exists; fixture ratings must be synthetic and labelled | listening-sheet ratings update the ranking; consistency rate shown; answer key outside the listening folder; synthetic fixtures never counted as owner listening |
| MG-633 | Campaigns run song stages for N briefs with Qwen for volume and Claude at leverage points, inside the budget reservation, with checkpoint and resume | S1127; S683; S1103; `docs/lab/production-strategy.md`; `docs/lab/p1/RESULTS.md` | Claude songs cost 0.53-0.68 USD in P1a, Qwen 0 USD but 5-14 minutes; batch results arrive in any order and must be matched by id (S1127); agents need stopping conditions and checkpoints (S683); draft-then-select is a published agent stage (S1103) | budget figures from 2 Claude runs; batch pricing applies only if batches are used | mocked 4-brief run resumes after interruption with no duplicate spend; reservations visible; uncertain requests never resent |
| MG-634 | Map prompt words to presets with an announced fallback; analysis uses the project's profile with weights for every preset | S313; `docs/lab/ai-songwriting-agenda.md` | "lofi", "boom bap" and "pop" gave identical output and unmatched prompts fell back silently; analysis defaulted to the progressive_trance profile; system status should be visible (S313) | single probe, seed 1 | the three prompts select different presets or announce the fallback; every preset has analysis weights |
| MG-635 | Pop, rock, lofi/hip-hop, R&B and trap presets with cited conventions and calibrated bands, no copied songs | S1121; S1120; `docs/lab/ai-songwriting-agenda.md`; `docs/lab/engine-cookbook.md` | 52 presets include none of these genres; rock harmony and melody have published corpus statistics (S1121) and verse/chorus melody-harmony behaviour (S1120) | no verified primary source yet for lofi, R&B or trap conventions; the owning feature must add its own | each preset compiles a gate-passing fixture; conventions cite sources; no artist imitation |
| MG-636 | Per-section engine fallback with an announced note; minimum section bars and register minimums in the catalogue | S398; `docs/lab/engine-cookbook.md`; `docs/lab/songs2/NOTES.md` | 221 generation errors in the sweep, `af_*` engines fail below 5 bars; groove and accompaniment engines need 24 semitones and `bi_*` 15, discoverable only by failing; status changes should be visible (S398) | error counts from one sweep; minimums partly from error messages | full-song compile never fails for one short section; catalogue lists limits; every fallback announced |
| MG-637 | Realize ENERGY TO, VARIATION, DEVELOPMENT, VOICING and CADENCE or mark each as having no effect | S1101; `docs/lab/songs/TRIAL.md`; `docs/lab/pipeline-map.md`; `docs/lab/ep-pilot/REPORT.md` | these constructs are recorded or validated but not generated, and plan ENERGY is not realized in notes; an attribute layer is useful only if attributes control the output (S1101) | source reading plus compiler notes; MuseCoco's attribute stage is a trained model | each directive changes output in a test or produces a visible no-effect warning |
| MG-638 | Suggest register bands per role and flag overlaps across the mix from MGL, the studio and MCP, as proposals only | S002; S120; `docs/lab/songs/TRIAL.md`; `docs/lab/songs2/NOTES.md`; `docs/lab/songs2/collide.py` | part-by-part registers raised synthwave clashes 0.46 to 0.66 while a whole-mix layout cut them to 0.11; moving the neo-soul pad above the vocal cut 0.39 to 0.03; voice separation by register is a perceptual principle (S002, S120) | collision metric is symbolic; layouts tuned by hand on lab songs | suggested layout lowers collisions on the lab songs; suggestions stay proposals |
| MG-639 | Use sccache when installed (never downloaded), embedded debug info where needed, fewer CMake projects; measure clean and incremental times | S1123; S1124; S1125; `docs/lab/engineering/rounds/round4/handoff.md` | sccache supports MSVC via the compiler-launcher variables (S1123, S1124) and needs embedded `/Z7` debug info, set by `CMAKE_MSVC_DEBUG_INFORMATION_FORMAT` with CMP0141 (S1125, S1123); the handoff records the open proposal and the earlier 500 s Release ctest baseline | the launcher page names Makefile and Ninja generators only; no timing measured yet | clean and incremental times before and after recorded; gate and CI green; no behaviour change |
| MG-640 | User-guide chapter on making a song and an album with Claude, Qwen and offline engines, generated from tested catalogues | S1128; `docs/lab/songwriter-guide.md`; `docs/lab/production-strategy.md` | how-to guides should be goal-oriented action sequences without digressions (S1128); the lab guide and strategy give the stages, guards and budget | lab texts are drafts; no quality claims may be carried over | every step names a reachable command or tool; docs check passes; no musical-quality claims |
| MG-641 | Scripted end-to-end journeys with mocked providers from brief to album export, each with a recorded oracle | S683; `docs/lab/production-strategy.md`; `docs/lab/prompt-kit/test-protocol.md` | the strategy defines stages S0..S8 and album checks with guards per stage; the protocol defines what each run logs; agent systems need sandboxed tests with guardrails (S683) | mocks cannot show real model behaviour; protocol not run | every journey passes with recorded oracles; mocks labelled and never counted as real |
| MG-642 | One real full song with Claude and local Qwen (album bible if the cap allows), blocked until the owner sets a new spend cap | S074; S1126; `docs/lab/p1/RESULTS.md`; `.autonomy/evidence/real-runs-20261201` | P1a spent 1.211896 of an approved 1.50 USD with 0 cap refusals and 0 uncertain requests; the spend ledger shows the shared cap state; pricing is per token (S074) | owner cap for Round 5 is pending, so nothing here approves spending; P1a is research, not product evidence | real run evidence within the owner cap with no uncertain resend; stays blocked until the cap exists |
| MG-643 | Full gate, ledger, evidence index, handoff and reconciliation brought up to date; release stays on hold | `docs/lab/engineering/rounds/round4/handoff.md`; `docs/lab/engineering-plan.md` | the Round 4 handoff and the lab plan define what Round 5 must close and what remains backlog | reconciliation evidence does not exist until the round ends | every Round 5 record pass or explicit owner hold; reconciliation and handoff current |

## Sources added

S1100..S1128 (29 sources) are registered in `docs/lab/engineering/research/sources.json` and `docs/lab/engineering/research/source-register.md`:

- LLM composition agents: S1100 ComposerX, S1101 MuseCoco, S1102 CoComposer, S1103 ByteComposer, S1104 ChatMusician.
- LLM music reasoning and tools: S1105 Zhou et al., S1106 Fang et al., S1107 CSyMR-Bench, S1108 Libretto.
- Revision loops: S1109 Self-Refine, S1110 Huang et al.
- Album sequencing: S1111 and S1112 Neto et al., S1113 Herrmann et al.
- Hooks and repetition: S1114 Hooked, S1115 Van Balen et al., S1116 Margulis.
- LLM judges: S1117 Zheng et al., S1118 Wang et al., S1119 Shi et al.
- Melody and harmony in popular music: S1120 Temperley, S1121 Temperley and de Clercq.
- Preference statistics: S1122 Hunter.
- Build and provider documentation: S1123 sccache, S1124 and S1125 CMake, S1126 Qwen3.8-27B model card, S1127 Message
  Batches, S1128 Diataxis how-to guides.

Reused, unchanged: S002, S016, S032, S033, S037, S039, S074, S120, S313, S397, S398, S414, S525, S683, S745.

Dropped because the fetched page did not show them: Libretto's gate pass-rate changes and corpus size; ComposerX's
listener percentages, success rates and cost per piece; the album count of Neto et al. 2024; the position-bias
mitigation of Zheng et al. Excluded candidates are listed in the register.

## Limits

- Most papers were verified at abstract level only; claims are limited to what the abstract or landing page states.
- Lab measurements are quoted as recorded by the research lead and were not re-run; they are symbolic guard readings
  on a handful of lab songs, mostly at three seeds, and nobody has listened to most of them.
- Provider evidence (P1a, MG-607) is one run per cell and partly confounded by the tempo defect fixed in Round 4.
- No verified primary source covers lofi, R&B or trap conventions, cross-track motif recurrence on albums, or
  single-listener reliability; the rows that need them say so.
- Owner decisions (MG-642 spend cap, owner listening for MG-632) remain pending; this note approves nothing.

## Conflicts and open questions

- Strict strong-beat chord fit (lab guard 0.9) versus style norms where verse melodies depart from the harmony
  (S1120): MG-620 and MG-621 keep fit-raising realizations optional and MG-623 makes fit style- and section-aware.
- "Opener has the most energy" versus "tempo peaks mid-album" (P0 section 5): MG-629 uses the defined energy with a
  margin and the inverted-U tempo of S1112.
- Exact chorus repetition versus monotony: only the owner's blind listening can decide (production strategy L6).
- MG-612 concurrently extends `scripts/research_check.py` round scoping; this feature's edit there is minimal and
  the lead merges keeping both.

<!-- note: MG-622 -->
# Anti-gaming melody guards (MG-622)

Design note for the melody guards that `evolve.search`, `evolve.rank` and `evolve.refine` apply by default
(guard table `mg.melody_guards.v1`, `include/midigenesis/evolution/melody_guards.h`). It records each band, where its
value comes from and its limits. The table below is checked against the core table by CTest `core.melody_guards`.

**These are guards on symbolic metrics, not judgements of musical quality.** No listening, user research or
calibration study was done for this feature. The bands are heuristic: they come from the research lead's lab
measurements and the metric registry's typical bands, and they stay heuristic until a calibration on a corpus exists.

## Why guards

- Engine cookbook sweep (`docs/lab/engine-cookbook.md`, finding 1): ranked "more is better", the top leads were
  L-system and cellular-automaton engines (`lsys_dragon_turns`): motif recurrence 0.96 and stepwise 0.95, but interval
  entropy 0.31 and half the range.
- MCP trial (`docs/lab/mcp-trial.md`, lofi_rain_study): the `evolve.search` winner i22 (`contour_flat`) read "in band"
  on every objective while section B2 had become an A4/G4 oscillation with 25 instead of 55 notes; the song-wide
  metrics diluted the damaged section, and the song still failed the hard gate. Proposal P9: optional gate pass and
  default guard objectives.
- Research proposal EP-5 (`docs/lab/engineering-plan.md`): calibrated melody target bands (stepwise about 0.6-0.75,
  interval entropy at least 0.5, range) as default guard objectives and an optional gate-pass requirement.
- Register row: `docs/lab/engineering/research/studio-research-notes.md` (MG-622): S1108 (corpus percentiles are descriptive),
  S032 and S033 (symbolic metrics have limited perceptual meaning), plus the two lab documents above.

## Guard bands

Measured on the regenerated region of each melodic gene (track roles Lead, Winds, Brass; notes starting inside the
section or bar range, highest note per onset) in `evolve.search`, and on the song's melody line (the metric values)
in `evolve.rank` and `evolve.refine`. A region with fewer than 8 intervals has unknown measures: no entropy, stepwise
or range finding fires there.

| band | measure | limit | bound | level | scopes | source |
|---|---|---|---|---|---|---|
| `interval_entropy_floor` | interval_entropy | floor | 0.5 | reject | region, song | EP-5 (interval entropy at least 0.5); cookbook finding 1 (gamed leads at 0.31); mcp-trial i22 |
| `range_ceiling` | range_semitones | ceiling | 36 | reject | region | mcp-trial (pop BRIDGE swept 60 semitones in one bar); register limits shape melodic motion (S120, bibliographic record only); three octaves is a default, not a measured value |
| `stepwise_ceiling` | stepwise_ratio | ceiling | 0.75 | alarm | region, song | EP-5 (stepwise about 0.6-0.75); the MG-622 acceptance makes the 0.75 ceiling a soft alarm; cookbook finding 1 (gamed leads at 0.95) |
| `range_alarm` | range_semitones | ceiling | 24 | alarm | region, song | EP-6 (leads stay within two octaves); at song scope `melody.range_usage` = range / 24 reaches 1.0 |
| `note_count_floor` | note_count_ratio | floor | 0.5 | alarm | region | mcp-trial P9 (note-count floor per regenerated section); i22 kept 25 of 55 notes |

Reject: `evolve.search` rejects the individual (code `evolve.guard.<measure>`); `evolve.rank` lists the version after
every eligible one (`eligible: false`); `evolve.refine` refuses states that add a reject finding the start did not
have. Alarm: reported (`evolve.guard_alarm.<band>`), never a rejection.

## Guard objectives

Added to the caller's objectives (weight 1 each, target sense) by all three tools when guards are on. When the caller
already states an objective on the same metric, the caller's objective is kept and that guard objective is skipped
(the ranking accepts each metric once); the bands above still apply to the metric.

| metric | low | high | source |
|---|---|---|---|
| `melody.interval_entropy` | 0.5 | 0.85 | EP-5; the upper bound sits between the metric registry typical band (0.4..0.8) and maximal spread |
| `melody.stepwise_ratio` | 0.6 | 0.75 | EP-5 (stepwise about 0.6-0.75) |
| `melody.range_usage` | 0.4 | 0.9 | metric registry typical band (`src/analysis/metric_registry.cpp`); cookbook finding 1 (half the range) |

## Switches

- `guards` (default true): `guards: false` restores the earlier ranking, search and refinement semantics exactly
  (checked by golden digests of the pre-feature responses); the response still carries the `guards` block, which
  says the guards are off.
- `require_gate` (default false): a search individual whose result fails the hard gate is rejected with the gate's
  first error code; every stored entry reports `gate_passed`; rank lists gate-failing versions last; refine refuses
  gate-failing states and a gate-failing start (`mcp.evolve.gate_failed`).

## Limits

- The bands are heuristic until calibrated; the gaming cases they come from are single examples (one sweep, one trial).
- Interval entropy and stepwise ratio are read on the first Lead track's melody line at song scope (as the metrics
  do today); EP-20 (whole-melody metrics) may change that line, and the song guards follow the metrics.
- Region guards apply only to melodic roles; a degenerate pad or bass line is not guarded here.
- MG-618 owns the gate's reasons; this feature reads only pass/fail and the first error code.
- Results are measured in `.autonomy/evidence/MG-622/` (sweep and lofi logs); no listening was done.

<!-- note: MG-623 -->
# Song-level metrics (MG-623)

Design note for the `song` metric family (eight metrics, registry family `song`, `src/analysis/metric_song.cpp`),
research proposal EP-4 (`docs/lab/engineering-plan.md`). The formulas are the registry `formula` fields (generated
catalogue: `docs/metrics/metric-catalog.md`); this note records why each exists, where its rules come from and its
limits.

**Descriptors and guards, not quality scores.** No listening, user research or calibration study was done for this
feature. Advisory ranges are documentation defaults. A guard (new registry kind `guard`) flags a likely problem
against the plan or a harmonic convention; a high value says nothing about how good a song sounds.

## Metrics

| id | kind | what it answers | sources |
|---|---|---|---|
| `song.hook_recurrence` | descriptor | does the opening of the first chorus melody return in later choruses (transposition-invariant)? | S1114, S1115, S1116 |
| `song.hook_distinctiveness` | descriptor | does that hook stay out of verse, bridge and other non-chorus melody? | S1114, S1115, S1116 |
| `song.melody_chord_tone_time` | guard | share of melody time on chord tones (fit.py `chord_tone_time`) | fit.py, S1120, S1121 |
| `song.melody_strong_beat_chord_tones` | guard | share of strong-beat melody notes on chord tones (fit.py rule) | fit.py, S1120, S1121 |
| `song.melody_in_scale_time` | guard | share of melody time in the key scale (fit.py `in_scale_time`) | fit.py, S1120, S1121 |
| `song.melody_fit_section_min` | guard | which section's strong beats fit the chords least, and how much | fit.py, S1121 |
| `song.section_contrast` | descriptor | how much consecutive sections (or 8-bar blocks) differ in density, register and active parts | F6, S1121 |
| `song.energy_curve_fit` | guard | does the measured energy follow the shape of the plan's ENERGY values; which section departs most | EP-4, S1121 |

Sources: S1114 Hooked (Burgoyne et al. 2013), S1115 Van Balen et al. 2015, S1116 Margulis 2013, S1120 Temperley
2007, S1121 Temperley and de Clercq 2013 (all already in `docs/lab/engineering/research/sources.json`; register row MG-623 in
`song-craft-register.md`). Lab evidence: `docs/lab/songs/fit.py`, `docs/lab/songs/TRIAL.md`,
`docs/lab/ai-songwriting-agenda.md` (F6).

## Decisions

- **Fit parity with fit.py.** The product re-implements fit.py's documented rules (chord at onset = last chord by
  start containing it; strong beat = bar start, plus two quarter notes later when the numerator is 4; durations for
  time shares), per track for every pitched non-drum track (`melodyChordFitByTrack`, `analyze` key `melodyChordFit`)
  and pooled over the MG-617 melody tracks for the song metrics. CTest `oracle.song_fit` compiles the eight lab songs
  (seed 1) and compares with fit.py on every run.
- **Style-aware.** Planned tensions (`analysis.tensions`, MG-260) count as chord tones; without them the values equal
  fit.py. Rock melodies depart from the harmony more in verses than in choruses (S1120, S1121), so the per-section
  minimum names the weakest section instead of averaging it away.
- **Real confidence on long pieces.** The probe (`generate --prompt "lofi hip hop" --seed 1`, 160 bars) analysed
  from its `.mid` has no sections and `arrangement.section_contrast` reads unknown with confidence 0 (F6). The song
  contrast falls back to 8-bar blocks and takes its confidence from measured bars and pairs (1.0 at 64 bars and three
  pairs). The frozen baseline metric is unchanged.
- **Hook.** First eight melody notes of the first chorus (at least four); best positional interval match in each
  later chorus (recurrence) and in each non-chorus section (distinctiveness). Interval matching follows the
  corpus-relative view of hook features (S1115) and repetition as a recognition aid (S1114, S1116); no catchiness
  claim.
- **Energy.** Measured section energy averages relative density, mean velocity and the share of parts playing; both
  curves are min-max normalized so the comparison is about shape, and the worst section is named. The baseline
  `longform.energy_arc_fit` (correlation with density) stays.

## Limitations

- fit.py is a lab prototype; parity is with its rules, not with listening or a corpus.
- Advisory ranges are uncalibrated; hook and contrast values have no "right" level.
- Hook metrics need sections of type chorus; imported MIDI without sections gives unknown hook, section-minimum and
  energy metrics (fit and contrast still work).
- 8-bar blocks are a convention of popular forms; through-composed pieces may not segment that way.

<!-- note: MG-635 -->
# MG-635 genre presets: conventions and sources

Round 5 research note for MG-635 (research EP-14 in docs/lab/engineering-plan.md; song-craft register row MG-635 in
[song-craft-register.md](#round-5-song-craft-research-register-mg-613)). The engineering plan found that none of the 52 genre profiles
covered pop, rock, lofi/hip-hop, R&B or trap. This note lists, for each new preset, every documented convention with
the register source and locator it rests on, or labels it a general practice convention. Every source was verified by
one read-only page fetch on 2026-12-03; full entries are in docs/lab/engineering/research/sources.json and
docs/lab/engineering/research/source-register.md (S1250..S1258, plus S1120 and S1121 from MG-613).

The presets are starting points for generation. They do not define a genre, and they make no claim of authenticity
and no listening claim. No artist, song or recording is named in the presets or fixtures, and nothing is imitated or
copied. Sources that analyse named works are cited only for general conventions.

## Sources added (S1250..S1258)

| Id | Source | Verification | Locator | Used for |
|---|---|---|---|---|
| S1250 | Neal (2022), Lo-fi Today, Organised Sound 27(1) | full text | 1. Introduction; 2.1; 3.1 | lofi tempo 60-80 BPM, sparse beats, dry close drums, deliberate imperfection |
| S1251 | Winston & Saywood (2019), IASPM Journal 9(2) | abstract | Abstract | lofi hip hop as a distinct genre |
| S1252 | Frane (2017), Music Perception 34(3) | abstract | Abstract | subtle 16th swing, median about 1.2:1 |
| S1253 | Danielsen et al. (2023), Popular Music 42(1) | full text | "The elastic feel of hip-hop ..."; "Five genres - five ways ..." | elastic or laid-back hip-hop/R'n'B timing (wide beat bins); trap close to quantized |
| S1254 | Hein (2016), NYU Music Experience Design Lab | official page | paragraphs on the skeleton, the doubled tempo, syncopation, triplets | trap at about 70 felt / 140 programmed BPM, snare on beat three, 32nd and triplet hats, no swing |
| S1255 | Duinker (2019), Popular Music 38(3) | abstract | Abstract | trap's sparse, slow beats and the role of triplet rhythms |
| S1256 | Hudson (2023), Current Musicology 109/110 | abstract | Abstract | fixed loops of extended chords with an independent bass |
| S1257 | de Clercq (2017), Music Theory Online 23(3) | full text | paragraphs 1.2, 1.7, 2.3, 2.4, 2.6 | verse, prechorus, chorus, bridge; the chorus thicker and higher |
| S1258 | de Clercq & Temperley (2011), Popular Music 30(1) | abstract | Abstract | IV the most common chord after I, often right before the tonic |

The search found no peer-reviewed analysis of trap beats beyond Duinker's flow study, so the beat conventions come from
a university lab page (S1254), and that limit is recorded. Production blogs and encyclopedia pages were considered and
rejected because they are not authoritative.

## Conventions per preset

| Preset | Convention | Parameter | Source |
|---|---|---|---|
| pop | verse, prechorus, chorus, bridge; chorus thicker | form `intro, verse, prechorus, chorus x2, bridge, chorus, outro`; pad enters in later sections | S1257 (1.7, 2.3, 2.4, 2.6) |
| pop | IV frequent, diatonic major | grammar `pop`, C major, one chord per bar | S1258 (abstract) |
| pop | tempo 96-124 BPM | tempo band | general practice convention |
| pop | repeated hook motif | lead `motif_repetition` | general practice convention |
| rock | verse-chorus with a solo | form with `solo` before the last chorus | S1257 (1.7) |
| rock | IV before the tonic | grammar `pop`, E major | S1258 (abstract); S1121 (corpus record) |
| rock | lead apart from the chords in verses | lead `call_response`, no chord-tone snapping claim | S1120 (abstract) |
| rock | tempo 100-140, live-band spread | tempo band; humanization timing 0.4 | general practice convention |
| lofi_hiphop | 60-80 BPM, sparse beats | tempo 60-84 (default 74); four roles | S1250 (Introduction; 3.1) |
| lofi_hiphop | subtle 16th swing about 1.2:1 | groove `swing_16th` at 0.25 (ratio 1.18:1) | S1252 (abstract) |
| lofi_hiphop | relaxed, off-grid placement | humanization timing 0.5 | S1253 ("The elastic feel of hip-hop") |
| lofi_hiphop | short chord loop | one chord per bar, jazz grammar (seventh chords) | S1250 (3.1: four-chord loop); seventh chords are a general practice convention |
| rnb | loops of extended chords over an independent bass | jazz grammar, one chord per bar, `bi_syncopated_anticipation` bass | S1256 (abstract) |
| rnb | elastic, laid-back timing | groove `laid_back` at 0.25; humanization 0.5 | S1253 |
| rnb | tempo 60-100 BPM; strings in choruses | tempo band; strings enter later | general practice convention |
| trap | about 70 BPM felt, programmed near 140, snare on three | tempo 130-160 (default 140); `drums_half_time` | S1254 |
| trap | triplet figures, no swing | `rg_hemiola` percussion layer; groove `straight` | S1254; S1255 (abstract) |
| trap | close-to-quantized timing | humanization timing 0.1, 4 ticks maximum | S1253 |
| trap | sparse, slow-feeling beats | five sparse roles; two bars per chord | S1255 (abstract) |

## Swing mapping

The `swing_16th` groove delays each even sixteenth by one third of the amount, measured in sixteenth steps. A long
to short ratio of 1.2:1 needs a delay of 0.091 step. At amount 0.25 the delay is 0.083 step, which gives a ratio of
1.18:1, the nearest value on the quarter-step grid that the profile descriptors use.

## Calibrated bands

Each new profile carries calibrated metric bands (`GenreProfile::bands`). For each band, the profile's own default
request was composed with seeds 1..8. The band runs from the lowest observed value minus 0.05 to the highest plus
0.05, clamped to 0..1 and rounded outward to two decimals. Every band metric also appears in the preset's weight
profile. The bands describe synthetic output of this engine, not a corpus. They are neither targets for quality nor
claims about real recordings. The values and raw measurements are in .autonomy/evidence/MG-635/calibration.log, and
the CTest `core.genre_presets` re-measures them on every run.

## Fixtures

tests/fixtures/mgl/genres/<id>.mgl holds one original plan per preset. Each uses the preset's tempo band, metre,
default key and engines; it lints with no errors, compiles and passes the hard gate (CTest `core.genre_presets`).

## Limits

- Abstract-level sources (S1251, S1252, S1255, S1256, S1258) support only the claims stated in their abstracts.
- S1254 is a lab blog post, not peer reviewed.
- No source states a tempo band for pop, rock or R&B; those bands are labelled general practice conventions.
- Prompt aliases ("hip hop", "R and B") are MG-634's scope.
