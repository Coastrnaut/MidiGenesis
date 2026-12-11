# Contract: preflight

`cliAuthPreflight(parent, extra, cliVersion, binarySha256) -> CliPreflight`; Qt-free, reads nothing.
Refusal message: `API-key variables are set (<A>, <B>); Claude Code would bill an API account instead of the
subscription. Unset them and retry; nothing was started.` Names only.
`runClaudeCli` order: argument build (MG-1206 refusals) -> binary hash (`cli.binary_unreadable`) -> preflight
(`cli.api_key_env`) -> cell folder -> start.
