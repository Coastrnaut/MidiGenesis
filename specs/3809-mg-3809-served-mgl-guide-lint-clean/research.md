# Research: MG-3809

## Which text is served

- Decision: the corrected reference of MG-3792, unchanged.
- Rationale: `core.mgl_guide_examples_lint` already proves its eight examples clean, and plan prompt versions 4 and 7 carry it.
- Alternatives considered: correcting the older text (changes the bytes of versions 1 to 3, 5 and 6); a third text (one more hash and a
  chance to drift).

## How the goldens name the hash

- Decision: the token `@MODEL_REF_SHA@` stands for the hash of the served text, read from its header constant.
- Rationale: the golden files need no edit, and the hash still lives in one file.
- Alternatives considered: a second token (two golden files change for no gain).

## How the test reads the served texts

- Decision: the file written by the real command (an existing CTest fixture) and the resource and prompt replies of the real MCP server
  object, in one program.
- Rationale: a test of the internal text alone would pass while a call site still served the older one.
- Alternatives considered: extending the MG-3792 test, which has no MCP library and no command output.
