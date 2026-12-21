# Feature Specification: The prompt compiler names the words it does not support (MG-2207)

**Feature Branch**: `feat/g-prompt-checks`

**Created**: 2026-12-21

**Status**: Draft

**Input**: User description: "MG-2207, RS-004 residual (source CAP-0566, E-IDEA-0029; nearest MG-674, MG-716). The
offline prompt compiler announces an unstated key and tempo beside the plan, but silently drops words it does not
support. AC-1: when a prompt contains words that the prompt compiler does not support, the compile result names each
unsupported word in a notice beside the plan, as it already does for an unstated key. Test
backlog.cap_0566.ac01_name_unsupported_prompt_words (planted fail: unsupported words are dropped with no notice)."

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A musician sees which words of the prompt had no effect (Priority: P1)

A musician makes a song offline from a prompt such as "fast dark techno with a wobbly 808 bass". The offline planner
reads the genre, the mood and the bass part, but has no meaning for "fast", "wobbly" or "808". Today those words vanish
without a trace, and the musician believes they shaped the song. After this feature, beside the plan (where the key and
tempo notices already appear) the musician reads one notice naming exactly those words, so they can rephrase, for
example by stating "140 bpm".

**Why this priority**: it is the whole feature; a silently dropped word is the same kind of hidden default that the key
and tempo notices were added to remove.

**Independent Test**: plan the prompt above offline and read the notice beside the plan; plan a prompt that has only
supported words and read no such notice.

**Acceptance Scenarios**:

1. **Given** the prompt "fast dark techno with a wobbly 808 bass", **When** it is planned offline, **Then** the report
   beside the plan carries the notice `notice: unsupported words ignored: "fast", "wobbly", "808"` and the plan is the
   same as the plan of the prompt without those words.
2. **Given** a prompt whose every word is supported or common ("dark techno in E minor at 128 bpm with a bass"),
   **When** it is planned offline, **Then** no unsupported-word notice is given (the notice text is empty).
3. **Given** the same prompt on `generate --prompt ...`, **When** the song is written, **Then** the notice is printed
   on its own line after the key and tempo lines, and the MIDI file and project are byte-identical to before this
   feature.
4. **Given** the planted fault (the notice is not produced, so unsupported words are dropped with no notice), **When**
   the acceptance test runs, **Then** it fails and names the prompt whose notice is missing.

### Edge Cases

- A word given twice, or in other letter case ("Fast ... fast"), is named once, as first written, in the order of the
  prompt.
- Common words that ask for nothing by themselves ("a", "the", "with", "song", "in", "at", "bpm" and the like, a fixed
  list) are never named.
- A word that is part of the genre phrase the compiler matched ("drum and bass", "progressive trance") is never named,
  even when the same genre is still found without it.
- A word that has an effect only together with another one (a number before "bpm", "minor" after a tonic, a number
  before "minutes") is not named, because removing it changes the result.
- A word that the compiler reads by part ("darkness" sets the mood dark, "guitars" adds a guitar) is supported: the
  notice names what the compiler really ignores, not what a reader might expect.
- A genre word that names no preset ("polka") is already announced by the preset notice (its suggestions), so it is
  read and not named again.
- An empty prompt, or one with no unsupported word, gives an empty notice and no printed line.
- When a configured model makes the plan, the model reads the whole prompt, so no unsupported-word notice is given;
  the notice belongs to the offline planner, as the key notice does.
- `--preset`, `--key` or `--tempo` on the command line do not change which words are named: the notice describes the
  prompt compiler's reading of the prompt only.

## Clarifications

### Session 2026-12-21

- Q: Should the notice also be written into the saved project's metadata, as the key line is? → A: No; it is printed
  and reported only, so saved projects stay byte-identical (lead default, reversible; FR-007).
- Q: Should the `lab` commands' JSON constraint record gain the word list? → A: No; this feature changes only the
  offline planning report and `generate --prompt` output, so lab outputs stay byte-identical (lead default; FR-010).
- Q: Is there a limit on prompt length for the word check? → A: Prompts of up to 2,000 words are checked in full; a
  longer prompt gets the notice `notice: prompt too long to check for unsupported words` instead of a list, so the
  check never makes planning slow (lead default; FR-011).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The prompt compiler MUST offer the list of the prompt's unsupported words: each word whose removal leaves
  the compile result unchanged and which, on its own, compiles to the same result as an empty prompt; minus the fixed
  common-word list and the words of the matched genre phrase.
- **FR-002**: A "word" MUST be a run of letters or digits (non-ASCII bytes count as letters), keeping a `-`, `'`, `.`,
  `/` or `#` that sits between two such characters or ends a note name ("F#"); everything else separates words.
- **FR-003**: The list MUST name each unsupported word once (letter case ignored for repeats), as first written, in the
  order of the prompt.
- **FR-004**: The compile result's reading MUST be compared on everything the planner uses: genre and how it was
  matched, tempo (and accelerando bounds, whether stated, range, note-value conversion), key, length, metre,
  instruments, mood, creativity, complexity and the conflict list.
- **FR-005**: The offline planning report MUST carry the notice beside the existing key and tempo notices, in the form
  `notice: unsupported words ignored: "w1", "w2"` (words in double quotes, comma-separated), and an empty text when no
  word is unsupported.
- **FR-006**: `generate --prompt` MUST print the notice on its own line after the key and tempo lines when it is not
  empty, and print nothing more when it is empty.
- **FR-007**: The notice MUST NOT change the plan, the song, the written MIDI file, the saved project or any other
  stored output; the plan of a prompt is byte-identical with and without this feature.
- **FR-008**: The feature MUST stay offline and contact no provider; the code lives in the Qt-free core.
- **FR-009**: The acceptance test `backlog.cap_0566.ac01_name_unsupported_prompt_words` MUST check the scenarios above
  on a fixed list of prompts (with unsupported words, without them, repeats, genre phrase words, combined words) and
  MUST fail on the planted fault, where the notice is replaced by an empty one.
- **FR-010**: The `lab` commands' outputs and every other caller of the prompt compiler MUST stay unchanged.
- **FR-011**: A prompt of more than 2,000 words MUST NOT be checked word by word; its notice MUST read
  `notice: prompt too long to check for unsupported words`.

### Key Entities

- **Unsupported word**: a word of the prompt that the offline prompt compiler ignores (FR-001).
- **Unsupported-word notice**: one line of text beside the plan naming every unsupported word (FR-005).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For every prompt of the test's list, the notice names exactly the expected words (0 missing, 0 extra).
- **SC-002**: For the prompts of the existing key and tempo checks, the plans, key notes and tempo notes are unchanged
  (0 differences), and the planted fault makes the acceptance test fail.
- **SC-003**: No stored output changes: no golden, MIDI file or project fixture is edited by this feature.

## Assumptions

- "Beside the plan" means the offline planning report that already holds the key and tempo notices, and the
  `generate --prompt` output that already prints them; the GUI does not show the key notice today and is not changed.
- The notice is not written into the saved project's metadata (unlike the key line), so saved projects stay
  byte-identical (FR-007); adding it there would be a separate, versioned change.
- The common-word list is fixed in the code and documented with it; changing it changes only the notice.
- The composer brief's own unused-word list (MG-3110, another branch) reads briefs, not the prompt compiler; the two may
  later share the word reading, which is outside this feature.
