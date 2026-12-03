# Research notes: MG-394 Simple mode

Sources: S674, S675 (docs/lab/engineering/research/sources.json). Paraphrased; design inputs only.

| Source | What it says (paraphrase) | Design hypothesis | Alternatives considered | Test |
|---|---|---|---|---|
| S674 NN/g, Wizards | Wizards help novices with rare processes but add clicks for repeat use, block other work when modal and are hard to resume; label the next step by name | An inline page that names the single next action keeps the first song within three primary actions without blocking the studio | Modal wizard only (classic route) | `ux.studio2_first_song`, `core.shell_simple`, `test_simple_mode` |
| S675 NN/g, Empty states | Say what state the system is in, teach briefly in context, give a direct pathway to start | The empty song shows its state, a sentence of guidance and the description with Create song | Empty roll with no guidance | `test_simple_mode` (empty state) |

Design notes (project decisions):

- "AI-first" = describe in words; the offline prompt compiler and planner (MG-064/MG-065) interpret the brief;
  explicit settings override the description. No provider request from this page; model planning stays in More
  options with its consent prompt.
- Progress shows the job manager's actual state words; no percentage or time estimate (MG-313 trust language).
- Counting follows MG-314: typing and waiting are not primary actions; project setup (the song workspace) is a
  precondition. Measured journey: Create song, Listen (2 primary actions); Open in Edit is the third.

## Limits

- Automated measurement on the offscreen platform; not user research (no participant study by owner decision). The
  count is a design target check, not evidence of usability or musical quality.
