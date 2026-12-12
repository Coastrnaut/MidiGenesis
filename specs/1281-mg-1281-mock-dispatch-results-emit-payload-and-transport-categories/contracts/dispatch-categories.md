# Contract: dispatch categories (MG-1281)

1. Offline (`--provider offline` or none): manifest gains transport_attempts 0, network_objects 0, transport_source;
   no consent is read, no budget attempt is made (unchanged behaviour).
2. Mock or replay: the manifest carries the keys of data-model.md from its first line, so refusals (consent 8,
   budget 9, dry run) carry them with payload_categories [] and absent_categories [].
3. At send: the provider is wrapped in a receive recorder; after `send`, payload_categories =
   payloadCategories(received request); undeclared and absent are recomputed (categoryReport).
4. Category mapping: system text -> system; each user turn text -> user_text, each of its tool results -> tool_results
   (text = content); each assistant turn text -> assistant_text, each tool call -> tool_calls (text = name + " " +
   compact input JSON); each tool definition -> tool_definitions (text = name + ": " + description); an output schema
   -> output_schema (compact JSON). Empty texts add no entry.
