# Data model: MG-1328

In memory only; nothing is stored.

| Entity | Fields | Rules |
|---|---|---|
| PersonalField | kind (title, track_name, metadata, personal_term, account_email, user_name), position (int: track index, metadata key order, term index; 0 otherwise), value (in memory only, never output), measured (bool), reason when not measured (short, alias) | measured only when value has >= 3 code points and is not an alias or role name |
| PersonalInventory | fields, sharing (title: bool, track_names: bool) | built from Composition + PrivacyPolicy + OperatorContext |
| OperatorContext | account_email, user_name (each optional, <= 320 bytes, valid UTF-8, no control characters), personal_terms (at most 64, each <= 320 bytes) | from `--context-file`; never echoed |
| RecordMeasurement | seq, status (cloud, not_cloud, mock, not_measurable), present: [{kind, position, needed}], surplus (int), minimal (bool) | minimal only for status cloud and surplus 0 |
| PayloadReport | schema `mg.privacy.payload_report/1`, sharing, records, counts {records, cloud, measured, not_measurable, mock, not_cloud, minimal, surplus_fields}, not_measured fields [{kind, position, reason}], outcome | outcome rule in research R4 |

State: none (pure function of the song, the audit file and the options).
