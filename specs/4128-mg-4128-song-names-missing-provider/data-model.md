# Data Model: MG-4128

## SongProviderNotice (never stored)
- state: none | set_up | missing | recorded | unreadable
- reference: kind, origin, model, id (valid references only)
- code: the read error code for unreadable (composer.provider.json | composer.provider.schema | composer.provider.reference)
- message: the text shown

Source: the song's `composer.provider` draft (schema of quickstart.cpp `providerChoiceText`), unchanged.
