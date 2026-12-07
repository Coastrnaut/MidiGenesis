# Data Model: MG-989

- **SecretStatus**: Ok | NotFound | Unavailable | Locked | Failed.
- **SecretReply**: status, secret bytes (only for Ok lookups; zeroed by the consumer), detail text (no secret).
- **SecretServiceBackend**: lookup(target) -> SecretReply; store(target, bytes) -> SecretReply; clear(target) -> SecretReply.
  Items carry attributes {application: "MidiGenesis", target: <target>} and label <target>.
- **SecretServiceCredentialStore** (CredentialStore): backendName "Secret Service".
  write: validate -> backend.store; Ok -> true; Unavailable -> cred.secret_service_unavailable; Locked ->
  cred.secret_service_locked; Failed -> cred.write_failed. read: Ok and valid UTF-8 -> key; anything else -> none.
  remove: Ok -> true; NotFound or Unavailable -> false; Locked -> cred.secret_service_locked; Failed -> cred.delete_failed.
- **UnavailableTranscriptCipher** (TranscriptCipher): scheme "unavailable"; protect -> transcript.encrypt_failed;
  unprotect -> transcript.decrypt_failed.
