# Research: MG-4060

**R1. Where is the one check?**
- Decision: `keyShapeIssue` in the core stays the only rule. `validateClaudeKey` turns its result into the `cred.*` codes.
  `validateKeySecret` (key ring) and `validateApiKeyShape` (key file) call it.
- Rationale: the rule and its 14 tested values exist (MG-1300). Bounds are equal everywhere (20 and 512).
- Alternatives: a second list in the Qt layer (two rules can drift, which is this fault).

**R2. Why not inside the credential store?**
- Decision: the stores keep `validateApiKey` (length and characters).
- Rationale: they also hold tokens of compatible servers under `MidiGenesis/compatible-token/...`; a token such as `hf_...`
  is right there. The tests replace the store by a double, so a check inside the store would not be seen by them either.
- Alternatives: a check by target name in each of the three stores (three places, and a ring prefix can be any text).

**R3. How is a later route kept from going around the step?**
- Decision: a source check reads `src/` and accepts a write to a credential store only in `writeClaudeKey` and at the one
  restore line of the connect rollback.
- Rationale: the fault came from routes added one by one.
- Alternatives: a non-virtual write in the store class (about 20 test doubles change; no gain for the person).

**R4. What does the person read for a stored value that fails?**
- Decision: `readClaudeKey` tells "none stored" (`cred.none`) from "stored but not usable" (the reason code). The Models
  panel and the connection show that sentence before a request.
- Rationale: "no key is stored" would be wrong and leads the person the wrong way.

**R5. Which addresses?**
- Decision: add `platform.claude.com` and `claude.com`, and for the same reason `anthropic.com` (the address bar may show it
  without `www.`).
- Rationale: a real key never starts with a host name.

**Existing tests**: synthetic keys in the tests start with `sk-ant-`, `sk-fake` or `test-key`; none has a foreign prefix
outside MG-1300, so no test key changes.
