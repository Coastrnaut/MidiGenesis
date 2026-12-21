# Contract: commands and studio

## `midigenesis mgl fix-preview PLAN [--problem N] [--bars A..B] [--base FILE.mgproj] [--seed N] [--json]`

| Exit | When |
|---|---|
| 0 | the fix is safe |
| 2 | wrong option, problem number out of range (`mgl.fix.no_such_problem`), passage outside the song (`mgl.fix.bad_passage`) |
| 3 | the plan or the song cannot be read |
| 5 | the fix is not safe, or the problem offers none (`mgl.fix.none`) |

Text form, in this order: the problem, the reason, the changed lines (`- ` before, `+ ` after), the metre, the locks, the notes before and
after, the difference outside the passage, the problems left, and one last line `safe to apply` or `not safe: CODE ...`.

## `studio mgl repair ... --counterexamples`

Adds to `sent` the member `counterexamples` and to the result `counterexamples` and `changed_kept` (names of kept statements that the reply
changed or removed). Without the option no byte of the output changes. `--info` still decides how the first problem is described.

## Planner option

Off by default. On, the repair turn of plan prompt versions 2 to 7 ends with a blank line and:

```text
Counterexamples (fix every hard one; a soft one only when it does not break a hard one):
1. hard | semantic | mgl.sem.unknown_engine | line 7 column 21 in TRACK BASS | found: ... | required: ...
Keep these statements exactly as they are: SECTION A, HARMONY main
```

Version 1 ignores the option.

## Plan editor

Button "Preview fix" (object `mglPreviewFix`), after "Apply fix", enabled exactly when "Apply fix" is. It writes the text form into the preview
area and one line into the status text.
