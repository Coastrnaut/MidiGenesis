# Research: MG-3799

Sources are the product code at the branch head; nothing external was needed.

## R1 Where requests can leave

- Finding: one network function (`guardedPostJson`) serves the Claude route, the local route, the key check, the local
  model list and the search for a local server. The Claude Code route starts a program that makes its own connections.
- Decision: network requests are counted in that function, after the address rules passed. The Claude Code route is "not
  counted".
- Alternatives: count planned requests. The spec rules that out (FR-007).

## R2 Two routes at once

- Finding: the existing counts cover the whole program. A request runs from start to end on one thread.
- Decision: a second count per thread. The chain reads it before and after its request.
- Alternatives: pass a counter through every layer; changes each adapter for the same figure.

## R3 Redirects and look-alike addresses

- Finding: redirects are refused on every route since MG-139; targets are judged and named since MG-1358. The address
  rules compare exact host and port, refuse user names in addresses and check what a name resolves to.
- Decision: no change in the rules. One test drives every user of the network function against a redirecting stand-in and
  counts connections at the target.

## R4 The input limit

- Finding: the budget step compares used input plus the estimate with the limit before each request, and uses the
  reported input afterwards. The studio's own setting is one limit over input and output.
- Decision: no change in the rule. The test sends through the full chain on both routes and counts arrivals.

## R5 Cut text

- Finding: the privacy step marks a request whose text was cut; nobody counts it.
- Decision: the step counts the requests it prepared; the chain adds one prepared and, when marked, one cut request to
  the model's entry.

## R6 Bind check

- Finding: `localBindWarnings` judges an address; where the server listens is not known to the chain.
- Decision: judge the configured address of the local route. Names are not resolved again for the report: `localhost`
  passed the address rules, which refuse it when it leads elsewhere.
