# MG-361 Role context and per-role tools: research notes

This Round 3 research note supports the owner amendment of 2026-12-01 (autocreator.md section 6). Its sources, S580 to S586, are registered in docs/lab/engineering/research/sources.json and in source-register.md. Each source was read live on 2026-11-30 as a read-only page fetch. All claims below are paraphrased.

## Sources

### S580: Anthropic, Tool use with Claude

- **Section**: Pricing
- **Paraphrase**: Requests are billed on every input token. That includes the tools parameter (names, descriptions and schemas), the tool_use and tool_result blocks, and a tool-use system prompt that depends on the model.
- **Design hypothesis**: A small curated set per role bounds the definition tokens sent on every loop iteration.
- **Alternatives**: Offer the whole registry (rejected: every definition is paid for on every request).
- **Test**: `test_mcp_role_tools` checks that each role offers at most 12 tools.

### S581: Anthropic, Tool search tool

- **Section**: Introduction; Limits and best practices
- **Paraphrase**: Loading every definition bloats the context. The vendor reports that selection accuracy degrades beyond about 30 to 50 tools, and recommends loading only the few tools a request needs.
- **Design hypothesis**: A cap of 12 tools per role stays well below the reported degradation range.
- **Alternatives**: Server-side tool search (rejected for now: it is Claude-only and not usable for local Qwen).
- **Test**: Validation enforces the cap of 12.

### S582: Anthropic, Structured outputs

- **Section**: JSON Schema limitations; Schema complexity limits
- **Paraphrase**: Strict schemas do not support bound keywords, oneOf, not or recursion, and every object must set additionalProperties to false. One request allows at most 20 strict tools, 24 optional parameters in total and 16 union-typed parameters.
- **Design hypothesis**: Projecting each registry schema to the strict subset, and keeping only the listed optional parameters, keeps every role request within the limits. The full registry validation still runs inside the handler.
- **Alternatives**: Non-strict tools (rejected: MG-174 requires strict tools). Sending the registry schemas unchanged (rejected).
- **Test**: The validator checks 20/24/16 for each role. The projected schemas pass `ai::checkProviderSchema`.

### S583: Anthropic, Strict tool use

- **Section**: Introduction; How it works
- **Paraphrase**: Strict tools constrain the model's inputs to the schema, and constrain tool names to the tools provided.
- **Design hypothesis**: Without identity, path, session or project fields in the offered schemas, a model cannot redirect a tool to another workspace, file or branch.
- **Alternatives**: Let the model pass ids (rejected: confused-deputy risk).
- **Test**: No offered schema contains `session_id`, `project_id`, `path` or `file`. Extra fields are refused.

### S584: LM Studio, Tool Use

- **Section**: Tool use overview
- **Paraphrase**: The OpenAI-style tools API puts the definitions into the prompt through the model's template or a default prompt. Smaller models can emit malformed calls.
- **Design hypothesis**: Short role lists suit the local model path, and malformed or unknown calls never run.
- **Alternatives**: A separate, larger list for Claude only (deferred to MG-375).
- **Test**: The tool loop refuses a call to a tool that was not offered, and no handler runs.

### S585: MCP specification 2025-06-18, Tools

- **Section**: User Interaction Model; Security Considerations
- **Paraphrase**: The specification recommends:
  - a human in the loop who can deny invocations
  - showing which tools are exposed
  - validating inputs
  - treating annotations as untrusted
  - auditing usage
- **Design hypothesis**: Classifying tools from registry metadata, validating inputs twice, recording the exposed tool names for each task, and staging every change keeps the person in control.
- **Alternatives**: Trust annotations (rejected).
- **Test**: The record event lists the exposed tools. The propose path produces staged proposals only, and main stays unchanged.

### S586: Paramanayakam et al. 2024, Less is More (DATE 2025)

- **Section**: Abstract
- **Paraphrase**: Offering fewer, selected tools improved function-calling success on edge hardware and lowered time and power.
- **Design hypothesis**: Role subsets help the local 27B model.
- **Alternatives**: The full registry with a larger context (left to MG-375).
- **Test**: None here. MG-375 measures the comparison.

## Limitations

- All the Anthropic sources are living vendor pages, and the accuracy remarks come without a published method.
- The only academic source (S586) was read at the level of its abstract. It is a general function-calling benchmark and has nothing to do with music.
- No claim is made that tool use improves MidiGenesis results. MG-375 compares plan-only and tool-use runs on symbolic metrics, repair turns, calls and cost.
- Everything in this feature was exercised with scripted mock providers only.
