# Research: The critique check compares a sentence with the right finding (MG-4291)

## R1: Is the cause on main the one research suspected?

- Decision: yes, with one addition. Read at 49800e2232 and measured with a build whose files in this area are the same.
  - `critique_check_guard.cpp:122-134`: a finding keeps only the section of its first bar.
  - `critique_check_guard.cpp:31-38`: before the matcher runs, facts in the named section are put first, but their value is not looked at and two of them keep their order.
  - `critique_check_match.cpp:24-28, 73`: the matcher takes the first fact of the measure.
  - `critique_check_match.cpp:86-89`: the bars only have to lie inside the section of that fact.
  - Addition: in a song without sections no sentence about bars can be supported at all, because no section is found.
- Measured on the 24 main songs: of the critic's 709 own sentences 243 are contradicted by number and 134 by place, the same counts as in E48. Moved to bars without the
  finding, 197 of 709 are called supported.

## R2: Equal bars or bars inside?

- Decision: equal bars for a fact with bars.
- Rationale: the value belongs to exactly this range. Research's rule for critiques says the same ("a bar range must match in full").
- Alternatives considered: bars inside the finding. A value over a whole track would then support a sentence about any single bar.

## R3: Several facts at one place

- Decision: the first one whose value fits, else the first one at the place. The reason is then `number`.
- Rationale: track findings of one measure all cover the same bars, so the place alone is not enough. A made-up song with two tracks shows it.
- Alternatives considered: contradicted when more than one fits. Every sentence without a track name would be rejected.

## R4: The track

- Decision: the name of the track is compared only when some finding carries that name; the first word of both names is compared, without regard to case.
- Rationale: the sentence splitter reads one word after "track". "The BASS track is ..." gives the word "is".
- Alternatives considered: no track at all (a value of one track named for another would pass); refusal of unknown names (true sentences would be lost).

## R5: What does the change of rule predict?

- A model of the rule in Python, fed with the sentences as the current build splits them: 709 of 709 supported in three wordings (plain, with the track, the critic's own
  text) and 0 of 709 supported after moving. This is a model, not a run of the changed program.

## R6: Version and stored results

- Decision (changed on the same day, asked by the lead): the rules get a version, 2, and a new critic report with marks or checked claims names it as `checker_version`. The rules
  before this change count as 1; a report without the member was made by them. `mg.critique.check/1` and `mg.critique.match/1` name the form of the output, which stays.
- The member is left out of a report without marks, so those reports keep their bytes.
- Where a person sees the marked copy: only in the answers of `studio critique run` and `studio critique show`. The studio window runs the critic but uses only its findings;
  no file under `src/gui` reads the comment or its marks.
- Stored critiques hold their labels as text and are shown as stored. The recorded E48 calls are files that nothing writes again.
- The frozen set holds at most one located fact for each song and measure (96 counted) and no bars, so its labels cannot change.

## R7: The MCP tool

- Decision: the facts given to the tool may hold `first_bar`, `last_bar` and `track`.
- Rationale: the tool refuses unknown members, so the facts printed by the command could no longer be given to it.
- Consequence: three lists that follow the tool's input change with it. They are ordinary goldens, not frozen records.

## R8: A place without a finding

- Decision (the lead, asked by research): contradicted only when the value belongs to a finding elsewhere; else unsupported. See FR-004 and FR-015.
- Check on the frozen set before the change: the 600 statements were split and matched with the existing build, and the new rule was applied to its answers. All 50 wrong-bar statements
  stay contradicted, `locator`: 30 state a value that belongs to a finding of the song, 20 state no value. No other statement changes.
- A section the song does not have is tested before the value: "in the chorus" with the value of CHORUS_1 would otherwise be called a wrong place.

## R9: A track without bars or a section

- Decision (the lead): not checkable. Before, such a sentence was compared with the value of the whole song, and nobody was told.
- The word "track" itself decides, not the word after it: "the BASS track's density" and "on track BASS" mean the same. "This track" can mean the song; that is not clear either.
- Check before the change: none of the 600 frozen statements holds the word "track" (4 hold "across tracks", which is part of a measure's name), so no label changes.
- Alternatives considered: compare with the findings of that track. A track can have several, over other bars, and the sentence does not say which.

## R10: The version in every answer

- Decision (the lead): the number stands in every answer with labels. `mg.critique.check/1`, `mg.critique.rates/1` and `mg.critique.consistency/1` keep their names; a member is added.
- The output description of the MCP tool names the member, so its line in `tools.catalog.txt` changes again; the input is not touched by this.

## R11: The spellings of a range of bars

- Decision: the hyphen, the long dash, the minus sign and the two other hyphens of Unicode are read alike, with or without spaces; also "to", "through", and "and" when the
  second bar follows the first. The longest dash (U+2014) counts only directly between two digits, because with spaces it separates two parts of a sentence.
- Rationale: since the bars must be equal (FR-002), a range read as its first bar rejects a true sentence. Language models often write the long dash.
- The splitter cut "in bars 5 and 6" into two sentences, because the 6 looked like a value. The cut now leaves the bars together.
- A second number with decimals or a percent sign is a value: "in bar 2 - 0.30 is measured". The old pattern read it as bar 0.
- Check before the change: the old and the new pattern, copied into Python, read the same bars in all 600 frozen statements (they use the hyphen, and "to" once).
- Alternatives considered: "bars 5 and 9" as two places. A sentence would then need two answers; it stays a known limit, like "between bars 5 and 8" and "bar 5 to bar 8".

## R12: A comment that repeats the deviation

- Finding: the model is sent the measure, the bars, the track and the deviation of a finding, not its value (src/orchestration/independent_critic.cpp). A comment that repeats the
  deviation is therefore marked `contradicted: number`, although it is faithful.
- Decision (the lead): a known limit here. Sending the value changes what leaves the computer, so the repair gets an id of its own.
