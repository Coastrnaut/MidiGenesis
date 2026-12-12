# Data model: MG-1281

Additions to `mg.studio.provider_run` (version unchanged; additive keys):

| Key | Mock/replay | Offline | Value |
|---|---|---|---|
| payload_categories | yes | no | [{category, text}] from the received request, request order; [] when nothing was sent |
| declared_categories | yes | no | caller's list (provider send: system, user_text; song flow: + assistant_text) |
| undeclared_categories | yes | no | sorted unique payload categories not declared |
| absent_categories | yes | no | sorted declared categories not in the payload; [] when nothing was sent |
| transport_attempts | yes | yes | 0 |
| network_objects | yes | yes | 0 |
| transport_source | yes | yes | "studio CLI has no network code; mock and replay providers run in-process" |
