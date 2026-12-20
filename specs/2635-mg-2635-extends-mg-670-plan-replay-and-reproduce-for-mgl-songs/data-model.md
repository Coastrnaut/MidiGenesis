# Data model: MG-2635

`plan_saved_by` (workspace source only): revision (id), sequence (integer), author (string), reason (string),
operation (string), plan_hash (string), carried_forward (bool: the replayed version is later than the saving one),
complete (bool: the walk ended on a version whose first parent differs or has no parent, not on an unreadable parent or the bound).
