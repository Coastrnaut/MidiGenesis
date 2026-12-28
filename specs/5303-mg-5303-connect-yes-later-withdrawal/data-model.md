# Data model: A withdrawal after the yes to connect wins

No stored format changes. The note `after` of a permission (MG-4365) keeps its meaning; for connecting it now holds the number of the press.

## YesMoment (memory only, one attempt)

| Field | Meaning |
|---|---|
| `highest` | number of the last stored withdrawal when the person said yes; 0 without any |
| `order` | the program's own order number at that time, for withdrawals that couldn't be stored |

Rules:

- Made from a reading of the record. A record that can't be read gives an error in its place, and that is kept too.
- A withdrawal is later than the yes when its entry number is above `highest`, or, for one that couldn't be stored, its order number is above `order`.
- A new press replaces it. It is never written to disk or shown.

## An attempt to connect

1. Press: moment noted.
2. Model list and choice of the model. **Use (model)** notes the moment anew.
3. Look: a permission counts, or no later withdrawal covers it: go on. Otherwise the end; nothing was stored.
4. Key stored.
5. Permission stored with the moment, then looked at. It doesn't count: steps 4 and 5 are taken back.
6. Settings stored. Connected.
