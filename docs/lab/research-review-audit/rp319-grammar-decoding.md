# RP-319: can the LM Studio path hold a model's output to a grammar?

Desk study, 2026-12-22 (EST). Product code read at origin/main `e6a6f24ae1` with `git show`. No model was run, no local
server was contacted and nothing was sent to a provider. All web pages were read on 2026-12-22.

## Answer

| Output | LM Studio's documented HTTP server | Product today |
|---|---|---|
| JSON plans and role answers | **Supported**, through `response_format` with a JSON schema | **Already used**: the schema is sent, then the reply is validated |
| MGL text | **Not supported**: no documented field takes a custom grammar | Not constrained: free text, then validated, then at most one repair |

So for JSON, "constrain or validate" is not an open choice: the product does both. For MGL text the constrained arm
cannot be run on the documented LM Studio HTTP path.

## What the documentation says

1. LM Studio takes a JSON schema in `response_format` (`type: json_schema`) on `POST /v1/chat/completions`. The JSON
   comes back as a string in `choices[0].message.content`. [L1]
2. The backends differ. GGUF models use llama.cpp's grammar sampling; MLX models use Outlines. [L1] MLX support came with
   LM Studio 0.3.4 (2024-10-08). [L2] The pages read name no first version for GGUF. The current MLX engine source has a
   `json_schema` parameter and no parameter for another grammar. [L3]
3. No custom grammar field is documented on the structured-output page [L1], the chat-completions parameter list [L4] or
   the native `/api/v1/chat` page [L5].
4. LM Studio's TypeScript SDK source does define a structured type `"gbnf"` with a `gbnfGrammar` string. [L6] The SDK
   guide describes only Zod and JSON schemas. [L7] Whether the app honours `"gbnf"`, and from which version, is **open**.
   It is an SDK setting; the product uses the HTTP endpoint and not the SDK.
5. llama.cpp's own server is a different backend. Its completion endpoints accept `grammar` (GBNF text) and
   `json_schema`. [C1, C2] Its chat endpoint documents `response_format` and says `/completion`-specific features "are
   also supported" there, without naming `grammar`. [C2]

## Known costs and limits

- **Not every model can do it**, "particularly LLMs below 7B parameters". [L1]
- **Cut-off replies are still invalid.** The model can stay inside an open bracket until the token limit, so a limit
  must always be set; an interrupted reply will probably break the schema. [L7] The product always sends `max_tokens`.
- **The model does not see the schema** in llama.cpp (tool calls are the exception), so the prompt must describe the
  structure too. [C1]
- **Part of JSON Schema is missing** in llama.cpp and is skipped silently. Numeric ranges work for integers only, and a
  `pattern` must start with `^` and end with `$`. [C1]
- **Speed.** Every candidate token is checked against the grammar. An open llama.cpp issue has user reports from about
  8-34 ms for one full pass on a 248,320-token vocabulary up to more than 400 s per token for one ambiguous grammar.
  [C3] These are user figures, not a benchmark of our case.
- **Thinking models.** An open LM Studio report (0.4.10, Qwen3.5, llama.cpp backend) says the schema was applied to the
  reasoning text, leaving `content` empty. Comments repeat it on Windows and say `chat_template_kwargs` had no effect
  through the API. [B1] A second open report (0.4.15) also says the thinking switch was ignored. [B2] Neither page shows
  a maintainer reply. This matters here: the product reads only `content` and turns thinking off with that same field.
- **Shape is not meaning.** A schema or grammar cannot check bar counts, note ranges or whether an engine suits a role.

## What the product sends today (origin/main)

- `buildChatCompletionsBody` (`src/qt/llm.cpp:511-552`) posts `model`, `messages`, `temperature`, `top_p`, `max_tokens`
  and `stream: false` to `<base>/chat/completions`, plus `tools` and a reasoning setting when set. When the request has a
  schema it adds `response_format` with `strict: true`. It has no `grammar` field.
- **JSON song plan** (`src/ai/provider/structured.cpp:331-475`): the schema goes in `response_format` when the server is
  declared able; otherwise it is written into the system prompt. Both ways are followed by a JSON parse, a schema check,
  a musical check and by default one repair (two sends in all). Role answers also carry a schema
  (`src/orchestration/roles/role.cpp:441`).
- **MGL song plan** (`src/orchestration/llm_song_plan.cpp:422-464`): a plain text request with no schema. An option can
  print the MGL grammar in the prompt (MG-2709). That informs the model; it does not constrain it.
