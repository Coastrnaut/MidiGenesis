# Data model: MG-4958, paid path

Nothing new is stored. In the window only:

| Name | Where | Meaning | Ends |
|---|---|---|---|
| branch in front | each of the three tabs | id given by the shell | at the next switch |
| branch of the request | AI verbs tab | the branch in front at Prepare, or at the offer of a stored answer | at the next Prepare |
| branch of the applied result | AI verbs tab | for "The song has changed since this edit." | at the next Apply |
| answers laid aside | AI verbs tab | one result or stored answer per branch whose place another branch's took, with its request, check, candidate id, call, connection and texts | when its branch is in front again, or the window closes (which asks when the tab has the only copy) |
| not seen yet | AI verbs tab | a decline or a plain answer that came but was not on the screen; its file isn't marked as used | when the tab shows it |
| waiting answer | AI verbs tab | a stored answer refused only for its branch | when it is offered, or its text leaves the box |

States of a result: offered (its branch is in front) <-> waiting (another branch is in front). Both end by Apply (offered
only), Cancel, or a new Prepare on their own branch. A Prepare on another branch lays a waiting one aside; that isn't an end.
