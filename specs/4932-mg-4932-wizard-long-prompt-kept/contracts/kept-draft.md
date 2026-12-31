# Contract: reading the wizard's kept draft (MG-4932)

`parseKeptBrief(text, overLimit)` and `parseKeptQuickStart(text, overLimit)`:

| Input | Strict reader | Kept reader |
|-------|---------------|-------------|
| within every limit | draft | same draft, `overLimit` empty |
| a text over its byte limit | `composer.brief.limit` / `composer.quickstart.limit` | draft with the whole text; the same code and message in `overLimit` |
| more list entries than allowed | `composer.brief.limit` | draft with every entry; the error in `overLimit` |
| text over 256 KiB in all | `composer.quickstart.json` / `composer.brief.json` | as above, up to 64 MiB |
| invalid text, wrong type, unknown field, wrong schema, unknown reading or layer count, bad provider record | refused | refused with the same code |

The wizard, when it opens:

| Kept draft | Form | Status line | Stored text |
|------------|------|-------------|-------------|
| read, nothing over a limit | filled | as before | rewritten at the next Next, Back, Cancel or close, as before |
| read, something over a limit | filled, whole | the catalogue's cause and action for the first error; code in tooltip, spoken description and log | as before |
| not read | empty, as before | as before | unchanged until the form differs from how it opened |
