# Tool-use process traces in RC1 paid-run records (read-only)

Research helper, 2026-12-09. Scope: the owner's request, relayed by the PM, to "look into these further ... especially
the tool use". Only process fields were read: event types, tool names, call counts, stop reasons, failure codes,
tokens and charged USD. No MGL, plan or song text was read or quoted. No metric, adherence or score value was used.
Tool inputs were hashed (sha256, first 12 hex) only to tell whether two drafts were identical.

Sources:
- Part A: `C:/GIT/MidiGenesis-out/rc1-supp/R1-B2B4/` files `wire.jsonl`, `checkpoint.jsonl`, `cells.jsonl`,
  `result.json` (no separate segment files; both segments are appended in the same files).
- Part B: `C:/GIT/MidiGenesis-out/rp031/stage2/c-P007` .. `c-P030`, files `result.json` (fields `generation.*`,
  `plan.status`, `plan.real_path`, `final.song_kept`, `final.committed`, `wire.*`), `wire.jsonl`, `checkpoint.jsonl`.
  Folder `O2` is defined in `docs/lab/paper/v2/rp031-stage1-commands.md` line 159.

## Part A. R-1 bench, arm claude-tools, `--tool-iterations 2`

### What the records hold
- `result.json` `budget`: `tool_iterations` 2, `max_tokens` 8192, `repairs` 1, effort medium. Seeds 2, 3, 4.
- Every dispatch offered 2 tools (`wire.jsonl` `tools_offered` 2 on all 179 dispatches): `mgl_engines` and `mgl_check`.
- `cells.jsonl`: 90 cells. 89 are `failed` with `tool.loop_limit`, each with `requests` 2 and `stop_reasons`
  `[tool_use, tool_use]`. 1 cell (P022 seed 2) is `claude.invalid_request_error` with 1 request: the key-1 usage
  limit (`wire.jsonl` line 254, `failure_kind` spend_limit, HTTP 400), followed by the key_ring rollover to key-2
  (line 255). That request has no answer, so it has no tool trace.
