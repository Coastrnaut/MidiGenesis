# Research: ABC text after the end of a tune

## R1 Where a tune ends

- Decision: the first line with nothing but spaces or tabs after `K:` ends the tune.
- Rationale: ABC standard 2.1, section 2.2.1 (a tune ends with an empty line or the end of the file) and 2.2.3 (free text
  may stand between tunes). abcnotation.com, standard v2.1, read 2026-12-22 (re-check report MG-1600 G1).
- Alternatives: (a) end only at the next `X:` — keeps today's fault; (b) refuse any text after the tune — loses good files
  that carry a remark; (c) keep the text as song notes — useful later, out of scope.

## R2 What a comment line is

- Decision: a line that is empty only after its `%` comment is removed is not empty; a `%%` line is a formatting line.
- Rationale: today the reader strips the comment before testing for emptiness (abc_reader.cpp:188-189), so a comment-only
  line looks empty. The standard treats a comment line as a line of the tune. The reader must test the raw line for
  emptiness before it strips the comment.

## R3 Text that looks like a field

- Decision: after the end, every non-empty line other than comments, `%%` lines and `X:` is counted as text, field-like
  or not.
- Rationale: fields after the end belong to no tune; reading `T:` there would rename the song from a remark.

## R4 Report wording

- Decision: the existing left-out note (`mgl.import.left_out`, "<n> <what> left out, first in line <L>",
  abc_reader.cpp:760-767) with what = "line(s) of text after the tune".
- Rationale: no new diagnostic code; the place is the first line, as for the other left-out kinds.

## R5 Test of the user's way

- Decision: a new CTest script `tests/cli/mgl_import_abc_end.cmake` running `midigenesis mgl import`, then `mgl compile`
  to count the notes, as tests/cli/mgl_import.cmake does.
- Rationale: 00-RULINGS "USER'S WAY": one test per feature through the real import command.
