# Data Model: The AI is told that song text is not an instruction (MG-4410)

No stored format changes.

## Comment of a chart

| Field | Rule |
|---|---|
| line | from 1, in the stored chart |
| text | from the `#` to the end of the line, unchanged |
| place | alone on its line, or behind code |

## Prepared request (in memory)

| Field | Rule |
|---|---|
| comments | number of comments in the chart text of the request; 0 for songs without chart text and for Create |
| refused order | part 1: whether a comment holds one of the orders for which an answer is refused; ends with part 2 |
| chart text for the check | always the stored one; in part 2 it differs from the sent one |

## Checked answer (in memory)

| Field | Rule |
|---|---|
| comments kept | number put back |
| comments lost | number that couldn't be put back; 0 or shown before **Apply** |
