# Research: MG-1300

- Decision: recognise only well-known other-provider prefixes (sk-proj-, sk-svcacct-, sk-or-, AIza, gsk_, xai-, hf_,
  pplx-) instead of requiring "sk-ant-". Rationale: existing synthetic keys and fixtures use other "sk-" shapes; a
  strict prefix rule would also refuse future Claude key formats. Alternative: require sk-ant- (rejected).
- Decision: a url is a value containing "://" or starting with www., console.anthropic.com, api.anthropic.com or
  claude.ai (case-insensitive). Rationale: the console page address is the usual mistaken paste.
- Decision: keep the error code connect.key_format and add `ConnectError::reason`. Rationale: callers branch on the
  code; the reason types the cause without a new code.
- Decision: readiness lives in mg::ai and takes the plan check as (ok, first reason code). Rationale: ai must not
  depend on orchestration; the test feeds the real plan checker's result.
- Decision: ambiguity = another listed, non-retired model with the same lifecycle rank, created date and line as the
  selected one. Rationale: exactly the cases where only the provider's list order decides (MG-587 rule).
- Decision: AC-1 runs on every platform with the portable SecretServiceCredentialStore policy over a mock backend.
