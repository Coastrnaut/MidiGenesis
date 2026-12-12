# Contract: parse result and record schema mg.claude_cli.stream_record/1

`parseCliStream(stream, expectations, mock) -> CliStreamRecord` never throws, reads nothing, prints nothing.

Failure codes: cli.malformed, cli.isolation_void (message names the rule), cli.api_key_source, cli.model_swap,
cli.max_turns, cli.max_budget, cli.execution_error, cli.usage_limit, cli.error_result, cli.uncertain.

JSON (`streamRecordJson`): {"schema":"mg.claude_cli.stream_record/1","backend":"cli","mock":bool,"ok":bool,
"failure_code":str,"failure_kind":str,"void_rule":str,"session_id":str,"cli_version":str,"init_model":str,
"served_models":[...],"aux_models":[...],"auth_source":str,"init_tools":[...],"mcp_servers":[...],"plugins":[...],
"hook_events":n,"unknown_events":n,"lines":n,"num_turns":n,"permission_denials":n,"result_subtype":str,
"stop_reason":str,"stop_reason_inferred":bool,"usage":{"input_tokens","output_tokens","cache_read_input_tokens",
"cache_creation_input_tokens","reported"},"cost_estimate_usd":number|null,"cost_basis":"estimate_subscription"}.
No prompt text, reply text, thinking text or credential is in the record.
