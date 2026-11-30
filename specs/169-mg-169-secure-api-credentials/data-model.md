# Data Model: MG-169 Secure API credentials

| Entity | Fields | Rules |
|---|---|---|
| CredentialStore | read(target) -> optional key; write(target, key) -> Result<bool>; remove(target) -> Result<bool>; backendName | write validates first; remove of a missing target returns false (not an error) |
| WindowsCredentialStore | (Credential Manager) | CRED_TYPE_GENERIC, CRED_PERSIST_LOCAL_MACHINE, buffers wiped |
| CredentialPolicy | target (default `MidiGenesis/claude-api-key`), allowDevEnvironmentOverride (default false) | |
| CredentialOrigin | None, CredentialManager, DevEnvironment | status only, never the key |
| API key | opaque string | "trimmed; printable ASCII 0x21-0x7E; length 20 to 512"; codes cred.empty, cred.too_short, cred.too_long, cred.bad_chars |
