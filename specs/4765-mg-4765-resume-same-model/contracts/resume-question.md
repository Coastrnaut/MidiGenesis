# Contract: what the person sees at Resume interrupted run (MG-4765)

Owner wording: every text here is new and is listed for the owner.

## The question

Title: **Resume interrupted run**

Another model:

> This run last went on with \<model A\> (\<way\>). Now \<model B\> (\<way\>) is chosen.
>
> If you go on, the rest of the run is asked of \<model B\>. Answers that the song already holds are kept. If \<model B\>
> can't use some of them, you are asked before anything is sent. The run's record names both models. To go on with \<model A\>, choose
> it in the Models panel and resume again. This Resume has sent nothing yet.

No model in the record:

> The record of this run doesn't say which model it started with. Now \<model B\> (\<way\>) is chosen.
>
> If you go on, the rest of the run is asked of \<model B\>. Answers that the song already holds are kept. If \<model B\>
> can't use some of them, you are asked before anything is sent. This Resume has sent nothing yet.

- A model without a name is written as "a model without a name".
- \<way\>: `Claude API`, `local AI`, `test provider`.
- Buttons: **Go on with the chosen model** and **Cancel**. Cancel is the default, and Enter, Escape and closing choose it.

## The question about asking again (FR-013)

Title: **Resume interrupted run**

> \<n\> role(s) that already answered would be asked again: \<roles\>. \<n\> role(s) were asked and the song holds no answer; they would be asked
> again: \<roles\>. The earlier request may have been charged. That can cost money again.
>
> Their requests are not as they were: the tools, the output limit or what the model can do has changed. To use the stored answers, cancel,
> set these as they were and resume again.

- Only the sentences for roles that there are.
- When the run's limit leaves fewer requests than there are such roles, before the sentence about money: "This run may send only \<n\> more request(s), so it stops
  before all of them are asked."
- "Answer lost", for a request that ended without an answer: "Turn \<n\> of \<role\> was sent, but no answer came. It may already have been charged."
- "Answer lost" goes on: "If the run still needs that answer, Retry sends the turn again (it may be charged again and the new answer can differ). Abandon stops this
  role's loop; nothing more is sent for it."
- "Answer lost" when the run has no calls left goes on instead: "This run has no calls left, so the turn can't be sent again. Abandon stops this role's loop; nothing
  more is sent for it." Its buttons are **Abandon** and **Cancel**.

- For a model that doesn't charge, the sentence about money is "The model that is chosen now does not charge."
- Buttons: **Ask again (may charge again)**, or **Ask again** for such a model, and **Cancel**. Cancel is the default, and Enter, Escape
  and closing choose it.

## Lines in the Session tab

| Case | Text |
|---|---|
| Cancel, another model | Not resumed: this run last went on with \<A\> (\<way\>), and \<B\> (\<way\>) is chosen now. To go on with \<A\>, choose it in the Models panel and resume again. Nothing was sent by this Resume. |
| Cancel, no model in the record | Not resumed: the record of this run doesn't say which model it started with, and \<B\> (\<way\>) is chosen now. Nothing was sent by this Resume. |
| The plan of a run waits for a decision, on this or another branch | Not resumed: the plan of run \<run\> waits for your decision. Approve or reject it, or cancel that run, and resume again. Nothing was sent by this Resume. |
| The settings changed while the question was open | Not resumed: the chosen model changed from \<B\> (\<way\>) to \<C\> (\<way\>) while Resume was starting. Nothing was sent by this Resume; resume again to go on with \<C\>. |
| No AI, or consent refused | Not resumed: \<A\> (\<way\>) can't be used now. The run is kept. \<the known line, which begins with "Offline:"\> |
| A paid model without a price | Not resumed: \<B\> (\<way\>) can't be used now. The run is kept. \<the known line about the missing price\> |
| Cancel at the question about asking again | Not resumed: with the settings of now these roles would be asked again: \<roles\>. The run is kept. Nothing was sent by this Resume. |
| A role would be asked again and has no call left | Not resumed: with the settings of now these roles would be asked again, but their calls for this run are used up: \<roles\>. Set the tools, the output limit and the model as they were and resume again, or start a new run. The run is kept. Nothing was sent by this Resume. |
| The records can't be read | Not resumed: the run's records can't be read (\<code\>). Nothing was sent by this Resume. |
| The model gave no answer while the run went on | Stopped at \<role\>: \<B\> (\<way\>) can't be used now. The run is kept. \<reason\>; when it isn't known whether it was charged, also: The last request may have been charged; Resume asks you about it first. |
| A usage limit was reached while the run went on | Stopped at \<role\>: a usage limit was reached. The run is kept; its remaining roles were not made offline. Choose Resume interrupted run when the limit allows requests again. \<the known line about the limit\> |
| No call left at a role while the run went on | Stopped at \<role\>: with the settings of now it would be asked again, but its calls for this run are used up. Nothing more was sent and the run is kept. |
| The run has no calls left at a role that needs one | Stopped at \<role\>: this run has no calls left. Nothing more was sent and the run is kept. |
| The run's output tokens are used up at such a role | Stopped at \<role\>: this run's limit of output tokens is used up. Nothing more was sent and the run is kept. |
| The role's own calls are used up while the run went on | Stopped at \<role\>: its calls for this run are used up. Nothing more was sent and the run is kept. |
| A role's second review was not asked before, and the role has no call left | \<n\> role(s) were done offline (\<roles\>), because a request was not sent: the role's calls for this run are used up. It is not asked again. |
| The person stopped the request of a role | Stopped at \<role\>: its request was stopped before an answer came. The run is kept. \<reason\>, and the sentence about the charge |
| Roles would be asked again and the run has no calls left | Not resumed: with the settings of now these roles would be asked again, but this run has no calls left: \<roles\>. Set the tools, the output limit and the model as they were and resume again, or start a new run. The run is kept. Nothing was sent by this Resume. |
| Two lost answers, Retry for both, one call left | Not resumed: this run has no calls left, so turn \<n\> of \<role\> can't be sent again. The run is kept. Nothing was sent by this Resume. |
| The settings changed eight times in one run | Stopped at \<role\>: its settings changed too often in this run, so it can't be asked again. Nothing more was sent and the run is kept. |
| No at a role while the run went on | Stopped before \<role\> was asked again. Nothing more was sent and the run is kept. |
| The same, no model in the record | Not resumed: the AI model of this run can't be used now. The run is kept. \<the same line\> |

A session without a prompter (no window) takes the case "Cancel", for both questions.

A run that stops at a role writes one more line into the session's log: "why it stopped: ", then the code and, for a limit of the person, the known line about
the limit with its value and the page where it is set.

The hint after an interrupted run ends with "; answered requests are not sent again without asking you."
