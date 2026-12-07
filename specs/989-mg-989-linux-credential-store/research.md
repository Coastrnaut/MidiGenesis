# Research: MG-989

## R1 Linux keyring access
- Decision: freedesktop Secret Service API over the session D-Bus with QtDBus (org.freedesktop.secrets,
  /org/freedesktop/secrets; Service.OpenSession, SearchItems, Unlock, ReadAlias, Collection.CreateItem,
  Item.GetSecret, Item.Delete, Session.Close).
- Rationale: named by the plan; Qt DBus ships with Qt 6 on Linux, so no new third-party library.
- Alternatives: libsecret (extra C dependency and GLib main loop); QtKeychain (third-party); a plaintext or
  obfuscated file (forbidden).

## R2 Session algorithm
- Decision: `plain` on the local session bus; buffers zeroed after use.
- Rationale: the bus is a per-user local socket; the spec allows plain; DH adds code with no network exposure gain.
- Alternatives: dh-ietf1024-sha256-aes128-cbc-pkcs7 (later, contract unchanged).

## R3 Locked keyring
- Decision: Unlock without running the returned prompt; a non-"/" prompt path means `cred.secret_service_locked`.
- Rationale: no surprise dialogs from a background store call; no automatic retry.

## R4 Transcript and audit encryption on Linux
- Decision: refuse (UnavailableTranscriptCipher, Linux-specific audit message).
- Rationale: schema 0004 admits only `dpapi-user-v1` and `test-only-v1`; a new scheme needs a migration.
- Alternatives: AES-GCM via OpenSSL with a keyring-held data key (needs the schema change, a new dependency).

## R5 Testability on the Windows agent machine
- Decision: backend interface with a mock; the D-Bus transport compiled only on Linux.
- Rationale: no Linux toolchain on the agent machine (WSL images have no compiler, rechecked 2026-12-07); Linux CI (L4)
  compiles and runs the real path.