- **MG-1254** is partly built. `applyGrammarOption` can attach the MGL grammar to a request, but no shipped adapter
  declares support or sends it, and its task T012 (connect a product route) is open. The attached text is ISO 14977 EBNF.
  llama.cpp needs GBNF, so a converter is also missing.
- A detour exists on paper: MGL has a JSON form with a schema (`docs/mgl/mgl-1.schema.json`). Two of its eight patterns
  use lookahead, which llama.cpp's converter is not documented to handle. This route is untested.

## How much could it help?

Little, on the only earlier count. Of 46 benchmark cells with no accepted MGL plan (44 Qwen, 2 Claude), 37 failed with
no compiler diagnostic, on the output budget or tool protocol, 4 on syntax and 3 on unknown names. A grammar could have
prevented at most 4, or 7 with all names listed (`docs/lab/paper/manuscript.md:781-792`). The raw record is lost, so
this cannot be recounted. First replies are the better target: only 6 of the 46 accepted Qwen direct plans needed no
repair.

## Draft comparison (not registered, not approved, not run)

**Question.** Does holding a local model to the JSON plan schema give more usable first replies than generating freely
and then validating? JSON plans are used because that arm is documented. An MGL arm waits for a verified grammar field
and a tested EBNF-to-GBNF converter.

**Inputs.** 60 new short briefs, none from the 30 tuning prompts and none sealed. One local model file (hash recorded),
one LM Studio version, one backend, the same temperature, token limit and thinking setting. Each brief runs once per
arm, with the arm order drawn at random. Arm V: no `response_format`. Arm C: `response_format` with the schema. The
schema text stands in the prompt of **both** arms, so only the constraint differs. The product's own switch does not do
this (it shows the schema only when unconstrained), so the harness must build the two requests.

**Measures.** Primary: the first reply passes the parse, schema and musical checks (yes or no). Secondary, descriptive:
accepted after at most one repair; failure type (cut off, empty, syntax, schema, musical); output tokens; seconds per
accepted plan; number of different engines chosen, as a guard against narrower plans.

**Sample size.** An exact two-sided McNemar test at 0.05 looks only at briefs where the arms disagree. If C alone passes
on 25% of briefs and V alone on 5%, 60 pairs give 80% power (50 give 70%). At 30% against 5% it is 92%; at 20% against 5%
only 58%. These rates are assumptions, because first-reply failures by type were never recorded. A 20-point gain is also
about the smallest that would justify more work. The 60 pairs cannot show that the arms are equal.

**Stop conditions.** Before the 60 pairs, 5 pilot pairs on separate briefs plus one planted schema that allows a single
fixed value. Stop if the planted value does not come back (no constraint is acting), or if arm C returns empty `content`
with the JSON in the reasoning field. During the run, stop if the server, model file or settings change, or if more than
6 requests fail in transport. No early stop for a good or bad result; the test is read once, at the end. Failed cells
count as failures and are not resent. No remote provider is used.

## Open points

- Does the owner's LM Studio version and Qwen model really apply the schema to `content`? Needs the pilot.
- Does LM Studio honour the SDK's `"gbnf"` type or an undocumented HTTP `grammar` field? Needs one local request.
- RP-319's documentation part is met here. Its comparison arm is a draft only.

## Sources (all read 2026-12-22)

- [L1] https://lmstudio.ai/docs/developer/openai-compat/structured-output
- [L2] https://lmstudio.ai/blog/lmstudio-v0.3.4
- [L3] https://raw.githubusercontent.com/lmstudio-ai/mlx-engine/main/mlx_engine/generate.py
- [L4] https://lmstudio.ai/docs/developer/openai-compat/chat-completions (this list also leaves out `response_format`, so
  it is not complete)
- [L5] https://lmstudio.ai/docs/developer/rest/chat
- [L6] https://raw.githubusercontent.com/lmstudio-ai/lmstudio-js/main/packages/lms-shared-types/src/llm/LLMStructuredPredictionSetting.ts
- [L7] https://lmstudio.ai/docs/typescript/llm-prediction/structured-response
- [C1] https://raw.githubusercontent.com/ggml-org/llama.cpp/master/grammars/README.md
- [C2] https://raw.githubusercontent.com/ggml-org/llama.cpp/master/tools/server/README.md
- [C3] https://github.com/ggml-org/llama.cpp/issues/4218 (user reports)
- [B1] https://github.com/lmstudio-ai/lmstudio-bug-tracker/issues/1773 (user reports)
- [B2] https://github.com/lmstudio-ai/lmstudio-bug-tracker/issues/1990 (user reports)

L6 and the grammar lines of C1 and C2 were read as raw text. The other pages were read through a tool that summarises a
page, so their details should be checked against the page before they are quoted in the paper.
