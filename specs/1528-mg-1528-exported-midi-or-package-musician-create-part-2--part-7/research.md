# Research: MG-1528

## R1 Where the questions live
- Decision: `assistantQuestions()` in `export_assistant.h` (mg_core), with a key per `AssistantChoice` field.
- Rationale: one Qt-free source the CLI uses; the dialog is checked against it by the test instead of being rewritten,
  so the dialog's behaviour is unchanged (FR-005).
- Alternatives: make the dialog build its check boxes from the list (touches the studio window's file, changes
  nothing visible but is a larger diff); rejected for this part.

## R2 Song loading for byte equality
- Decision: the test saves the planted song as `.mgproj` with `saveProject`, the CLI loads it (`loadAny`), and the
  test loads the same file with `loadProject` into the studio document.
- Rationale: both routes then export the identical composition.

## R3 The "no program changes" question
- Decision: the question's key is `noProgramChanges`, default no, mapped to `AssistantChoice::programChanges = !answer`
  (the dialog's mapping).

## R4 Section clips without sections
- Decision: the question is asked; when `sectionClips(c)` is empty the command prints
  "The song has no sections." and treats the answer as no (the dialog greys the box out and `choice()` reads false).

## R5 Planted contrast
- Decision: the test checks the CLI transcript: every question line of the list appears once, in order. A copy of the
  transcript with the line of one question removed must fail with `missing question: <key>`.
