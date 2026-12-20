# Contract: brief form check (MG-1968)

Input JSON (`mg.brief_form/1`; `schema` optional but must match when given):
`{"key": "D minor", "tempo": 96, "meter": "3/4", "sections": {"min": 4, "max": 6}, "length_seconds": 180,
"length_tolerance_seconds": 18}`. Errors: brief_form.schema, brief_form.field, brief_form.type, brief_form.value,
brief_form.empty.

Output JSON: `{"schema": "mg.brief_form_verdict/1", "status": "pass|fail", "tempo_changes": n, "fields": [{"field",
"status", "requested", "delivered"}]}` with the fields in the order key, tempo, meter, sections, length.

Texts: key "D minor"; tempo "96" or "96.5" (BPM, up to 3 decimals); meter "3/4" (delivered lists every distinct metre
of the song, "3/4, 4/4"); sections "4..6" / "5"; length "180.0 s +- 18.0" / "176.3 s"; delivered "not declared" when
the song declares no key or opening tempo.
