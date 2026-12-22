# Research: MG-1717

## R1 Where the lex check sits
- Decision: in the three commands, right after the PLAN text is read; JSON plans are skipped (they have no lexer).
- Rationale: the other commands already reach exit 4 through loadPlan; the three read raw text and pass it on, so the
  library reports the lex error as a later problem (fix-preview: "no problem offers a fix"; spec: a finding; fuzz: a
  seed it mutates). Alternatives: route them through loadPlan (fuzz must keep the raw seed bytes; rejected).

## R2 AC-2
- Decision: residual test of the existing resolvePromptPreset notice (src/generators/preset_alias.cpp, MG-3743).
  A prompt with no genre word at all ("a zydeco song") gets the general notice naming the default preset; the parser
  cannot know an unlisted word is a genre, so that is out of the AC.

## R3 AC-3
- Decision: compile two plans differing only by `IN B { PARAM rest = 0.4 }` on a contour_arch lead with seed 7;
  section tick ranges from the composition's section list (or bars x 4 x ppq for 4/4); compare each track's notes
  starting in A and C. Planted: the same PARAM at track level must make A or C differ.
