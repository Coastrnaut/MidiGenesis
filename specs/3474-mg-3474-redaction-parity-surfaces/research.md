# Research: MG-3474

- Decision: the entry point wraps `redactText` and changes nothing else. Rationale: the transcript store's "already redacted"
  check, recorded audit hashes and the preview fingerprint stay valid. Alternative: also run the key masking profile on every
  surface; rejected (changes stored text; FR-010 of MG-1031 keeps the profiles apart).
- Decision: the CLI transcript is the session audit transcript (RecordingProvider with transcripts on), which the studio CLI's
  `--audit` records and replays. Alternative: the studio script transcript; rejected (it records local studio requests, no
  provider text).
- Decision: the consent preview's free text is checked on the decoded JSON body's user turn. Rationale: JSON escaping is not a
  redaction difference.
- Decision: Debug has no runtime assertion of the bound (MG-1031 amendment 001: no gate or CI job runs Debug tests); the time
  is printed in every build and asserted when NDEBUG is defined.
