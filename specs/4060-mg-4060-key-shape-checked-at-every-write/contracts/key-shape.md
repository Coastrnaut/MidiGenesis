# Contract: key shape

**Core (Qt-free)**
- `validateClaudeKey(text)`: the trimmed text, or an error with a code of data-model.md and a fixed sentence without the
  value. Order: empty, web address, other provider, length, characters.
- `validateKeySecret` and `validateApiKeyShape` give the same result for every input.

**Qt credential layer**
- `writeClaudeKey(store, target, text)`: checks first; on a refusal it calls nothing on the store. On success it registers
  the key for masking and makes one write of the trimmed text. An error of the store is returned with its own code, masked.
- `readClaudeKey(store, target)`: `cred.none` when nothing is stored; the refusal code for a stored value that fails; else
  the text, registered for masking.
- `validateApiKey(text)` (length and characters) stays for the tokens of compatible servers and inside the stores.

**Commands**
- `studio keys add` returns the refusal code as its error. `studio keys import` lists the refused line with its code.
  `cred.wrong_provider` and `cred.web_address` are new values of existing fields.

**Sentences for the two new codes**
- other provider: "this looks like a key for another AI provider, not a Claude API key; copy a key from the Claude Console"
- web address: "this is a web address, not a key; open the page, copy the API key itself and paste it here"
