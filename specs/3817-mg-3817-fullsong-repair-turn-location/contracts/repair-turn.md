# Contract: repair turn with places

Option of `real_validation fullsong`: `--repair-turn-location yes|no` (not given = no; another value: exit 2, nothing written or
sent). Giving it turns the study record (`fsd` block) on.

The repair turn is the window's request with `repair`, `issues` (codes) and, with yes, `issue_lines`: one string per issue, sorted
by code, path and message, not cut:

```text
<code> <path>: <message> (counted from 0: added note 13, section 2; track <name>; counted from 1: bar 17, beat 1)
```

When the entry does not give section, track, bar and beat, this is added inside or as the brackets:

```text
the window: counted from 0: section 2; track <name>; counted from 1: bar 17, beat 1 to the end of bar 20
```

An answer that is not JSON gives one line: `ingest.json: the draft is not valid JSON (the window: ...)`.

After the privacy layer the path reads `[path]` and a private track name is its alias, as in every turn.

Hash `repair_turn_text_sha256`: SHA-256 of the lines of a fixed set of issues, joined by newlines, frozen in the test from the
built program's output.
