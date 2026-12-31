# Contract: `midigenesis replies RUN_DIR [RUN_DIR ...] [--json]`

Reads the folders, sends nothing, writes nothing, takes no lock.

**Exit codes**: 0 read; 2 wrong use; 3 a folder that can't be read or is no run folder (`replies.folder`; nothing is printed on standard output).

**`--json`**: one object `mg.reply_diagnosis/1`:

- `replies[]`: `run`, `song`, `attempt`, `id`, and MG-2871's `role`, `status`, `material`, `cause`, `recoverable_notes`, `recovered_notes`,
  `output_tokens`, `reasoning_tokens`. `status` can also be `unknown`.
- `briefs[]`: `brief`, `status` (`reached` | `no_candidate` | `not_sent`), `roles[]` (role, status, cause; empty for a brief that wasn't reached).
- `totals`: `delivered`, `delivered_partial`, `no_answer`, `no_viable_candidate`, `unknown`, `no_candidate`, `not_sent`.
- `requests` (each once), `never_sent`, `without_known_end`, `unreadable_lines`, `mock`.

**`reply_diagnosis` in result.json**: the same object for this run, without the folder's path.

**Text**: a line per reply, then the counts. A mock run's first line says so.
