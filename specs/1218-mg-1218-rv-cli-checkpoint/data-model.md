# Data model: MG-1218 (checkpoint JSONL lines)

- `{"event":"checkpoint_backend","backend":"api|cli","utc":...}` (first line of a new checkpoint)
- `{"event":"loop_dispatch","key":"loop:<key>#<n>","request_hash":...,"attempt":N,"utc":...}`
- `{"event":"loop_answer","key":...,"request_hash":...,"text":...,"stop_reason":...,"iterations":N,
   "tool_calls":[{"name":...,"input":{...}}],"usage":{input_tokens,output_tokens,cache_creation_tokens,cache_read_tokens,reported}}`
- `{"event":"loop_failed","key":...,"code":...,"before_start":bool,"utc":...}`
- Result `cli` block: `loops_replayed`, `loops_uncertain`, `loops_refused`; result `attempt`.
