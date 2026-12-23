# Feature Specification: The critique check compares a sentence with the right finding (MG-4291)

**Feature Branch**: `fix/mg-4291-critique-check`

**Created**: 2026-12-23

**Status**: Draft

**Input**: Research R67 and R70, 2026-12-23: "`studio critique check` rejects true sentences and passes wrong ones." In the recorded run E48 all 377 sentences
called contradicted equal one of the critic's own findings. Repeated on main at 49800e2232 with the song main-05: 30 of the critic's 64 own sentences are rejected, and
"harmony.dissonance_rate is 0.195 in bar 17." is called supported although this value was measured in bar 16.

## Clarifications

### Session 2026-12-23

No person was asked. Each answer is the careful and reversible default.

- Q: Must the bars of a sentence equal the bars of the finding, or is it enough that they lie inside? → A: They must be equal. A value measured over bars 1 to 16 says
  nothing about bar 7 alone (FR-002).
- Q: When does a finding lie "in" a section that a sentence names? → A: When all its bars lie in it. A finding across two sections is found by its bars only (FR-005).
- Q: What if several findings fit the place, for example two tracks over the same bars? → A: The sentence is supported when its value fits one of them, because the
  sentence did not say which one it means. If it names the track, only that track's finding counts (FR-003, FR-006).
- Q: What if the sentence names a track that no finding carries, or a word that only looks like a track name ("the BASS track is ...")? → A: The track is not judged, as
  today, so that no true sentence is lost to a misread word (FR-006).
- Q: Which mark does a sentence get when no finding of its measure is at its place? → A (the lead, asked by research; it replaces the first answer, "contradicted" in every case): it
  depends on the value. If the value belongs to a finding of this measure elsewhere: "contradicted: locator", the typical wrong bar. If it belongs to no finding of this measure:
  "unsupported: no_finding_at_place", because the check knows nothing about that place. A sentence without a value stays "contradicted: locator" (FR-004, FR-015).
- Q: What if the sentence gives a value and names a section that the song does not have, for example "in the chorus" when the sections are called CHORUS_1 and CHORUS_2? → A (the lead): "unsupported",
  with the same reason. The check cannot know which section is meant (FR-015).
- Q: How can marks made before this change be told from marks made after it? (added by the lead the same day) → A: A new report with marks names the version of the checker, 2.
  A report without a version was made by version 1. Stored reports are not changed (FR-014).
- Q: Do the other answers with labels name the version too: the command, the MCP tool, the error rates and the consistency check? (after the independent reading) → A (the lead): Yes, every one.
  A comment that could not be checked has no labels and names no version (FR-014).
