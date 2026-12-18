# Feature Specification: morph_stdio schemas and argument checks behind studio commands

**Feature Branch**: `feat/mg-3698-morph-stdio` (spec folder `specs/3698-mg-3698-morph-stdio-schemas-cpp`)

**Created**: 2026-12-18

**Status**: Draft

**Input**: Ledger MG-3698 (Round 10, slice 3 of the MG-3696 split). "scripts/experiments/review/morph_stdio.py tool
schemas and argument checks move behind studio commands; it keeps only the stdio loop." Acceptance:
- AC-1: mcp.chart_cli_parity and the stdio tests pass unchanged;
- AC-2: byte-identical tool listing and refusals on planted inputs;
- AC-3: no Music-lane number moves.

The lead adds a guard rail. Every stdio and experiment test passes unchanged. The tool listing and every refusal are
byte-identical to the current adapter on planted inputs. The Music lane drives morphs through this adapter nightly. A
path that cannot be shown equal stays in Python and is listed.

## Clarifications

### Session 2026-12-18

Autonomous run: each answer is a reversible lead default (CLAUDE.md).

- Q: Which program carries the new command? → A: `midigenesis`, the CLI the adapter already starts for suggest,
  experiment and lifecycle. It links only the Qt-free core.
- Q: Which Python facts are sent with a check? → A: Only `alnum`. It lists those of the four selector keys (lane, lead,
  weights, dialect) whose value is a string for which `s.replace("_","").isalnum()` is true.
- Q: Does the morph inline-plan key check keep its position after the temporary folder is created? → A: No. It runs
  in the single check before the temporary folder is created. Replies stay the same for every argument. They differ
  only when the temporary folder or source file cannot be written and the plan is also bad. That is an environment
  fault, not a planted input. This is recorded as the one known ordering note.
- Q: Does chart.review still discover the native tools before its argument checks? → A: Yes. compare_inline keeps its
  `public_tools()` call first, so a missing or incomplete midigenesis_mcp still gives the same first error.
- Q: What does the adapter do when the check command itself fails (exit code other than 0 or 2)? → A: It raises
  RuntimeError with "review-stdio check failed" plus the exit code. The existing handler turns that into an `isError`
  reply. No call proceeds without a passed check.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The same tool listing from a short adapter (Priority: P1)

The Music lane's client (Claude Code over the review stdio adapter) asks the adapter for its tools. It sees exactly the
same listing as today, with or without the private handoff root. The tool descriptions and input schemas now live in
the product's Qt-free C++ code behind a `midigenesis review-stdio tools` command. The adapter only relays the native
tool list it reads from `midigenesis_mcp` and prints the listing.

**Why this priority**: The listing is the contract the nightly morph lane relies on. Any byte change can change what
the client sends.

**Independent Test**: Start the old adapter and the new adapter, with and without `--handoff-root`, on the same
binaries. Send `initialize` and `tools/list`, and compare the reply lines byte for byte.

**Acceptance Scenarios**:

1. **Given** the current binaries and no handoff root, **When** the client sends `tools/list`, **Then** the reply line
   is byte-identical to the old adapter's: morph, morph.opportunities, chart.suggest, the five native tools and
   chart.review.
2. **Given** a handoff root, **When** the client sends `tools/list`, **Then** the reply also lists chart.deliver and
   chart.experiment, byte-identical to the old adapter's.
3. **Given** the native tool list lacks one of the five native tools, **When** the listing is built, **Then** the
   adapter fails as before, with "native tool discovery incomplete".

---

### User Story 2 - The same refusals for bad arguments (Priority: P1)

A client sends a tool call whose arguments break an explicit rule: an unknown field, a missing required field, an
oversized source, a bad selector, section, dialect, selection, protection or edits list, a missing handoff root, or a
bad experiment action or run id. The adapter returns exactly the same `isError` reply as today. The rules and their
messages now live in C++ behind `midigenesis review-stdio check TOOL`.

**Why this priority**: Refusals are part of the contract, and research counts them.

**Independent Test**: Run a planted list of bad calls, at least one per rule plus the edge cases below, through the old
and new adapters, and compare every reply line byte for byte.

**Acceptance Scenarios**:

1. **Given** a morph call with an unknown field, **Then** the reply is `isError` with "Only the declared inline
   arguments are accepted".
2. **Given** a morph call whose source holds a lone surrogate, **Then** the reply carries Python's own UnicodeEncodeError
   text ("'utf-8' codec can't encode character '\ud800' in position N: surrogates not allowed"), as today.
3. **Given** a chart.suggest call with two invalid fields, **Then** the reply names the first invalid field in the order
   the client sent them, as today.
4. **Given** a chart.experiment status call with a non-hex run id, **Then** the reply is "supply only action and opaque
   run_id", as today.

---

### User Story 3 - Accepted calls run unchanged (Priority: P2)

For a call that passes the checks, the adapter runs the same Python path as today: morph, catalog_review, suggest,
deliver_review or the experiment runner. Every result is byte-identical, and no Music-lane number moves.

**Why this priority**: The checks must not change which calls reach the work. The work itself belongs to slices 2 and
4.

**Independent Test**: The existing stdio, suggest, morph-batch, catalog-review and experiment tests pass unchanged on
the new adapter.

**Acceptance Scenarios**:

1. **Given** the existing review tests, **When** they run against the new adapter, **Then** they pass unchanged.
2. **Given** mcp.chart_cli_parity, **When** it runs, **Then** it passes unchanged. Every review-stdio tool name is
   still in morph_stdio.py.

### Edge Cases

- Arguments that are not a JSON object (a list, string, number or null).
- Key order: when several fields are invalid, the first one in the client's order is named.
- Numbers: an integer where a float is allowed, a float where an integer is required, a boolean where a number is
  required, NaN and Infinity, integers outside 64-bit range.
