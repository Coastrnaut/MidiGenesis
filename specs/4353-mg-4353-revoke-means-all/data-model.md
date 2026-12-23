# Data Model: Revoke withdraws every consent, and a new yes works again (MG-4353)

This feature adds no file and no field. The stored withdrawal is that of MG-4365
([data-model.md](../4365-mg-4365-withdrawn-consent-stays-withdrawn/data-model.md)).

## In memory

| What | Fields | Lives |
|---|---|---|
| Result of a withdrawal | what it covers; stored or not, with the cause; files whose old entries stayed; number of open paid batches; stopped requests | until the next action on the same place |
| Withdrawals not stored | what each covers | in the program, until the same withdrawal is stored or a new yes is given for a way (then only for that way) |

## States of one way

`allowed` -> (Revoke) -> `withdrawn, stored` or `withdrawn here only` -> (new yes) -> `allowed`. In both withdrawn states nothing is sent. After a
restart `withdrawn here only` can be `allowed` again; that is what the message says.
