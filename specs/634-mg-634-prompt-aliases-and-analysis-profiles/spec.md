# Feature Specification: MG-634 Prompt aliases and analysis profiles

**Feature Branch**: `feat/mg-634-aliases` (spec directory `634-mg-634-prompt-aliases-and-analysis-profiles`)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "MG-634 Prompt aliases and analysis profiles: Map prompt words to presets with an announced fallback and make analysis use the project's profile with weights for every preset (research EP-13). Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: \"lofi\", \"boom bap\" and \"pop\" select different presets or announce the fallback; every preset has analysis weights. Preserve existing functionality and approved Round 4 decisions."

## Background

The research lead measured two defects in the offline path (research EP-13; docs/lab/ai-songwriting-agenda.md
findings F1 and F2; docs/lab/paper/handoff.md section 5 item 1 on branch research/paper):

- **F1 / X2**: a prose prompt naming a genre the offline prompt reader does not know silently becomes the default
  genre. "lofi hip hop", "boom bap beat" and "upbeat pop song with a catchy chorus" all produced the same song; in the
  paper's X2 run 18 of 24 prose briefs naming a genre became progressive trance, with no notice.
- **F2**: analysis scores every piece with one fixed profile unless told otherwise, and only some presets have
  analysis weights, so asking for the weights of most presets prints no composite score at all.

This feature adds a documented, deterministic table that maps prompt words to presets, makes every fallback announced
(saying that no genre word matched and naming the preset used instead), and gives every preset in the catalogue
analysis weights, with analysis defaulting to the project's own preset.

**Predecessor divergence**: MG-633 (provider batch campaigns) is the plan's predecessor and is not started. This
feature does not depend on it: it touches the offline prompt reader and the analysis profiles only. The branch starts
from MG-635 (genre presets: pop, rock, lofi_hiphop, rnb, trap; 57 presets), which is not merged into main yet.

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented, reversible defaults (Round 5 agent rules); no owner approval is claimed.

- Q: Where and how does the command line announce the preset choice for a prompt? → A: One stdout line before the
  "wrote" line: `prompt preset: <id> (matched "<phrase>")` on a match, or `notice: <announcement>` on a fallback; an
  "also matched" list is appended on the match line when other genres were seen. Exit status is unchanged.
- Q: How can someone inspect the alias table or a prompt's resolution without generating? → A: A new command line
  command `midigenesis aliases` lists `phrase<TAB>preset<TAB>origin` rows with a final count line, and
  `midigenesis aliases --resolve TEXT` prints the resolution (preset, matched phrase, also-matched, fallback,
  announcement) as JSON. The guide document is regenerated from this actual output.
- Q: What does analysis print about the profile it used? → A: The composite object gains `basis` (authored,
  derived:<profile> or neutral) and `source` (explicit, project or default); with source default a `profileNote`
  announces the default profile; an unknown explicit name prints `compositeError` with the unknown-profile message
  and no composite; the exit status stays 0 as before (metrics are still printed).
- Q: Is anything persisted? → A: No. The alias table and weights are program data; the project's existing preset
  metadata is the analysis default; no project, workspace or schema change.
- Q: How does the simple studio flow carry the resolution? → A: The core simple-request builder exposes the prompt
  resolution to its caller (an optional output), so the studio can show it; showing it in the Qt status area is a
  follow-up if no existing surface takes text. When the person picked a style explicitly, the prompt resolution is
  not applied and no fallback notice is produced.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A genre word in a prompt picks the matching preset (Priority: P1)

A person (or an AI agent) types a short prompt such as "lofi hip hop", "boom bap beat" or "upbeat pop song with a
catchy chorus" and generates offline. The song follows the named genre's preset, and the tool says which word chose
which preset.

**Why this priority**: it is the measured defect; without it the prompt path ignores the request for the genres people
ask for most.

**Independent Test**: generate from each of the three prompts with the same seed and compare the chosen preset and the
printed mapping line.

**Acceptance Scenarios**:

1. **Given** the prompt "lofi hip hop", **When** generating offline, **Then** the preset is lofi_hiphop and the output
   names the word that matched.
2. **Given** the prompt "boom bap beat", **When** generating offline, **Then** the preset is boom_bap.
3. **Given** the prompt "upbeat pop song with a catchy chorus", **When** generating offline, **Then** the preset is pop.
4. **Given** the three prompts above with the same seed, **Then** the three chosen presets are pairwise different.

---

### User Story 2 - No genre recognised: the fallback is announced (Priority: P1)

A person types a prompt with no recognised genre word ("a song about the sea") or a genre the catalogue does not have
("reggaeton anthem"). The tool still generates, with the default preset, and says plainly that no genre word matched
and which preset it used instead.

**Why this priority**: the Round 4 rule forbids silent fallback; the research accept criterion asks for 0 silent
fallbacks.

**Independent Test**: resolve a prompt with no alias and check the announcement text names the fallback preset.

**Acceptance Scenarios**:

1. **Given** "a song about the sea", **When** generating offline, **Then** a notice says that no genre word matched a
   preset and names the fallback preset used.
