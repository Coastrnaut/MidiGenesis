# Contract: comments of a chart

## Part 1, words of the program

| Case | Text |
|---|---|
| one comment | `The chart holds 1 comment. It is sent with the song, and the AI may take it for an instruction. Show the comment` |
| more | `The chart holds 2 comments. They are sent with the song, and the AI may take them for instructions. Show the first` |
| Global change, Claude API, a comment with a refused order | added: `One of them holds an order for which an answer is refused. The answer to a Global change repeats the chart, so it will probably be refused, and it still costs money.` |
| lost after Global change | `2 comments of your chart are not in this answer and can't be put back. If you press Apply, they are gone from the chart. The version before stays in the history.` |

## Part 2, only after the owner's yes

The sentence stands on one line of its own between `END SENTENCE` and `BASE`. Its words are those that the owner approves.

| Action | Comments in the request | Sentence |
|---|---|---|
| Create | none, no song | no |
| Ask | left out, empty line stays | yes |
| Section edit | left out, empty line stays | yes |
| Global change | sent | yes |

Note then for Ask and Section edit: `The chart holds 2 comments. They are not sent.`

The Create text, and every text of a plan approved before, stays byte for byte.