- Strings: non-ASCII and astral characters (lengths are counted the way Python counts them), and lone surrogates.
- Selectors with non-ASCII letters or digits. Python's Unicode `isalnum` decides them (sent as a fact; it stays in
  Python).
- A chart.experiment run id that is not a string. The original regex call raises its own Python TypeError text, so that
  path stays in Python.
- A missing or empty native tool list.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `midigenesis review-stdio tools [--handoff]` MUST read the native MCP `tools/list` result tools array
  (JSON) on stdin. It MUST print the adapter's complete tool listing as a JSON array, holding the same tools, key order,
  values and number forms as the current adapter's `public_tools()`, with the handoff tools only with `--handoff`. When
  a native tool is missing, it MUST exit 2 and print "native tool discovery incomplete".
- **FR-002**: `midigenesis review-stdio check TOOL [--handoff]` MUST read `{"arguments": A, "alnum": L}` on stdin. A
  is the call arguments exactly as the adapter parsed them. L lists those of the selector keys lane, lead, weights and
  dialect whose value is a string with `s.replace("_","").isalnum()` true in Python. TOOL is one of morph, morph.opportunities, chart.suggest,
  chart.review, chart.deliver and chart.experiment.
  - It MUST apply the moved rules in the current order.
  - When every rule passes, it MUST exit 0 and print nothing.
  - On the first failing rule, it MUST exit 2 and print exactly the text the current adapter puts in its reply, with
    no added prefix.
  - Any other input (an unknown tool, unreadable JSON) MUST exit 1 and print a usage error to stderr. The adapter then
    raises RuntimeError "review-stdio check failed (exit N)", so the call ends as an `isError` reply and never proceeds.
    The same holds for the `tools` action.
- **FR-003**: The moved rules are exactly these, with the current messages:
  - **morph:** the shape (declared keys only, the required keys present); the source as a string of 1..262144 UTF-8
    bytes, with the lone-surrogate error text; the selectors lane, lead, weights and dialect; section and lead_section;
    the dialect values; indices; the inline plan keys.
  - **morph.opportunities:** the shape.
  - **chart.suggest:** the shape; each field's string or number limits, in argument order; the plan-object rule.
  - **chart.review and chart.deliver:** the shape against the listed chart.review schema; the handoff-root rule for
    chart.deliver; the edits list; the selectors; the sections.
  - **chart.experiment:** the handoff-root rule; the key set; the action; the "new run needs no ID" rule; the
    resume/status/cancel shape for string run ids.
- **FR-004**: The JSON reader behind both actions MUST keep object key order, the exact number tokens, NaN, Infinity,
  -Infinity, integers of any size and lone surrogates, as Python's `json.dumps` writes them. String lengths MUST count
  code points the way Python does.
- **FR-005**: morph_stdio.py MUST keep:
  - the stdio loop, the JSON-RPC dispatch and its replies;
  - `native()` and `BIN_DIR`, which tests use;
  - the morph-edits count check in the dispatch;
  - the facts computation;
  - the chart.suggest "-" and NUL selector rule, which follows the base64 decode;
  - compare_inline's `dict(plan)` conversion and its audio/profiles rule;
  - chart.experiment's plan handling and its regex call (needed only for non-string run ids);
  - every call into morph, catalog_review, deliver_review, review_summary and experiment.

  Each kept check is listed in the plan with the reason it stays.
- **FR-006**: Every tool name served by the review stdio adapter MUST still appear quoted in morph_stdio.py, because
  mcp.chart_cli_parity reads it. The new command's name contains no "chart", so the parity map needs no new row.
- **FR-007**: The new code MUST be Qt-free and in mg_core's reach (no Qt, no network). The command opens no connection
  and starts no program.
- **FR-008**: A planted equivalence check MUST compare the new adapter's reply lines with recorded replies of the old
  adapter. It covers `initialize`, `tools/list` (with and without the handoff root), and at least one refusal per moved
  rule plus the edge cases above. The recorded old replies are produced once from the pre-change adapter on the same
  binaries, before it is removed.

### Key Entities

- **Tool listing**: an ordered JSON array of tools (name, description, inputSchema, sometimes annotations). The client
  sees it exactly.
- **Check request**: the arguments, plus the `alnum` list (Python's Unicode `isalnum` for the four selectors).
- **Refusal text**: the exact message that becomes the `isError` reply text.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On planted inputs, 100% of `tools/list` and refusal reply lines from the new adapter equal the old
  adapter's byte for byte. That covers at least 2 listings and at least 40 refusal cases.
- **SC-002**: mcp.chart_cli_parity, core.experiment_contract, core.experiment_entry_points and cli.morph_score_batch
  pass unchanged. So do the unregistered review stdio, suggest, morph-batch, catalog-review, curve-edit and dual-mode
  scripts run by hand on the build.
- **SC-003**: morph_stdio.py holds no tool schema literals and none of the moved check bodies, and is shorter than
  today's 426 lines.
- **SC-004**: No Music-lane number moves. Accepted calls return the same results, shown by the unchanged tests above.

## Assumptions

- The native list comes from the same `midigenesis_mcp` on both sides. Its tools/list output is relayed as the adapter
  parses it, with key order kept.
- "Studio commands" means `midigenesis` CLI subcommands, as `experiment` and `lifecycle` already are.
- Dependency: predecessor MG-3696 (slot-3, slice 1 in experiment.py) is not recorded. This slice touches only
  morph_stdio.py and new C++ and test files, disjoint from experiment.py (divergence note).
- Python 3.12 (the repo's experiment interpreter) produced the recorded replies. Messages that come from Python built-ins
  stay produced by Python.
