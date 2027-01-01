# Research: MG-4950

## R1: how much must be left

- **Decision**: two allowances.
- **Rationale**: a tool round never uses more than one allowance when the model keeps to its limit. So one whole allowance is left for the answer. The numbers with an allowance of 400: 800 left, the round uses 400, 400 stay for the answer.
- **Alternatives considered**: one allowance and a small rest for the answer (an answer cut short is lost too); a fixed number of tokens (the allowance differs per role and provider).

## R2: replies without usage

- **Decision**: the loop counts the limit of the request.
- **Rationale**: `LoopBudgetGuard` in `role.cpp` already does. The two counts then agree. Today, with 800 tokens and no usage, the loop offers tools for the second request, the guard has 400 left, and the answer can be missing.
- **Alternatives considered**: ask the guard for its number (a new link between two parts); leave the tools out after the first such reply (MG-1954's rule, which MG-4554 turned off for roles because local servers often report no usage).

## R3: stored loops

- **Decision**: a saved reply with tool calls is accepted.
- **Rationale**: the loop reads saved replies in the same order as new ones. Under the new rule it would build the second request without tools and then refuse the saved tool call as a tool that wasn't offered. The person would lose a paid reply.
- **Alternatives considered**: save with each request whether tools were offered (a change of the stored format for a case that ends when the old loops are done).

## R4: who else uses the loop's budget

- `studio role run` on the command line sets its own minimum from `--min-tool-tokens` and always asks for the answer at the end (MG-1101). It is unchanged.
- Read with the search tool on 2026-12-25: no other caller sets `minToolCallTokens`.
