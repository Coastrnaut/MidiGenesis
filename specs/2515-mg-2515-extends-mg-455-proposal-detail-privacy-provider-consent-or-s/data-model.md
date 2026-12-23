# Data model: MG-2515

- `ModelSide`: profile (MG-483 id or "offline"), model (label as recorded; "" shown as "no model recorded"), mock.
- `RoleModelChange`: role, from (ModelSide of the proposal), to (ModelSide of the request or configuration), text.
  Text: "Model change for <role>: this proposal was made by <from>; this request goes to <to>." (preview) and
  "<role> now uses <to>; its latest proposal was made by <from>." (announcement); an offline `to` reads
  "<role> now runs offline; nothing will be sent for it ..." A mock side is written "<profile> (<model>, scripted mock)".
