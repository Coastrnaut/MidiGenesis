# Contract: the text of a batch before its approval

The text, one line, the same in every place:

> If you start this batch again, only songs that were not tried yet are sent; a finished, held, refused, failed or uncertain song is not sent again
> by itself. If you rerun a song, or make the batch again as a new plan, songs are sent again and cost again; an uncertain song may already have cost
> once. This approval covers reruns as long as it holds; a new plan needs its own.

| Place | Where it stands |
|---|---|
| **Make a batch of songs** | the line after "Worst case: N sends of at most M output tokens each" |
| **Song factory**, Run | under the plan's fingerprint and limits, above a warning |
| `factory ask` | the line after `worst case: N sends of at most M output tokens each` |
| `factory plan`, `factory run --dry-run` | the line after `plan sha256 SHA` |
| `factory interleave --dry-run` | the line before `nothing was sent. Approve each run once: ...` |
| `factory consent` | the line after `consent recorded: ...` |
| `factory` help | the last paragraph |

Removed: "; nothing is resent" from the two worst-case lines. Every other line keeps its text and its order.
