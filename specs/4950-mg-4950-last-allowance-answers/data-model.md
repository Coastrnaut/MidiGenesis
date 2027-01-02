# Data model: MG-4950

No stored format changes.

| Number | Where | Before | After |
|---|---|---|---|
| tokens left | tool loop of a role | budget less reported tokens | budget less reported tokens, less the limit of every request whose reply gave no count |
| minimum for a tool round | role | 1 allowance | 2 allowances |

## Which request goes out

| Tokens left (allowance A) | Tools | Limit |
|---|---|---|
| 2A or more | offered | A |
| A up to 2A - 1 | left out | A |
| 1 up to A - 1 | left out | the tokens left |
| 0 or less | nothing is sent | |
