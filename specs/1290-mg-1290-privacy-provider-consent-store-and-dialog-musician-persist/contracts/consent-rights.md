# Contract: rights answers (adds to specs/896-mg-896-one-consent-store-for-the-studio-cli-and/contracts/consent-store.md)
Store: optional `rights_answers` array of RightsAnswer (data-model.md); absent when empty.
CLI: `studio consent rights (--project DIR | --input FILE) (--answer yes|no | --clear) [--dry-run] [--json]`
  -> {outcome:"recorded"|"cleared"|"would_record"|"would_clear", origin, answer, statement, actor:"cli", recorded_at}
  errors: studio.rights.not_imported (own material, exit 7), studio.usage.params (both or neither of --answer/--clear),
  store errors as `consent record`.
`studio consent show` adds `rights` {imported, origin, answer:"yes"|"no"|"not_answered"|null, statement, actor,
  recorded_at, note}; `consents` and `provider_grants` unchanged.
