# Contract: the role tool loop and its output budget (MG-4554)

Before each request of a role's tool loop: left = loop budget - reported output tokens so far.
- left <= 0: nothing sent; the role fails with `budget.tokens`.
- 0 < left < turn allowance, or an earlier reply without usage: the request is sent without tools, maxTokens = left; provenance toolsWithheld = true.
- otherwise: as today.
