# Data model: MG-4958, paid path

Nothing new is stored. In the window only:

| Name | Where | Meaning | Ends |
|---|---|---|---|
| branch in front | each of the three tabs | id given by the shell | at the next switch |
| branch of the request | AI verbs tab | the branch in front at Prepare, or at the offer of a stored answer | at the next Prepare |
| branch of the applied result | AI verbs tab | for "The song has changed since this edit." | at the next Apply |
| waiting answer | AI verbs tab | a stored answer refused only for its branch | when it is offered, or its text leaves the box |

States of a result: offered (its branch is in front) <-> waiting (another branch is in front). Both end by Apply (offered
only), Cancel, or a new Prepare.
