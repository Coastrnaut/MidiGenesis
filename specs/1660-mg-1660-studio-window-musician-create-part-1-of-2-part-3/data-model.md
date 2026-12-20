# Data model: Panel into reach, reset isolation

Saved per-user values (unchanged format): `layoutSettingKey(page, level)` (dock arrangement), `foldSettingKey(page,
level)` (folds), `editSplitterSettingKey(level)` (Edit page split sizes). A reset of (page, level) removes the first
two for that pair and the third only when page = Edit.