2. **Given** an empty prompt, **Then** the same announced fallback applies.

---

### User Story 3 - Several genre words: the choice is explained (Priority: P2)

A prompt mentions more than one genre ("jazz and rock fusion"). The tool picks one deterministically by a documented
rule and says which other genre words it also saw and did not use.

**Independent Test**: resolve a mixed prompt and check the chosen preset and the "also matched" notice.

**Acceptance Scenarios**:

1. **Given** "jazz and rock fusion", **Then** the earliest genre phrase wins (jazz) and the notice lists rock as also
   matched and not used.
2. **Given** "lo-fi", "Lo Fi", "LOFI" or "lofi   hip-hop", **Then** all resolve to lofi_hiphop (case, hyphen and
   spacing do not matter).
3. **Given** "popular music" or "rocket launch", **Then** "pop" and "rock" do not match inside a longer word.

---

### User Story 4 - Analysis uses the project's preset, and every preset has weights (Priority: P1)

A person analyses a project generated from any of the 57 presets. The composite score uses that project's preset
profile by default; asking for any preset's weights explicitly also works. Each profile says whether its weights are
authored for the genre, derived from a related authored profile, or deliberately neutral.

**Independent Test**: for every preset id, ask for its analysis weights; all succeed, are normalised and use catalogued
metrics; analysing a lofi project reports the lofi_hiphop profile.

**Acceptance Scenarios**:

1. **Given** a project whose preset is lofi_hiphop, **When** analysed without naming weights, **Then** the composite
   reports profile lofi_hiphop.
2. **Given** any of the 57 preset ids, **When** analysed with that id as weights, **Then** a composite is printed and
   its basis (authored, derived or neutral) is shown.
3. **Given** an unknown weights name, **Then** analysis says the profile is unknown instead of silently printing no
   composite.
4. **Given** a file with no preset recorded, **Then** analysis announces that it used the default profile.

---

### User Story 5 - The alias table is documented (Priority: P3)

A person or agent can list the alias table (phrase, preset) and see how a prompt would resolve before generating.

**Independent Test**: list the aliases and check every preset is reachable by at least its own name.

### Edge Cases

- Prompt with only punctuation or whitespace: announced fallback.
- Genre word inside another word ("popcorn", "trapped", "rockets"): no match.
- Alias that would name a preset not in the catalogue: rejected by the table self-check (test fails).
- Two aliases sharing a phrase for different presets: rejected by the table self-check.
- Overlapping phrases at the same start ("lofi" and "lofi hip hop"): the longer phrase wins.
- Prompts saying only "rock", "hip hop" or "waltz": intended output changes (rock, boom_bap, folk_waltz); see
  Assumptions.
- A prompt that names a genre and an explicit --preset: the explicit preset wins (existing behaviour) and nothing
  about the prompt genre is hidden: the command line prints `prompt preset: <id> overridden by --preset <id2>` (or
  "no genre word matched; overridden by ...").