- Segments: `result.json` `cells_already_done` 64, `cells_run_this_process` 26. In `wire.jsonl` the run# counter
  restarts at the segment-2 start (run#1 at 2026-12-10T03:45:40Z). Segment 1 = 63 loop_limit cells + the P022/2
  failure; segment 2 = 26 loop_limit cells.
- **Tool results are not recorded.** `checkpoint.jsonl` keeps each answer (tool names and inputs) and only a
  `request_hash` for the next request. The tool's reply (for example what `mgl_check` reported) is inside that hashed
  request and is not stored anywhere in this folder. So the number of errors per check, and whether a check said
  valid or invalid, **cannot be read from these records**.

### Per call (89 cells, 178 answered calls)
- Call 1: 89/89 ended `tool_use`. No cell answered without a tool. `turns` 1 on every call 1.
- Call 2: 89/89 ended `tool_use`. `turns` 3 on every call 2 (prompt, call-1 tool request, tool results).
- The tools requested in call 2 were never run: the cap of 2 iterations ends the cell first (`tool.loop_limit`).
- Tool calls in answers: 296 in all (`wire.jsonl` `tool_names`): `mgl_engines` 221, `mgl_check` 75.
- Tool calls per cell as (call 1, call 2): (2,1) 39 cells, (3,1) 23, (1,1) 14, (2,2) 6, (3,2) 6, (4,1) 1.

### Tool-call patterns (call 1 -> call 2), all 89 cells

| Pattern | Cells | Seg 1 | Seg 2 |
|---|---|---|---|
| engines x2 -> check x1 | 35 | 24 | 11 |
| engines x3 -> check x1 | 21 | 14 | 7 |
| engines x1 -> check x1 | 7 | 4 | 3 |
| engines x4 -> check x1 | 1 | 0 | 1 |
| check x1 -> check x1 | 5 | 3 | 2 |
| engines x2 -> engines x2 | 6 | 6 | 0 |
| engines x3 -> engines x2 | 6 | 5 | 1 |
| engines x2 -> engines x1 | 4 | 4 | 0 |
| engines x3 -> engines x1 | 2 | 1 | 1 |
| engines x1 -> engines x1 | 1 | 1 | 0 |
| check x1 -> engines x1 | 1 | 1 | 0 |
| **Total** | **89** | **63** | **26** |

Summary of the patterns:
- Call 1 was an engine lookup (`mgl_engines` only) in 83/89 cells. It was a draft check (`mgl_check`) in 6/89.
- Call 2 submitted a draft to `mgl_check` in 69/89 cells (64 after a lookup, 5 after an earlier check).
  Call 2 was still an engine lookup in 20/89 cells.
- Call 2 repeated a call-1 tool name in 24/89 cells (19 engines->engines, 5 check->check). In 65/89 it switched tool.
- In all 5 check->check cells the call-2 draft hash differs from the call-1 draft hash: the model revised its draft
  after seeing one check result. Whether that result reported errors, and whether there were fewer of them, is not
  recorded (see above).
- No cell had a second check result returned to the model. So no cell can show a check -> fix -> re-check sequence.

### Tokens and cost (from `checkpoint.jsonl` usage and `wire.jsonl` `charged_usd`)

| | Seg 1 (63) | Seg 2 (26) |
|---|---|---|
| Call 1 input tokens, median | 4993 | 4993 |
| Call 1 output tokens, median (max) | 148 (1545) | 169 (1873) |
| Call 1 USD, median / sum | 0.0229 / 1.5731 | 0.0234 / 0.6812 |
| Call 2 input tokens, median | 9762 | 10821 |
| Call 2 output tokens, median (max) | 1420 (3533) | 1503 (3987) |
| Call 2 USD, median / sum | 0.0682 / 4.1854 | 0.0696 / 1.9560 |

- Answered calls charged 8.395776 USD in all. `result.json` `wire_log_totals.charged_usd` is 8.584376: the difference,
  0.188600, is the charge recorded on the refused P022/2 request (`wire.jsonl` line 254).
- No call ended on `max_tokens` (cap 8192; max output 3987).

### Did segment 2 look like segment 1?
Mostly yes: same two-step shape, same stop reasons, same call-1 cost, same failure. One difference: call 2 reached
`mgl_check` in 24/26 segment-2 cells (92%) against 45/63 segment-1 cells (71%). Segment 2 is small (26 cells), so
this is a description only.

### Plain answer
- What the tools were doing: in the first call the model looked up engines for its tracks (mostly 2-3 lookups). In the
  second call it wrote a draft and sent it to `mgl_check` (69/89), or was still looking up engines (20/89). That is
  the normal order for this task (look up, draft, check, then answer). The cap of 2 iterations stopped every cell at
  the moment the draft was submitted for checking, before the model saw the check result.
- Converging or wandering: the trace shows a steady, ordered sequence, not wandering (no cell went back and forth;
  only 1 cell went check -> engines). Convergence toward a valid plan **cannot be judged**: the check results are not
  stored, and no cell got as far as a second check.
- Calls needed: a lower bound only. The 69 cells that sent a draft to `mgl_check` at call 2 needed at least 3 calls
  (receive the check result, then answer). The 20 cells still looking up engines needed at least 4. How many calls a
  typical cell needs beyond that (repairs after a failed check) is unknown from these records. For comparison, the
  aisong roles in Part B had 4 calls each and still hit the limit in 32 of 135 role loops.

### Per-cell table (89 answered cells; "eng" = `mgl_engines`, "check" = `mgl_check`)

| Cell (prompt/seed) | Seg | Call 1 tools | Call 2 tools | Stop 1/2 | In tok 1/2 | Out tok 1/2 | USD 1/2 |
|---|---|---|---|---|---|---|---|
| P001/2 | 1 | eng x2 | check x1 | tool_use/tool_use | 4994/12510 | 143/2306 | 0.022836/0.096160 |
| P001/3 | 1 | check x1 | check x1 | tool_use/tool_use | 4994/6275 | 1076/1003 | 0.041496/0.045160 |
| P001/4 | 1 | eng x1 | check x1 | tool_use/tool_use | 4994/9762 | 123/1472 | 0.022436/0.068488 |
| P002/2 | 1 | eng x1 | eng x1 | tool_use/tool_use | 4994/6728 | 89/222 | 0.021756/0.031352 |
| P002/3 | 1 | eng x2 | check x1 | tool_use/tool_use | 4994/7787 | 136/1789 | 0.022696/0.066928 |
| P002/4 | 1 | eng x1 | check x1 | tool_use/tool_use | 4994/6728 | 102/1342 | 0.022016/0.053752 |
| P003/2 | 1 | eng x2 | eng x2 | tool_use/tool_use | 4992/10574 | 121/131 | 0.022388/0.044916 |
| P003/3 | 1 | eng x2 | eng x1 | tool_use/tool_use | 4992/10574 | 121/109 | 0.022388/0.044476 |
| P003/4 | 1 | eng x2 | check x1 | tool_use/tool_use | 4992/10574 | 118/2243 | 0.022328/0.087156 |
| P004/2 | 1 | eng x3 | check x1 | tool_use/tool_use | 4994/12575 | 169/1444 | 0.023356/0.079180 |
| P004/3 | 1 | eng x3 | check x1 | tool_use/tool_use | 4994/12575 | 169/2182 | 0.023356/0.093940 |
| P004/4 | 1 | eng x3 | check x1 | tool_use/tool_use | 4994/12575 | 169/1234 | 0.023356/0.074980 |
| P005/2 | 1 | eng x2 | eng x2 | tool_use/tool_use | 4990/11541 | 118/143 | 0.022320/0.049024 |
| P005/3 | 1 | eng x3 | check x1 | tool_use/tool_use | 4990/12571 | 172/1488 | 0.023400/0.080044 |
| P005/4 | 1 | eng x3 | check x1 | tool_use/tool_use | 4990/12571 | 186/1479 | 0.023680/0.079864 |
| P006/2 | 1 | check x1 | check x1 | tool_use/tool_use | 4987/6437 | 1545/1574 | 0.050848/0.057228 |
| P006/3 | 1 | eng x3 | check x1 | tool_use/tool_use | 4987/10014 | 980/2008 | 0.039548/0.080216 |
| P006/4 | 1 | check x1 | check x1 | tool_use/tool_use | 4987/6475 | 1144/1504 | 0.042828/0.055980 |
| P007/2 | 1 | eng x2 | eng x2 | tool_use/tool_use | 4993/6209 | 141/181 | 0.022792/0.028456 |
| P007/3 | 1 | eng x2 | eng x2 | tool_use/tool_use | 4993/6209 | 120/249 | 0.022372/0.029816 |
| P007/4 | 1 | eng x2 | eng x1 | tool_use/tool_use | 4993/6209 | 136/135 | 0.022692/0.027536 |
| P008/2 | 1 | eng x3 | check x1 | tool_use/tool_use | 4994/12575 | 178/1810 | 0.023536/0.086500 |
| P008/3 | 1 | eng x3 | check x1 | tool_use/tool_use | 4994/12575 | 198/1393 | 0.023936/0.078160 |
| P008/4 | 1 | eng x3 | check x1 | tool_use/tool_use | 4994/12575 | 172/1637 | 0.023416/0.083040 |
| P009/2 | 1 | eng x2 | eng x1 | tool_use/tool_use | 4991/6207 | 260/89 | 0.025164/0.026608 |
| P009/3 | 1 | eng x2 | check x1 | tool_use/tool_use | 4991/7299 | 152/1781 | 0.023004/0.064816 |
| P009/4 | 1 | eng x2 | eng x1 | tool_use/tool_use | 4991/6207 | 148/106 | 0.022924/0.026948 |
| P010/2 | 1 | eng x2 | check x1 | tool_use/tool_use | 4988/9846 | 250/3533 | 0.024952/0.110044 |
| P010/3 | 1 | eng x2 | check x1 | tool_use/tool_use | 4988/11535 | 137/2619 | 0.022692/0.098520 |
| P010/4 | 1 | eng x2 | check x1 | tool_use/tool_use | 4988/8746 | 208/3183 | 0.024112/0.098644 |
| P011/2 | 1 | eng x1 | check x1 | tool_use/tool_use | 4992/6241 | 95/1213 | 0.021868/0.049224 |
| P011/3 | 1 | eng x1 | check x1 | tool_use/tool_use | 4992/6241 | 96/1215 | 0.021888/0.049264 |
| P011/4 | 1 | eng x2 | check x1 | tool_use/tool_use | 4992/8989 | 140/1420 | 0.022768/0.064356 |
| P012/2 | 1 | eng x2 | check x1 | tool_use/tool_use | 4993/9475 | 130/939 | 0.022572/0.056680 |
| P012/3 | 1 | eng x2 | check x1 | tool_use/tool_use | 4993/9475 | 120/988 | 0.022372/0.057660 |
| P012/4 | 1 | eng x2 | check x1 | tool_use/tool_use | 4993/9475 | 118/957 | 0.022332/0.057040 |
| P013/2 | 1 | eng x3 | eng x2 | tool_use/tool_use | 4988/7958 | 177/137 | 0.023492/0.034572 |
| P013/3 | 1 | eng x3 | eng x2 | tool_use/tool_use | 4988/7958 | 177/136 | 0.023492/0.034552 |
| P013/4 | 1 | eng x3 | check x1 | tool_use/tool_use | 4988/7958 | 177/1820 | 0.023492/0.068232 |
| P014/2 | 1 | eng x2 | check x1 | tool_use/tool_use | 4995/10577 | 437/2358 | 0.028720/0.089468 |
| P014/3 | 1 | eng x3 | check x1 | tool_use/tool_use | 4995/17422 | 358/2953 | 0.027140/0.128748 |
| P014/4 | 1 | eng x3 | check x1 | tool_use/tool_use | 4995/17422 | 193/2404 | 0.023840/0.117768 |
| P015/2 | 1 | eng x2 | check x1 | tool_use/tool_use | 4994/10091 | 128/1998 | 0.022536/0.080324 |
| P015/3 | 1 | eng x2 | check x1 | tool_use/tool_use | 4994/10091 | 124/1202 | 0.022456/0.064404 |
| P015/4 | 1 | eng x2 | check x1 | tool_use/tool_use | 4994/10091 | 128/1702 | 0.022536/0.074404 |
| P016/2 | 1 | eng x2 | check x1 | tool_use/tool_use | 4997/8029 | 148/2134 | 0.022948/0.074796 |
| P016/3 | 1 | eng x2 | check x1 | tool_use/tool_use | 4997/8029 | 139/2037 | 0.022768/0.072856 |
| P016/4 | 1 | eng x2 | check x1 | tool_use/tool_use | 4997/8029 | 137/2354 | 0.022728/0.079196 |
| P017/2 | 1 | eng x3 | eng x2 | tool_use/tool_use | 4988/7943 | 185/99 | 0.023652/0.033752 |
| P017/3 | 1 | eng x2 | eng x2 | tool_use/tool_use | 4988/7781 | 125/157 | 0.022452/0.034264 |
| P017/4 | 1 | eng x2 | eng x2 | tool_use/tool_use | 4988/7781 | 128/124 | 0.022512/0.033604 |
| P018/2 | 1 | eng x3 | eng x2 | tool_use/tool_use | 4988/7958 | 179/144 | 0.023532/0.034712 |
| P018/3 | 1 | eng x3 | eng x2 | tool_use/tool_use | 4988/7958 | 181/131 | 0.023572/0.034452 |
| P018/4 | 1 | eng x3 | eng x1 | tool_use/tool_use | 4988/12569 | 181/197 | 0.023572/0.054216 |
| P019/2 | 1 | eng x2 | check x1 | tool_use/tool_use | 4988/12872 | 147/2826 | 0.022892/0.108008 |
| P019/3 | 1 | eng x2 | check x1 | tool_use/tool_use | 4988/12872 | 133/2568 | 0.022612/0.102848 |
| P019/4 | 1 | eng x2 | check x1 | tool_use/tool_use | 4988/12872 | 143/2921 | 0.022812/0.109908 |
| P020/2 | 1 | eng x3 | check x1 | tool_use/tool_use | 4994/12575 | 188/1194 | 0.023736/0.074180 |
| P020/3 | 1 | eng x3 | check x1 | tool_use/tool_use | 4994/12575 | 187/1148 | 0.023716/0.073260 |
| P020/4 | 1 | eng x2 | check x1 | tool_use/tool_use | 4994/11545 | 140/1105 | 0.022776/0.068280 |
| P021/2 | 1 | eng x2 | check x1 | tool_use/tool_use | 4994/13602 | 141/2180 | 0.022796/0.098008 |
| P021/3 | 1 | check x1 | eng x1 | tool_use/tool_use | 4994/6442 | 1514/87 | 0.050256/0.027508 |
| P021/4 | 1 | eng x2 | check x1 | tool_use/tool_use | 4994/13602 | 385/2128 | 0.027676/0.096968 |
| P022/3 | 2 | eng x2 | check x1 | tool_use/tool_use | 4989/7894 | 135/1473 | 0.022656/0.061036 |
| P022/4 | 2 | eng x2 | check x1 | tool_use/tool_use | 4989/14562 | 149/1061 | 0.022936/0.079468 |
| P023/2 | 2 | eng x2 | check x1 | tool_use/tool_use | 4994/10821 | 142/3118 | 0.022816/0.105644 |
| P023/3 | 2 | eng x3 | check x1 | tool_use/tool_use | 4994/17666 | 193/3987 | 0.023836/0.150404 |
| P023/4 | 2 | eng x2 | check x1 | tool_use/tool_use | 4994/10821 | 135/2121 | 0.022676/0.085704 |
| P024/2 | 2 | eng x3 | check x1 | tool_use/tool_use | 4994/14264 | 187/1311 | 0.023716/0.083276 |
| P024/3 | 2 | eng x3 | check x1 | tool_use/tool_use | 4994/14264 | 187/1299 | 0.023716/0.083036 |
| P024/4 | 2 | eng x4 | check x1 | tool_use/tool_use | 4994/15294 | 223/1535 | 0.024436/0.091876 |
| P025/2 | 2 | eng x2 | check x1 | tool_use/tool_use | 4994/7787 | 124/1070 | 0.022456/0.052548 |
| P025/3 | 2 | eng x2 | check x1 | tool_use/tool_use | 4994/7787 | 124/979 | 0.022456/0.050728 |
| P025/4 | 2 | eng x2 | check x1 | tool_use/tool_use | 4994/7787 | 124/1133 | 0.022456/0.053808 |
| P026/2 | 2 | eng x2 | check x1 | tool_use/tool_use | 4988/15661 | 177/2061 | 0.023492/0.103864 |
| P026/3 | 2 | eng x1 | check x1 | tool_use/tool_use | 4988/8787 | 128/1677 | 0.022512/0.068688 |
| P026/4 | 2 | eng x1 | check x1 | tool_use/tool_use | 4988/8787 | 192/2106 | 0.023792/0.077268 |
| P027/2 | 2 | eng x3 | check x1 | tool_use/tool_use | 4994/12575 | 169/2838 | 0.023356/0.107060 |
| P027/3 | 2 | eng x3 | eng x2 | tool_use/tool_use | 4994/12575 | 169/232 | 0.023356/0.054940 |
| P027/4 | 2 | eng x3 | eng x1 | tool_use/tool_use | 4994/12575 | 169/153 | 0.023356/0.053360 |
| P028/2 | 2 | eng x3 | check x1 | tool_use/tool_use | 4991/7961 | 174/1894 | 0.023444/0.069724 |
| P028/3 | 2 | eng x3 | check x1 | tool_use/tool_use | 4991/7961 | 174/2038 | 0.023444/0.072604 |
| P028/4 | 2 | eng x3 | check x1 | tool_use/tool_use | 4991/7961 | 174/1881 | 0.023444/0.069464 |
| P029/2 | 2 | check x1 | check x1 | tool_use/tool_use | 4986/6666 | 1506/1533 | 0.050064/0.057324 |
| P029/3 | 2 | check x1 | check x1 | tool_use/tool_use | 4986/6646 | 1873/1316 | 0.057404/0.052904 |
| P029/4 | 2 | eng x1 | check x1 | tool_use/tool_use | 4986/6720 | 1120/1809 | 0.042344/0.063060 |
| P030/2 | 2 | eng x2 | check x1 | tool_use/tool_use | 4993/11544 | 118/1164 | 0.022332/0.069456 |
| P030/3 | 2 | eng x2 | check x1 | tool_use/tool_use | 4993/11544 | 118/1249 | 0.022332/0.071156 |
| P030/4 | 2 | eng x2 | check x1 | tool_use/tool_use | 4993/11544 | 118/1073 | 0.022332/0.067636 |

## Part B. aisong (MG-607) role tool loops, RC1 stage 2 arm C

### Scope
- Opened: the 24 stage-2 folders `C:/GIT/MidiGenesis-out/rp031/stage2/c-P007` .. `c-P030`.
- Not opened: stage-1 arm C `O/04-c-P001` .. `04-c-P006`. `rp031-stage1-commands.md` line 17 defines `O` only as
  `C:/GIT/MidiGenesis-out/rp031/<run-id>/` and never names the run-id. Finding it would mean listing a folder outside
  the brief, so P001-P006 are not in this count.

### What the records hold
`result.json` holds per brief: `generation.status`, `generation.provider_calls`, `generation.max_calls` (32),
`generation.per_role_calls`, `generation.tool_loops`, `generation.tool_loop_failures` (strings "role: code"),
`generation.tool_calls_by_name`, `generation.tool_decisions` (strings, including "tool loop offered: up to N provider
call(s)" and "N tool call(s), M tool proposal(s)" per role), `generation.proposals`, `plan.status`, `plan.real_path`,
`plan.provenance.repairTurns`, `final.song_kept`, `final.committed`. `wire.jsonl` holds per request the `max_tokens`
sent, `stop_reason`, tokens and `charged_usd`. `checkpoint.jsonl` holds `failed` events with a code.
Tool results (what each song tool returned) are not stored as ok/error fields.

### Totals (24 briefs)
- Songs: 22/24 completed (`generation.status` completed, `final.song_kept` true, `final.committed` true, keep-copy
  present). 2/24 failed before the role stage: P011 and P025 (`plan.status` refused, `plan.real_path` failed, 2 sends
  each, 1 repair turn, no role calls, no keep-copy.json).
- Requests: 524 sent, 524 results, all served by claude-opus-5-5. Charged 13.206520 USD. Input 2,273,620 tokens,
  output 205,602 tokens.
- Per-role limit: "up to 4 provider call(s)" for every role loop in all 22 completed briefs (`tool_decisions`).
  Run-wide `max_calls` 32 in all 22.
- `max_tokens` per request: **400** on 491 requests (exactly the 491 role-loop calls, the sum of `per_role_calls`);
  8192 on 33 requests (plan and other single calls).
- Requests ending on `max_tokens`: **73**, all at exactly 400 output tokens, all role-loop calls. 70 of them were
  recorded as `response.tool_input` failures in `checkpoint.jsonl` (matched one to one by event order); the other 3
  were saved as answers. Every one of the 70 `response.tool_input` failures is a `max_tokens` stop. No 8192 request
  ended on `max_tokens`.
- Stop reasons, all 524: `tool_use` 360, `end_turn` 91, `max_tokens` 73.
- Role loops: 135 in the 22 briefs (6 per brief; 7 in P009, P013, P019). 105 ended with a recorded failure, 30 without:
  - `response.tool_input` 70 (tool request cut off at 400 output tokens);
  - `tool.loop_limit` 32 (the role still wanted a tool after its 4 calls);
  - `response.truncated` 3.
- Tool proposals from role loops: 0 in all 132 per-role "tool proposal(s)" lines. The applied proposals counted in
  `generation.proposals` (37 in all; 0 in P015, P019, P027) are not from role tool loops.
- Tool calls requested by roles (`tool_calls_by_name`, 22 briefs, 660 in all): song_notes 175, song_summary 135,
  song_sections 90, song_check_draft 78, song_metrics 69, song_harmony 62, song_plan 22, guide_read 16,
  arrangement_transition 11, rhythm_fill 2.
- `tool_loops_durable` is 0 in all 22.

### Per role (22 completed briefs)

| Role | Provider calls (of 88 max) | loop_limit | tool_input (max_tokens) | truncated | Loops with no failure |
|---|---|---|---|---|---|
| harmonic_analyst | 88 | 3 | 12 | 0 | 8 |
| rhythmic_analyst | 87 | 2 | 20 | 0 | 2 |
| mix_texture_reviewer | 88 | 5 | 7 | 0 | 10 |
| music_theorist | 74 | 13 | 4 | 1 | 4 |
| transition_specialist | 79 | 9 | 8 | 2 | 3 |
| independent_critic | 75 | 0 | 19 | 0 | 3 |
| **Total** | **491** | **32** | **70** | **3** | **30** |

revision_specialist and reviewer are in `role_order` but have no `per_role_calls` entry and no tool loop.

### Per brief

| Brief | Song | Sends | Role calls | Loop limit | tool_input | truncated | max_tokens stops | USD |
|---|---|---|---|---|---|---|---|---|
| P007 | completed | 24 | 23 | 2 | 3 | 0 | 3 | 0.598228 |
| P008 | completed | 24 | 23 | 1 | 3 | 0 | 3 | 0.583004 |
| P009 | completed | 25 | 23 | 3 | 4 | 0 | 4 | 0.639064 |
| P010 | completed | 25 | 23 | 3 | 2 | 0 | 2 | 0.652416 |
| P011 | plan refused | 2 | 0 | - | - | - | 0 | 0.191928 |
| P012 | completed | 23 | 22 | 0 | 4 | 0 | 4 | 0.500608 |
| P013 | completed | 24 | 23 | 2 | 5 | 0 | 5 | 0.577072 |
| P014 | completed | 23 | 22 | 1 | 3 | 1 | 4 | 0.581744 |
| P015 | completed | 22 | 20 | 0 | 6 | 0 | 6 | 0.577992 |
| P016 | completed | 24 | 23 | 2 | 3 | 0 | 3 | 0.596452 |
| P017 | completed | 23 | 21 | 2 | 4 | 0 | 4 | 0.637852 |
| P018 | completed | 25 | 23 | 3 | 1 | 0 | 1 | 0.653096 |
| P019 | completed | 23 | 21 | 1 | 4 | 0 | 4 | 0.576708 |
| P020 | completed | 23 | 22 | 1 | 3 | 0 | 3 | 0.563536 |
| P021 | completed | 24 | 23 | 1 | 3 | 0 | 3 | 0.549392 |
| P022 | completed | 24 | 23 | 1 | 2 | 1 | 3 | 0.559188 |
| P023 | completed | 24 | 23 | 0 | 2 | 0 | 2 | 0.541260 |
| P024 | completed | 25 | 24 | 1 | 2 | 1 | 3 | 0.674056 |
| P025 | plan refused | 2 | 0 | - | - | - | 0 | 0.145104 |
| P026 | completed | 24 | 23 | 3 | 2 | 0 | 2 | 0.564108 |
| P027 | completed | 20 | 19 | 0 | 6 | 0 | 6 | 0.483196 |
| P028 | completed | 24 | 22 | 1 | 4 | 0 | 4 | 0.615204 |
| P029 | completed | 24 | 23 | 3 | 2 | 0 | 2 | 0.564376 |
| P030 | completed | 22 | 22 | 1 | 2 | 0 | 2 | 0.580936 |

"Role calls" = `generation.provider_calls`. Sends = `wire.sends` (role calls plus plan and single calls).

### Plain answer
- Role tool loops fail most of the time (105 of 135) but the song still completes: every brief whose plan was accepted
  finished with a committed, kept song (22/22). The two failed briefs failed at the plan, before any role ran.
- Two separate limits bind. The largest is the 400-token output cap on role requests: 73 requests hit it, and 70 of
  them lost the tool request it was writing (`response.tool_input`). The second is the 4-call loop limit: 32 loops,
  mostly music_theorist (13) and transition_specialist (9).
- No role loop produced a tool proposal (0 in 132 lines), so in these records the role tools were used only to read and
  check the song, not to change it.

## Caveats
- Process fields only. Nothing here says whether tool use helped or hurt the music.
- Part A cannot show error counts or ok/invalid per check: tool results are not stored.
- Part B excludes stage-1 P001-P006 (run-id not named in the commands file).
