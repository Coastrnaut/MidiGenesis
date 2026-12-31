# Contract: when a role's request offers tools

## Rule

The table in [data-model.md](../data-model.md), "Which request goes out".

## Records that stay

- The role's record notes `tools_withheld: true` when at least one request went without tools for this reason.
- When nothing is left, the role's reason is `budget.tokens`.

## Texts (changed wording, for the owner)

The session log, today "tools withheld: less than one turn of output tokens was left, so the request went without tools":

> tools withheld: less than two turns of output tokens were left, so the request went without tools and asked for the answer

The guide `docs/guides/ai-composer.md`, today "When a role's tokens left are below one turn, its request is sent without tools, so no tool round is cut off and paid for.":

> When a role's tokens left are below two turns, its request is sent without tools and asks for the answer, so no tool round is paid for without an answer after it.
