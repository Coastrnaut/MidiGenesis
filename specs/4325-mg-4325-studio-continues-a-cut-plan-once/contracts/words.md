# Words: MG-4325

## Before the send (plan limits line, replaces "One repair request may follow.")
- "If the answer is cut at this limit, one continuation may follow, and one repair request if the plan is not valid."
- Limits without room for two requests, in the status before the send: "The limits leave room for one plan request only: if the answer is cut, it cannot be continued."

## During the continuation (replaces the repair sentence for this case)
- "The plan was cut at the answer limit; continuing once where it stopped (the request is recorded; it is not resent automatically)..."

## End (through the offline offer of today)
- Cut and not continued: "the plan answer was cut at the answer limit (<limit> tokens) and could not be continued: <reason>. Raise Max tokens in the AI settings and ask again"
- Cut twice: "the plan answer was cut at the answer limit (<limit> tokens) also after one continuation. Raise Max tokens in the AI settings and ask again"

## Generate > Compose note
- "the plan answer was cut at the answer limit and was not sent again; Raise Max tokens in the AI settings for a whole plan; built-in planner used"

## The question (default for the owner; No is the default button, Escape means No)
- Title: "Finish the plan?"
- "The plan from <provider> (<model>) was cut at the answer limit (<limit> tokens). What arrived is kept: Generate > Kept AI plans. One more request can ask for the rest. It is a request of its own and may be charged<, at most <cost>>."
- Buttons: "Send one more request", "Don't send"

## No second request (reasons in "could not be continued: <reason>")
- "you chose not to send one more request"
- "what arrived could not be stored on this computer, so nothing more is asked"
- the text of the limit or of the lock, as those say it today

## Kept
- After an end without a whole plan: "What arrived is kept: Generate > Kept AI plans."
