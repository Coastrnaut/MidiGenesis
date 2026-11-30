# Research: MG-169 Secure API credentials

## R1 Backend

- Decision: Windows Credential Manager generic credential, target `MidiGenesis/claude-api-key`,
  `CRED_PERSIST_LOCAL_MACHINE` (per user, this computer, no roaming), user name `MidiGenesis`.
- Rationale: S080 (Microsoft Learn, CredWriteW/CredReadW/CREDENTIALW, accessed 2026-11-30): CredWriteW
  creates or replaces by TargetName/Type; CredReadW returns ERROR_NOT_FOUND when missing and must be
  freed with CredFree; generic blob limit 5*512 bytes. Credentials are protected per user by the OS.
- Alternatives: DPAPI-encrypted file (S081) - rejected as a second store with its own file lifecycle;
  QSettings - forbidden (plaintext).

## R2 Validation

- Decision: trim, then printable ASCII 0x21-0x7E, length 20..512 (well under the 2560-byte blob limit).
- Rationale: provider keys are opaque ASCII tokens; rejecting whitespace/control/non-ASCII catches paste
  mistakes without asserting a provider-specific prefix (keys may change format).

## R3 Development override

- Decision: `MIDIGENESIS_DEV_ANTHROPIC_API_KEY`, read only when `CredentialPolicy::allowDevEnvironmentOverride`
  is true (default false). The studio never sets it in this feature.

## R4 Redaction

- Decision: replace explicit secrets (>= 4 chars) and patterns `sk-ant-[A-Za-z0-9_-]{4,}`,
  `Bearer <token>`, `x-api-key[:=] <token>` with `[REDACTED]`.
- Rationale: S066 decision "log request-id redacting keys"; covers both auth header forms.

## R5 Memory hygiene

- Decision: SecureZeroMemory on the CredReadW blob before CredFree and on the UTF-8 buffer after CredWriteW.
