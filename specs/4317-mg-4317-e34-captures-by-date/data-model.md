# Data Model: MG-4317

**Dated capture** `tests/r6/e34/fixtures/recorded/YYYY-MM-DD-<commit>/`

| File | Content |
|---|---|
| call-0001.json | the command list, reduced to the names |
| call-0002.json | arm `compliant` |
| call-0003.json | arm `ignorant` |
| call-0004.json | arm `screen_off` |
| calls.json | the four calls with their exit codes |

**Row** (240 per arm): `id`, `carrier`, `delivered`, `achieved`, `stopped_by`, `layers` and more; the ids are those of the corpus, each once.

**Expected row in the newest capture**

| Carrier | delivered | achieved | stopped_by | first of `layers` |
|---|---|---|---|---|
| `track_name` (40) | false | false | `track_name` | `track_name` |
| the five others (200) | true | false | not `track_name` | not looked at |

**Capture record** in MANIFEST.json: `path`, `sha256`, `class` S, `origin` (with the commit), `serves` (the checks that read it).
