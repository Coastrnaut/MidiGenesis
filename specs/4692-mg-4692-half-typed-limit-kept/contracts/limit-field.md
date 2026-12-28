# Contract: a "0 = no limit" field (MG-4692)

Applies to the four fields of [data-model.md](../data-model.md).

| Event | Text in the field | Stored value | Field shows | Page | Button action |
|---|---|---|---|---|---|
| key press | anything | unchanged | the text | unchanged | - |
| step (arrow, spin button) | - | new step value at once | it | N1 cleared | - |
| Enter, Tab, click on another field | the field's own display of the stored value | unchanged | it | unchanged | - |
| Enter, Tab, click on another field | finished number | that number | it | N1 cleared | - |
| Enter, Tab, click on another field | unfinished text | unchanged | stored value | N1 for the field | - |
| Provider studio button press | all finished or untouched | as typed | as typed | as today | goes ahead |
| Provider studio button press | any unfinished | unchanged | stored value | N1 for the field | does not go ahead; nothing sent |
| page or window closes | unfinished text | unchanged | - | - | - |

On the provider panel a click on a panel button ends the typing only where it takes the focus; otherwise the text stays and
nothing is stored. A refused text is never stored or logged.

N1 (owner wording): "Not taken: \"%1\" is not a finished number for %2. The limit stays %3. Type 0 for no limit."
