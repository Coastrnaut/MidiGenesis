# Contract: MG-1365

- Proxy: a request to this computer or to an approved LAN server never uses a proxy; an approved remote host keeps this
  computer's proxy settings (spec FR-001). There is no per-provider proxy option.
- Refusal codes: `proof_e.no_local_read` ("the sentence was not read locally first; nothing was sent");
  `studio.usage.params` for an output budget outside 0 to 65536 or a tool minimum outside 1 to 65536 (the command's schema
  refuses it first; `studio.usage.output_budget` is the handler's own check behind it).
- Test names: `backlog.cap_0079.ac01_close_redirect_proxy_allowlist_bypas`,
  `backlog.cap_0079.ac02_process_free_text_locally_before_clo`, `backlog.cap_0079.ac03_set_role_call_token_limit_budget`.
