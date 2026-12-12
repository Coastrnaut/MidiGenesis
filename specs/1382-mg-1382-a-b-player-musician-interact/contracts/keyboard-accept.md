# Contract: keyboard actions of the A/B panel

| Id | Name in the list | Key | Button |
| --- | --- | --- | --- |
| `compare.abToggle` | Compare dock A/B: Switch A/B | Ctrl+T | `abAuditionToggle` |
| `compare.abPlay` | Compare dock A/B: Play or pause | Ctrl+P | `abAuditionPlay` |
| `compare.abStop` | Compare dock A/B: Stop | Ctrl+. | `abAuditionStop` |
| `compare.abAccept` | Compare dock A/B: Accept the candidate | Ctrl+Shift+A | `abAuditionAccept` |

Order of an acceptance: read the candidate, work out the result, stop with the reasons if it is unsafe or empty, ask,
write one version on Yes, tell the studio. The answer No and every refusal write nothing.

The question: "Accept candidate <id> (side B) into <branch>?", the counted changes, and "The candidate itself is kept.".

Outcome sentences: "Nothing was changed." after No; "Not accepted (<code>): <reason>. Nothing was changed." after a
refusal; "Candidate <id> accepted as version <id> on <branch>." after Yes.

Test: `gui.ab_audition.keyboard_accept`.
