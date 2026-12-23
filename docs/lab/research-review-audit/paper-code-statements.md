# Do the papers' statements about code still point at that code?

RP-735, finding i7679. Checked on 2026-12-23 by reading, with no program run and nothing built.

## The question

`docs/lab/paper/manuscript.md` and `docs/lab/paper/technical-report.md` name source files, functions, commands,
options, diagnostic codes, constants and tests of the product. Does each statement hold in the code it describes?

## Method (fixed before the results)

1. **Finding the places.** `runs-53/find_places.py` lists every such name written in backticks, and every bare source
   file name, with its paper and line. Statements about behaviour that name nothing are found by reading.
2. **Which commit.** A statement is checked at the commit it names. If it names none, it is checked at the commit its
   section names: the pin `f30c9b8d` for the system description and X1-X8, the frozen build `3190b5597` for RC1.
   Statements about a later build are checked at that build. Today's main is not used to judge a statement.
3. **What the script can say.** Only that a name occurs in the code at that commit. It says nothing about behaviour.
4. **Reading.** For a statement about behaviour the code is opened at the commit. Those that carry a claim come first:
   translation, metrics, locks, checks, limits, joins.
5. **Verdicts.** *Right*: the named thing is there and does what the sentence says, and a line number is right or at
   most 5 lines away. *Wrong*: the code shows something else. *Unclear*: the code read does not settle it.
6. **Apart.** A statement that was true at its commit and is no longer true on main is listed separately. It is not an
   error.

**Planted check.** Two made-up statements went through the script. One named a real file and function, the other a file
and a function that do not exist. The script found the first two names and reported the other two as not found.
(In the first try the "real" names were guessed and do not exist either; the script reported them as not found too.)
