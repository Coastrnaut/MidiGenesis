# Data model: MG-3781

**Applied difference** (view state of the panel, never stored): `text` (lines built at Apply), `token` (branch head
token right after Apply). States: none -> shown (unverified edit applied) -> shown + "changed since" (head token
differs) -> replaced or removed (next edit or new song applied).