- Q: What is a sentence compared with that names a track, but no bars and no section? → A (the lead, after research's rule): with nothing. It is not clear whether it means the whole song or
  one finding of that track, so it is "not checkable: track_without_place", and never compared with the value of the whole song without saying so (FR-016).
- Q: Which spellings of a range of bars does the check read? (after the second independent reading; no person was asked) → A: "5-8" with a hyphen or a minus sign, with or without
  spaces around it, or a long dash (one as wide as the letter M only without spaces), "5 to 8", "5 through 8", and "5 and 6" for two bars that follow each other. Language models often write the long dash. Before, only "5-8" and "5 to 8" were read and
  every other spelling counted as bar 5 alone (FR-017).
- Q: Is "bars 5 and 9" a range? → A: No. It names two single bars, and the bars between them were not meant. It is read as before, by its first bar. This is a known limit (Edge Cases).
- Q: What about a model's comment that repeats the deviation of a finding instead of its value? → A (the lead): a known limit of this version. The model is sent the deviation and not the value.
  What is sent does not change here; the repair gets an id of its own (Edge Cases).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A true sentence about bars is supported (Priority: P1)

A person has a critique of a song checked. A sentence repeats exactly what was measured: the measure, the value and the bars. Today such a sentence can get the mark
"contradicted", because the check compares it with another finding of the same measure in the same section, or because the finding reaches across two sections.

**Why this priority**: a mark on a true sentence makes a person distrust a right comment and change music that was judged correctly.

**Independent Test**: write one sentence for each finding of a made-up song and check them all.

**Acceptance Scenarios**:

1. **Given** a song with several findings, **When** one sentence for each finding (measure, value, bars) is checked, **Then** every sentence is supported and none is marked.
2. **Given** two findings of one measure in one section, **When** a sentence about the second one is checked, **Then** it is supported and the second finding is named as its source.
3. **Given** one finding that starts in one section and ends in the next, **When** a sentence with its bars is checked, **Then** it is supported.
4. **Given** two tracks with a finding of the same measure over the same bars, **When** a sentence about each is checked, **Then** both are supported.
5. **Given** a finding over bars 5 to 8, **When** a sentence writes these bars as "5-8", "5–8", "5 – 8", "5 to 8" or "5 through 8", **Then** it is supported in each spelling.

---

### User Story 2 - A wrong place is not supported (Priority: P1)

A comment names the right value but a bar where it was not measured. Today it passes when the bar lies in the same section.

**Why this priority**: the check exists to catch such sentences. A person who follows the comment changes the wrong bar.

**Independent Test**: move each sentence of story 1 to bars without that finding and check again.

**Acceptance Scenarios**:

1. **Given** a finding in bar 16 and none in bar 17, **When** the sentence with the same value says bar 17, **Then** it is contradicted with the reason "locator" (wrong place).
2. **Given** findings of one measure in bar 2 and in bar 7, **When** a sentence gives the value of bar 2 for bar 7, **Then** it is contradicted with the reason "number".
3. **Given** a finding over a whole track, **When** a sentence gives its value for one bar only, **Then** it is not supported.
4. **Given** findings of two tracks over the same bars, **When** a sentence gives the value of one track and names the other, **Then** it is not supported.
5. **Given** a bar without a finding, **When** a sentence gives the value that is right for this bar and no finding of the measure has that value, **Then** it is unsupported with the
   reason "no_finding_at_place" and not contradicted.

---

### User Story 3 - The marks on a model's comment follow the same rule (Priority: P1)

The song critic can ask a model for a comment on its findings. The product marks wrong statements in that comment. The person reads the marked text.

**Why this priority**: this is where a person meets the check without asking for it.

**Independent Test**: let a stand-in model answer with one true and one moved sentence and read the marked text.

**Acceptance Scenarios**:

1. **Given** a comment that repeats two findings of one measure in one section, **When** the critic's report is made, **Then** both sentences stay unmarked.
2. **Given** a comment that puts a finding's value in a bar without that finding, **When** the report is made, **Then** the sentence carries the mark and no text is removed.
3. **Given** a new report with a checked comment, **When** it is read, **Then** it names checker version 2.
4. **Given** a report that was stored before this change, **When** it is shown, **Then** it has the marks it was stored with and no version.

---

### User Story 4 - A sentence that names only a section (Priority: P2)

A comment says "in the chorus" and gives no bars. Several findings can lie in that section.

**Why this priority**: less common than sentences with bars, but the same fault rejects them.

**Independent Test**: two findings in one section and one sentence for each that names only the section.

**Acceptance Scenarios**:

1. **Given** two findings of one measure in one section, **When** a sentence names the section and the value of either, **Then** it is supported.
2. **Given** the same song, **When** the value fits none of the findings in that section, **Then** the sentence is contradicted with the reason "number".
3. **Given** a sentence with a value that names a track, but no bars and no section, **When** it is checked, **Then** it is not checkable with the reason "track_without_place", whatever the
   value is, and it carries no mark.

### Edge Cases

- Facts from a file made earlier hold a section but no bars: they are judged as before, by their section.
- A song without sections: findings still have bars, so sentences about bars can be checked.
- Two sections with the same name: a finding inside either of them counts for that name.
- A sentence names a section and bars: both must fit the finding.
- A sentence with bars or a section names a track that no finding carries: the track is not judged, as today.
- A sentence names a track without bars or a section ("on track BASS", "the BASS track's", "this track"): not checkable, also when no finding carries the name.
- The measured facts that one check prints are given to the next check as its facts: the labels are the same.
- "In the chorus" with a value, for a section called CHORUS_1: a known limit. The sentence is unsupported, not contradicted. Without a value it stays contradicted (FR-004).
- "In the chorus, bars 9-12" for a section called CHORUS_1: the same known limit. The bars alone would settle it, but section and bars must both fit, so the sentence is unsupported.
- A finding across two sections and a sentence that names only one of them: not supported, because the value was measured over both.
- A range is written in another spelling (long dash, minus sign, spaces, "through", "and" between two bars that follow each other): read like "5-8". With wrong bars it is marked like any other.
- A dash or "to" after a bar with a number that has decimals or a percent sign ("in bar 5 - 0.20 is measured"): the number is not read as the end of a range. A whole number there ("bar 5 - 12 leaps") is read as one; this is a known limit. A long dash with spaces that is as wide as a letter M ("bar 5 — 12 leaps") separates two parts of a sentence and is not read as a range either.
- "Bars 5 and 9", "between bars 5 and 8", "bar 5 to bar 8": known limits. Only the first bar is read, and a second number after "and" is judged as a sentence of its own ("8." is unsupported: unknown_metric). When the bars stand first ("Between bars 5 and 8, ... is 0.20"), the second number is read as the value and the sentence is marked.
- A comment that repeats the deviation of a finding ("deviates by 0.35 in bars 5-8"): a known limit. The model is sent the measure, the bars, the track and the deviation of a finding, but not its value. The check compares the number with the value and marks the sentence, although it is faithful.
- The value of one track in a sentence that names the other before the word "track" ("the BASS track ... in bars 1-8"): a known limit. Only a name after the word is read, so the sentence is supported when its value fits a finding at these bars.
- A sentence without a value that names one bar of a longer finding ("peaks in bar 6" for a finding over bars 5-8): contradicted with the reason `locator`, as FR-004 says.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every finding used as a fact MUST keep its first bar, its last bar and, when it belongs to one track, the name of that track.
- **FR-002**: For a sentence with bars, the check MUST look at all findings of its measure and choose one whose first and last bar equal the bars of the sentence.
- **FR-003**: Only then MUST the value be compared. When several findings fit the place, the sentence is supported when its value fits one of them.
- **FR-004**: When a finding fits the place but not the value, the sentence MUST be contradicted with the reason `number`. When no finding fits the place, but the value belongs to a finding
  of this measure elsewhere, or the sentence has no value, it MUST be contradicted with the reason `locator`.
- **FR-005**: A sentence that names only a section MUST be compared with every finding whose bars all lie in a section of that name. A sentence that names a section and bars must fit both.
- **FR-006**: When a sentence with bars or a section names a track that a finding carries, a finding of another track MUST NOT count as its place.
- **FR-007**: A fact without bars MUST be judged as before: by its section, or by bars inside that section.
- **FR-008**: The printed facts of a check MUST carry bars and track of each finding, and the check MUST accept them again as given facts, on the command line and through the MCP tool.
- **FR-009**: The source shown for a sentence MUST name the bars of the finding itself, not those of the section.
- **FR-010**: All places that use the check MUST follow the same rule: the command, the MCP tool, the marks on a model's comment, the claims of a proposed change, the error rates and the consistency check.
- **FR-011**: Recorded results MUST NOT be rewritten. A stored critique keeps the labels it was stored with and stays readable.
- **FR-012**: The labels and counts on the frozen set of 600 labelled statements MUST stay as recorded.
- **FR-013**: The command reference (`docs/cli/README.md`, "Evidence behind a critique") MUST say how the place of a sentence is compared.
- **FR-014**: Every new answer that holds labels MUST name the version of the checker (`checker_version`, now 2): the command, the MCP tool, the error rates, the consistency check, and a critic
  report with a checked comment or checked claims. A report whose comment could not be checked, and which has no checked claims, MUST NOT name one. An answer without it counts as made by version 1.
- **FR-015**: When no finding fits the place and the value belongs to no finding of this measure, the sentence MUST be unsupported with the reason `no_finding_at_place`. The same holds for a
  sentence with a value that names a section the song does not have. The command and the MCP tool show the reason.
- **FR-016**: A sentence that names a track, but no bars and no section, MUST NOT be compared with a value of the whole song. When it gives a value, or says above or below the median, it MUST be
  not checkable with the reason `track_without_place`, and the source MUST say why.
- **FR-017**: The check MUST read the same range of bars from every one of these spellings: two numbers with a hyphen or a minus sign between them, with or without spaces, or a long dash (one as wide as the
  letter M only without spaces); with "to" or "through"
  between them; and with "and" between them, after the word "bars", when the second bar follows the first. The second number MUST NOT be read as the value of the sentence, and "and" MUST NOT cut such a sentence in two.

### Key Entities

- **Finding (located fact)**: a measure, its value, its first and last bar, the section it starts in and, for a track finding, the track.
- **Sentence (statement)**: the measure, value and place that a critique names.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 of the critic's own sentences are rejected, for every finding of the test songs. Research repeats this on the 24 main songs (377 of 709 rejected in E48).
- **SC-002**: 0 of these sentences are supported after they were moved to a place without that finding.
- **SC-003**: The 600 labelled statements give the same labels as recorded: 200 of 200 wrong ones caught, 0 of 200 true ones rejected.
- **SC-004**: A comment that only repeats findings with their values carries 0 marks, in every spelling of FR-017.

## Assumptions

- "True" means equal to what the critic measured. Whether the critic measures well is not part of this feature.
- The facts of a song hold only findings, not every bar. A right value for a bar without a finding can therefore not be confirmed; it is
  unsupported, not wrong. By chance such a value can equal a finding elsewhere; then it is still called a wrong place.
- Only the first word of a track's name is compared; tracks with the same first word count as one. A finding without a track fits every track.
- A sentence that names a track without the word "track" is read as before: "in" with a name in capital letters counts as a section. The plural ("on tracks BASS and LEAD") is read as before too, because "across tracks" is part of a measure's name: such a sentence is compared with the whole song. Both are known limits of this version.
- The check had no version number until now. The rules before this change count as version 1. The output forms keep their names, because members are only added.
- The parent features are MG-741 (matcher), MG-747 (check and marks), MG-749 (consistency) and MG-2705 (sources and rates). All are passed, so this change has its own id.
