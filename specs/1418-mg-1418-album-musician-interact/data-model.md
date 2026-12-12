# Data Model: Intended seams, a transitions switch and a user order profile

## SongFromSourceRequest (changed)

| Field | Type | Rule |
|---|---|---|
| transitions | bool, default true | false: the planned fills and pickups are left out; nothing else changes |

## SongFromSourceReport (changed content, same fields)

- With `transitions` false: one note per planned join, "section <label>: <kind> left out (transitions off)", in
  section order.

## album::PairRelation (changed)

| Field | Type | Rule |
|---|---|---|
| intended | bool, default false | the plan marks this join as meant; written to JSON only when true; changes no validation |
