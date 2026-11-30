# MG-304 Human-AI guidelines: traceability for Studio 2.0

Round 3 research note. Access date for every source: 2026-11-30. Validate with
`python -I scripts/round3_research_check.py --feature MG-304` (CTest `research.round3_mg304`).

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
| G2 | Make clear how well the system can do what it can do | Initially | Every result states that symbolic metrics are estimates, separates them from taste and listening, and labels provider output as nondeterministic; unknown cost or usage is shown as unknown. | No quality score presented as musical truth; no promise of quality or originality. | A high metric score is presented as "good music", or a missing usage figure is shown as zero cost. | Automated: candidate and compare views render the estimate label and "unknown" usage for a fixture with no reported usage. | MG-313, MG-463, MG-502 | partially present (baseline) | S310, S311; baseline `src/ai/budget.cpp` |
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
estimate and provider-usage handling in `src/ai/budget.cpp` and `docs/guides/provider-operations.md` (G2, G16, G17:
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
