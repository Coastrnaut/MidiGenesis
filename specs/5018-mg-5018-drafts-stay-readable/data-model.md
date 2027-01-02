# Data model: MG-5018

| Thing | Rule |
|---|---|
| Draft | name of 1 to 64 characters; text of at most 1 MiB, as before |
| Stored form | `{"drafts":{"<name>":"<text>",...},"schema":"mg.studio.drafts/1"}`; its length is known for every bundle |
| Limit for writing | 4 MiB of stored form; above it only a change that doesn't make it longer |
| Limit for reading | 25 MiB of stored form (6 x 4 MiB + 1 MiB) |

| State of the branch | Text gets longer in stored form | Not longer |
|---|---|---|
| below the limit, stays below | taken | taken |
| would pass the limit | refused, nothing changes | - |
| above the limit (from before) | refused, nothing changes | taken |
