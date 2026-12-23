# Data model: MG-1973

TransitionEntry { file, status: checked | not_checked, code?, sections: int, changes: [{from, to, engines[]}],
none: bool (= checked && changes.size() > 0 && every change has no engine) }.
TransitionReport { schema "mg.transition_report/1", entries (sorted input order), summary {songs, with, without, not_checked} }.
