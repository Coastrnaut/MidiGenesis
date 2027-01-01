# Contract: `midigenesis replies RUN_DIR [RUN_DIR ...] [--json]`

Reads the folders, sends nothing, writes nothing, takes no lock.

**Exit codes**: 0 read; 2 wrong use (also an option given twice, MG-1646's sentence); 3 a folder that can't be read or is no run folder (`replies.folder`; nothing is printed on standard output).

**`--json`**: one object `mg.reply_diagnosis/1`:

- `replies[]`: `run`, `song`, `attempt`, `id`, and MG-2871's `role`, `status`, `material`, `cause`, `recoverable_notes`, `recovered_notes`,
  `output_tokens`, `reasoning_tokens`. `status` can also be `unknown`.
- `briefs[]`: `brief`, `status` (`reached` | `no_candidate` | `not_sent`), `roles[]` (role, status, cause; empty for a brief that wasn't reached).
- `totals`: `delivered`, `delivered_partial`, `no_answer`, `no_viable_candidate`, `unknown`, `no_candidate`, `not_sent`.
- `requests` (each once), `never_sent`, `without_known_end`, `unreadable_lines`, `mock`.
- `without_known_end`: a request without a result, one whose arrival is uncertain (ruling 589; no entry in `replies[]`; on its log line `status` is `unknown` and `cause` is
  `uncertain`), and in a factory run without its log of starts every planned song without a trace (MG-4833). A batch item with `batch.expired` or
  `batch.canceled` isn't one: it is a reply without an answer.
- `without_known_end_requests[]`: these requests one by one: `run`, `song`, `attempt` (0 in a research run; `song` 0 in a factory run: the log doesn't
  say which), `id`, `role` (empty in a factory run), `code` (empty: no end is recorded).

**`reply_diagnosis` in result.json**: the same object for this run, without the folder's path.

**Text**: a line per reply, then the counts. When a request has no known end, a line says that nobody knows whether it arrived and that it may have been charged, and one line per
request follows: `- run1 critic, request r8: net.uncertain_delivery`, `- batch song 3 "Three" (try 2): no end is recorded`. A mock run's first line says so.
