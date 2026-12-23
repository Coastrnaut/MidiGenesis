# Which open research items are finished by now? (2026-12-23)

Group R76. No product program was run. It follows [covered-items-1222.md](covered-items-1222.md), which looked at the
"covered" items at main e3683f3b42.

## Plan (written before the results, 2026-12-23 04:55 EST)

Inputs: `docs/lab/paper/ledger.json` at 11da86a69b, and `.autonomy/ledger.json` and the code on main at c5a5429958.

1. **Items.** Every pending item whose outcome starts with "covered:" or "needs-engineering:".
2. **Ids.** The script collects engineering ids from four places: the outcome, the row of the item in the `rp-loop-*.tsv` and
   `covered-items-1222.tsv` tables, lines of the item's evidence pages that name the item, and engineering features whose text names
   the item. Each id gets its state on main now, with the last gate that is recorded.
3. **Sorting by state only.** *All passed*, *waiting* (open ids named) or *no id*. State alone closes nothing.
4. **Reading.** An item is a candidate to close only if each part of its own acceptance text has a passed id or a finished page, and
   the code or test was read on main and is reached by a window, a command or an MCP tool. A test alone is not enough.
   A part without passed work keeps the item open, and the part is named.
5. **Lost tasks.** A part that no id asks for becomes one line: what, where, a test. Before "no id exists" is written, main's ledger
   is searched for the subject with at least two different words.
6. **Planted cases for the script:** an item with one pending id, an item with an unknown id, an item with no id, and an item with
   only passed ids. Each must land in its own group.

Nothing is closed here. The lead decides.
