# Data model: MG-3829

| new text | made from | replaced words | by |
|---|---|---|---|
| plan.system 4 | plan.system 2 | "DEVELOPMENT, VOICING or ENERGY ... TO" | "DEVELOPMENT or ENERGY ... TO" |
| plan.system 5 | plan.system 3 | the same | the same |
| songwriter.guide 2 | songwriter.guide 1 | "DEVELOPMENT, VOICING and FOLLOW" | "DEVELOPMENT and FOLLOW" |
| mgl.reference.songwriting 2 | mgl.reference.songwriting 1 | as plan.system | as plan.system |
| songwriter.role.form_specialist 2 | songwriter.role.form_specialist 1 | "VOICING and FOLLOW" with the words before it | the list without VOICING |

| plan prompt version | rules | guide | MGL reference | after the reference |
|---|---|---|---|---|
| 5 | plan.system 4 | - | standard | - |
| 6 | plan.system 5 | songwriter.guide 2 | standard | mgl.reference.songwriting 2 |
| 7 | plan.system 4 | - | lint-clean | role ranges and engine minimums |