- A prompt in the simple studio flow with a style the person chose explicitly: the chosen style wins, the
  prompt's genre words are not applied, and the status text names the style as "<style> (chosen style)", so the
  preset used is never hidden. Unlike the command line, the studio does not also show which preset the prompt words
  would have selected (the person's choice is visible in the same form); this difference is intended.
- Explicit weights name that is unknown: error message, no composite, exit status unchanged.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The offline prompt reader MUST map genre phrases to preset ids through one deterministic alias table
  that covers every preset's id and display name plus curated synonyms, including "lofi"/"lo-fi"/"lo fi" ->
  lofi_hiphop, "boom bap" -> boom_bap, "pop" -> pop, "rock" -> rock, "r&b"/"rnb" -> rnb and "trap" -> trap.
- **FR-002**: Matching MUST be case-insensitive, treat hyphens, underscores, punctuation and repeated spaces as single
  word separators, and match only whole words.
- **FR-003**: When several phrases match, the phrase starting earliest wins; at the same start, the longest wins. The
  other matched presets MUST be reported as "also matched, not used".
- **FR-004**: When no phrase matches, the reader MUST use the documented fallback preset and produce an announcement
  naming the fallback preset and saying that no genre word matched; the fallback is never silent.
- **FR-005**: Every place that turns a prompt into a plan offline MUST use the resolution, as follows (complete list):
  - command line `generate --prompt`: MUST print it (matched line, fallback notice, or "overridden by --preset");
  - simple studio flow: MUST expose it to the studio, which shows it in the page's status text;
  - composition wizard (prompt field): MUST show which words chose the genre, or that none matched and the genre field
    was left as it is;
  - algorithmic planner fallback report (no provider, or provider failed): MUST carry it as a preset note;
  - lead composer: MUST take the resolved preset as the brief's genre when the brief names none; when no genre word
    matched it keeps its existing announced default (a lead constraint naming the default profile);
  - comparative benchmark: excluded on purpose; the frozen Round 2 protocol keeps the genre reading it was run with so
    its committed report cells stay reproducible (research R10).
  Built limitations: the structured-provider fallback report (used only by the main window's AI generation) does not
  carry the preset note yet, and the main window does not display the preset note of either fallback report; the
  command line never uses a provider and prints the resolution itself.
- **FR-006**: The alias table MUST be listable (phrase, preset) and a prompt's resolution MUST be inspectable without
  generating.
- **FR-007**: Every preset in the catalogue MUST have analysis weights: authored, derived from a named authored
  profile, or explicitly neutral, with the basis recorded and shown.
- **FR-008**: Weights MUST be normalised (sum 1), non-negative and name only catalogued metrics; existing authored
  profiles MUST keep their weights unchanged.
- **FR-009**: Analysis without explicit weights MUST use the project's recorded preset; when none is recorded it MUST
  announce the default profile it used; an unknown explicit weights name MUST be reported.
- **FR-010**: The resolver and weight profiles MUST live in the Qt-free core and make no network access.

### Non-functional Requirements

- **NFR-001**: Resolution is deterministic: the same prompt always resolves the same way regardless of seed.
- **NFR-002**: Resolution of a 4 KB prompt completes in well under the time of one generation (linear in prompt length
  times table size).
- **NFR-003**: Prompts are not logged or sent anywhere by this feature.

### Non-goals

- No language model, embedding or fuzzy matching; no spelling correction.
- No new presets (MG-635 owns them); no change to how a preset composes.
- No change to provider (Claude/Qwen) planning: a provider's plan names its own genre; only the offline path changes.
- No retuning of existing authored weight profiles.

### Key Entities

- **Preset alias**: a normalised phrase and the preset id it selects, with the reason it exists (preset id, preset
  name, or curated synonym).
- **Prompt resolution**: the chosen preset, the matched phrase and its position, the other matched presets, whether a
  fallback was used, and the announcement text.
- **Analysis weight profile**: preset id, metric weights, optional targets, and basis (authored, derived from a named
  profile, or neutral).

### Invariants and evidence

- The feature adds no mutation path: song workspace revisions, locks, approvals, durability and consent are not
  touched; generation still goes through the existing request paths.
- Analysis source rules: an explicit weights name is `explicit` (unknown -> error, no composite); otherwise a recorded
  preset with a profile is `project`; otherwise (no preset recorded, or a recorded preset that has no profile) the
  default profile is used with source `default` and an announcement naming it.
- Evidence: a red-phase test log before implementation and raw build/test logs with the source revision under
  `.autonomy/evidence/MG-634/`.

### Data ownership

- The alias table and weight profiles are read-only program data in the core; nothing new is persisted in projects.
  A project's preset (already recorded at generation) remains the source for the default analysis profile.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: "lofi", "boom bap" and "pop" resolve to three different presets (lofi_hiphop, boom_bap, pop).
- **SC-002**: 0 silent fallbacks on the fallback test set: the nine prompts "a song about the sea", "" (empty), "   "
  (spaces), "!!!", "reggaeton anthem", "popular music", "rocket launch", "trapped in a lift" and "popcorn" each
  resolve with fallback set and an announcement naming progressive_trance (core check `core.preset_aliases`); the
  algorithmic planner's fallback report carries that announcement for "a song about the sea" (same check); and the
  command line prints it for that prompt in both `aliases --resolve` and `generate --prompt` (`cli.aliases_resolve_fallback`,
  `cli.prompt_preset_fallback`).
- **SC-003**: 57 of 57 presets have analysis weights with a recorded basis.
- **SC-004**: Every preset is reachable from a prompt by its own id or name (57 of 57).
- **SC-005**: Existing regression suites for analysis, presets, command line, MCP, benchmark and orchestration stay
  green with no committed fixture, golden hash or report changed: the 15 authored weight profiles keep their values,
  prompts with no genre word keep their output (same fallback preset), and the frozen Round 2 comparative report keeps
  every cell (its prompts keep their original genre reading). Output may change only for prompts that newly match a
  preset (the intended changes in Assumptions), which no committed fixture records; if a committed fixture or hash
  ever has to change, it is regenerated from actual output and the change is explained in the evidence README under
  `.autonomy/evidence/MG-634/`.

## Assumptions

- The fallback preset stays progressive_trance (the historical default) so that prompts without a genre keep their
  existing output; the change is that it is announced.
- "rock" now selects the MG-635 rock preset; "progressive rock" and "prog rock" still select progressive_rock (the
  longer phrase wins). This deliberately changes the output of prompts saying only "rock".
- "hip hop" alone selects boom_bap, the catalogue's general hip-hop preset, while "lofi hip hop" selects lofi_hiphop
  (earliest phrase wins). This is an intended change: "hip hop" previously matched nothing and silently became
  progressive_trance.
- "waltz" now selects folk_waltz (still in 3/4) instead of only setting 3/4 on the default preset. This is an intended
  change.
- These three intended changes ("rock", "hip hop", "waltz") are the same list as research R4 and the Edge Cases.
- Derived weights inherit from the authored profile of the same family; acoustic presets with no authored analogue use
  neutral (common-only) weights. Weights are guards, not quality judgements.
