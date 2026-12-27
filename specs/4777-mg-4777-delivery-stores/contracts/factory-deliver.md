# Contract: `midigenesis factory deliver`, delivering again

Text answer:

```text
factory deliver unchanged FOLDER
put back what was missing: print, index row, delivered event
```

The second line is there only when something was put back. With `--json` the answer has `"put_back": ["print", "index row", "delivered event"]` under the same condition.

| Case | Exit | Code |
|---|---|---|
| delivered, unchanged, put back | 0 | |
| a later version whose delivery stopped before its record: finished, `delivered` | 0 | |
| the store is in use for more than 10 s, or its lock can't be made (own text) | 3 | `factory.busy` |
| the index can't be read or has no path column | 3 | `factory.index.bad` |
| the print store isn't a JSON object | 3 | `factory.catalogue.bad` |
| another print under the number, first delivery of these bytes | 5 | `factory.prints.duplicate` |

When an error comes after the album was written, delivering the song again finishes the rest.
