# Contract: the named model is the asked model (MG-4844)

## Comparison

Same = the same model id and the same provider profile id. "None usable" differs from every model.

| Place | When | On a difference |
|---|---|---|
| AI action window | at Create, before the question about an imported song, and again after it | 0 requests, nothing stored; the window names the new model |
| "Compose with AI", approval | at the press, and after the recipient question | nothing approved, 0 requests; the page names both and then the new one |
| Connection of the AI actions | before its consent question and before the first request, whenever a provider is set, also one that can't be used | `ctx.model_changed`; the action ends as failed with 0 requests |
| Write panel | at Send, and after the question about an earlier reply; no usable AI is a difference | 0 requests, no send recorded; the preview is dropped |

## Wording (new; for the owner)

1. Action window: "Nothing was sent: the AI has changed since this window was opened. It was {old}; now it is {new}. Press Create candidate again to ask {new}."
   Same model, other address: "Nothing was sent: the connection to {model} has changed since this window was opened." and the same ending.
2. Connection: "the AI has changed: this action was made for {old}, and now {new} is connected; nothing was sent"
3. Write panel: "Nothing was sent: this request was prepared for {old}, and now {new} is chosen. Prepare it again."
4. AI switched off: the existing text "No model can be used: ... Choose the offline engine to do this without a model.", after "Nothing was sent.", and then
   "Or connect an AI and press Preview again."
5. Write panel without a usable AI: "Nothing was sent: this request was prepared for {old}, and no AI can be used now. Prepare it again when one is connected."
6. Route of the action window: "Goes to: Claude API, {model} (paid)", "Goes to: LM Studio on this computer, {model}" or "Goes to: {host}, {model} (may be charged)"
   (the last words whenever the model may cost money, by the program's one rule for that)
7. Under it, when Claude Code is chosen: "Claude Code isn't used for this action."
8. "Compose with AI", beside the approval: "{route}. The roles send up to 32 requests." or "No AI can be used ({why}), so the roles run offline."
9. "Compose with AI", refused: "Nothing was started or sent: the AI has changed since this plan was shown. Before: {8} Now: {8} Press Approve plan and generate again to
   go on with it."
10. Alternatives left when AI is switched off: "AI was switched off; the rest was not asked for"

## Windows that name a model before a send

| Window | Named from | Why the name is right |
|---|---|---|
| AI action window | copy made when it opens | **repaired here** |
| Write panel (brief, Write, repair) | the AI chosen now | **repaired here** for a change to another AI; a repair request belongs to the run and goes to the AI that wrote the first answer, which the status names |
| AI verbs panel (Create, Section edit, Global change, Ask) | the transport kept with the preview | the same object sends; the API session refuses after a change of its settings (MG-4106) |
| Claude API question | the session that sends | built from the options of that session |
| Claude Code send preview | the prepared call | it sends that call; its text shows program, model and content |
| AI song page: approval | the plan names its author, the roles ask the AI of now | **repaired here**: the page names the AI of now beside the button and compares |
| AI song page: Start generation of an approved plan (MG-4871) | the AI of now | **repaired by amendment 001**: named beside the button and compared, with the AI of the approval when it was another one |
| Session tab: its Start buttons and Resume interrupted run | the AI of now | **repaired by amendment 001** |
| AI song page: plan | the connection just fetched | named and sent in the same step; its repair and "ask again" use the recorded name, and "ask again" refuses another one |
| Composer session | the provider chosen at Start | the run keeps that provider; a network change stops the run (MG-4105) |
| Composer session, resumed | the AI of now | it can be another one than before the interruption; MG-4558 names it at Start |
| Cost line of the AI song page | the stored settings | read anew when the connection changes (this feature) |
| Command line, MCP | none | neither calls the connection of the AI actions |
| Cloud offer after a failed local request | the offered target | the accepted offer is the route of that one request |
| Provider studio: status, test request, batch | the settings read at the press | the question is asked for the same settings that build the request, and input is shut out while it runs |
| Song factory: Ask | the recorded plan | each send is compared with the approved plan |
