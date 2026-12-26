# Contract: what the person sees at Resume interrupted run (MG-4765)

Owner wording: every text here is new and is listed for the owner.

## The question

Title: **Resume interrupted run**

Another model:

> This run started with \<model A\> (\<way\>). Now \<model B\> (\<way\>) is chosen.
>
> If you go on, the rest of the run is asked of \<model B\>. Answers that the song already holds are kept and not asked for again. The
> run's record names both models. To go on with \<model A\>, choose it in the Models panel and resume again. Pressing
> Resume has sent nothing yet.

No model in the record:

> The record of this run doesn't say which model it started with. Now \<model B\> (\<way\>) is chosen.
>
> If you go on, the rest of the run is asked of \<model B\>. Answers that the song already holds are kept and not asked for again.
> Pressing Resume has sent nothing yet.

- A model without a name is written as "a model without a name".
- \<way\>: `Claude API`, `local AI`, `test provider`.
- Buttons: **Go on with the chosen model** and **Cancel**. Cancel is the default, and Enter, Escape and closing choose it.

## Lines in the Session tab

| Case | Text |
|---|---|
| Cancel, another model | Not resumed: this run started with \<A\> (\<way\>), and \<B\> (\<way\>) is chosen now. To go on with \<A\>, choose it in the Models panel and resume again. Resuming sent nothing. |
| Cancel, no model in the record | Not resumed: the record of this run doesn't say which model it started with, and \<B\> (\<way\>) is chosen now. Resuming sent nothing. |
| The settings changed while the question was open | Not resumed: the chosen model changed from \<B\> (\<way\>) to \<C\> (\<way\>) while Resume was starting. Resuming sent nothing; resume again to go on with \<C\>. |
| No AI, or consent refused | Not resumed: this run uses AI, \<A\> (\<way\>), and no AI can be used now. \<the known line, which begins with "Offline:"\> The run can still be resumed. |
| The same, no model in the record | Not resumed: this run uses AI, and no AI can be used now. \<the same line\> The run can still be resumed. |

A session without a prompter (no window) takes the case "Cancel".
