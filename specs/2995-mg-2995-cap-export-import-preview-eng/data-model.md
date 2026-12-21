# Data model: import preview

**ImportPart**: `index` (place in the song), `name`, `notes`, `role`, `canLead` (has notes and is not drums or percussion).

**ImportPreview**: `parts`, `lead` (index of the first part with the role Lead, or none), `suggestion` (index by the
declared lead rule, only when `lead` is none).

**Choice**: none (roles as read), or the index of a part with `canLead`.

Transition by a choice: that part's role becomes Lead; every other Lead becomes Other; everything else stays. Choosing the
part that is already the only lead changes nothing. An index that cannot lead is refused and changes nothing.
