# Contract: credential and transcript-cipher seam (MG-989)

| Call | Windows | Linux |
|---|---|---|
| `makePlatformCredentialStore()` | `WindowsCredentialStore` (backend name `Windows Credential Manager`) | `SecretServiceCredentialStore` over `makeSecretServiceBackend()` (backend name `Secret Service`) |
| `makeSecretServiceBackend()` | backend answering Unavailable | QtDBus transport (when built with Qt6::DBus), else Unavailable |
| `makePlatformTranscriptCipher()` | `DpapiTranscriptCipher` (`dpapi-user-v1`) | `UnavailableTranscriptCipher` |
| `encodeAuditFile(a, true)` | unchanged bytes / message | `audit.encrypt_failed`: "encrypted audits need Windows data protection, which this platform does not have; save the audit without encryption" |

Error codes and messages of the Secret Service store:

| Code | Message |
|---|---|
| `cred.secret_service_unavailable` | no desktop keyring (freedesktop Secret Service, for example GNOME Keyring or KWallet) is reachable; the key was not saved. Start or install a keyring and try again. |
| `cred.secret_service_locked` | the desktop keyring is locked; unlock it (for example by signing in to the desktop) and try again. The key was not saved. (on remove: "... and try again. Nothing was deleted.") |
| `cred.write_failed` | the desktop keyring refused to store the key (<redacted detail>) |
| `cred.delete_failed` | the desktop keyring could not delete the key (<redacted detail>) |

Validation codes are shared with Windows (`cred.empty`, `cred.too_short`, `cred.too_long`, `cred.bad_chars`).
Every D-Bus call uses a 5000 ms timeout. No call writes a file.
