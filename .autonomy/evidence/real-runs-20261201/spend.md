# Real-provider runs 2026-12-01: Claude spend ledger

Owner approval (chat, 2026-12-01): "Qwen + capped Claude" - hard total Claude spend cap 10 USD across MG-496, MG-494, MG-375 and MG-286. Raised the same day (chat, 2026-12-01): MG-375 "Qwen + raise cap" and MG-286 "Build + Qwen + Claude" - hard TOTAL Claude spend cap 30 USD, including the 1.446825 USD already spent (second section below). Raised again (chat, 2026-12-02, MG-375): "yea run it again so it uses the tools, tell it to check its draft, offer more useful tools, compare against same effort, spend limit of another 50" - hard TOTAL cap 79.231769 USD (29.231769 spent + 50).

Price source: official Anthropic pricing, https://platform.claude.com/docs/en/about-claude/pricing (read 2026-12-01). Claude Opus 5.5: input 4, 5-minute cache write 5, cache read 0.20, output 20 USD per million tokens (Sonnet 5.5: 2 / 2.50 / 0.10 / 10; Haiku 5.5 up to 100k-token prompts: 0.10 / 0.125 / 0.01 / 0.50).

Rules: before each send the worst case = (pessimistic input estimate + 400 tokens) at the higher of the input and cache-write rates + max_tokens at the output rate (provider_smoke: 8000 input tokens reserved by hand); a send is refused when the durable total plus in-flight worst cases plus its worst case would exceed 10 USD. Charged = the reported usage at the official prices; a send without reported usage (killed in flight) is charged at its worst case. Source data: `spend.jsonl` (dispatch and result lines, written before and after every send).

| Target | Model | Request id | Status | Usage in / out / cache write / cache read | Worst case USD | Charged USD | Running total USD |
|---|---|---|---|---|---|---|---|
| MG-496/smoke | claude-opus-5-5 | req_011ChbHX8fm59whX5jmudNH1 | ok | 2729 / 458 / 0 / 0 | 0.080960 | 0.020076 | 0.020076 |
| MG-496/smoke | claude-opus-5-5 | req_011ChbHXZ7RnYktCTreyUCW1 | ok | 3258 / 394 / 0 / 0 | 0.080960 | 0.020912 | 0.040988 |
| MG-494/claude/phase1 | claude-opus-5-5 | req_011ChbHxcjB3gDw6yeFRLLDQ | ok | 2106 / 49 / 0 / 0 | 0.034075 | 0.009404 | 0.050392 |
| MG-494/claude/phase2 | claude-opus-5-5 | - | outcome unknown (process killed in flight) | - | 0.034265 | 0.034265 | 0.084657 |
| MG-494/claude/phase5 | claude-opus-5-5 | req_011ChbJ14xo22hzvvoej6rTh | ok | 3271 / 594 / 0 / 0 | 0.034265 | 0.024964 | 0.109621 |
| MG-375/claude/plan_only | claude-opus-5-5 | req_011ChbKnfM8bHEBti2Sg5jfK | ok | 904 / 886 / 0 / 0 | 0.089475 | 0.021336 | 0.130957 |
| MG-375/claude/plan_only | claude-opus-5-5 | req_011ChbKoBsAtVYsoh4JiL97R | ok | 922 / 1309 / 0 / 0 | 0.089565 | 0.029868 | 0.160825 |
| MG-375/claude/plan_only | claude-opus-5-5 | req_011ChbKosTBNQiSCPaSgEfeM | ok | 923 / 1159 / 0 / 0 | 0.089570 | 0.026872 | 0.187697 |
| MG-375/claude/plan_only | claude-opus-5-5 | req_011ChbKpTiwKFLouJuavFSCX | ok | 902 / 681 / 0 / 0 | 0.089460 | 0.017228 | 0.204925 |
| MG-375/claude/plan_only | claude-opus-5-5 | req_011ChbKptKHvYoLHTogNgzWw | ok | 926 / 1829 / 0 / 0 | 0.089620 | 0.040284 | 0.245209 |
| MG-375/claude/plan_only | claude-opus-5-5 | req_011ChbKqoKCQwoEf6A5mVuJn | ok | 902 / 788 / 0 / 0 | 0.089450 | 0.019368 | 0.264577 |
| MG-375/claude/plan_only | claude-opus-5-5 | req_011ChbKrFoeSgX56aJu5Nhtm | ok | 900 / 678 / 0 / 0 | 0.089465 | 0.017160 | 0.281737 |
| MG-375/claude/plan_only | claude-opus-5-5 | req_011ChbKrdX6mFjjH7wD1NDzk | ok | 900 / 921 / 0 / 0 | 0.089425 | 0.022020 | 0.303757 |
| MG-375/claude/plan_only | claude-opus-5-5 | req_011ChbKsAkpUwxDrEFMZPZ8U | ok | 918 / 705 / 0 / 0 | 0.089515 | 0.017772 | 0.321529 |
| MG-375/claude/plan_only | claude-opus-5-5 | req_011ChbKsb7X9A6XVgQMZ7vLG | ok | 912 / 3174 / 0 / 0 | 0.089475 | 0.067128 | 0.388657 |
| MG-375/claude/tool_use | claude-opus-5-5 | req_011ChbKvnPGrCb2pXRPTG3hW | ok | 1539 / 1338 / 0 / 0 | 0.091395 | 0.032916 | 0.421573 |
| MG-375/claude/tool_use | claude-opus-5-5 | req_011ChbKwhoiKR9XJ9wHL6qoR | ok | 1537 / 878 / 0 / 0 | 0.091380 | 0.023708 | 0.445281 |
| MG-375/claude/tool_use | claude-opus-5-5 | req_011ChbKxLEi5gMvuwcBG6EeB | ok | 1561 / 3058 / 0 / 0 | 0.091540 | 0.067404 | 0.512685 |
| MG-375/claude/tool_use | claude-opus-5-5 | req_011ChbKyu7uucRRE2ZFkAru8 | ok | 1537 / 1304 / 0 / 0 | 0.091370 | 0.032228 | 0.544913 |
| MG-375/claude/tool_use | claude-opus-5-5 | req_011ChbKziELny91s8JRmdg8S | ok | 1535 / 743 / 0 / 0 | 0.091385 | 0.021000 | 0.565913 |
| MG-375/claude/tool_use | claude-opus-5-5 | req_011ChbL1Ck6Au4eFys66kzfk | ok | 1553 / 656 / 0 / 0 | 0.091475 | 0.019332 | 0.585245 |
| MG-375/claude/tool_use | claude-opus-5-5 | req_011ChbL1gJ3J164ipFjgUj7r | ok | 1553 / 743 / 0 / 0 | 0.091475 | 0.021072 | 0.606317 |
| MG-375/claude/tool_use | claude-opus-5-5 | req_011ChbL2DpckmmWhJvyX4rWx | ok | 1535 / 736 / 0 / 0 | 0.091345 | 0.020860 | 0.627177 |
| MG-375/claude/tool_use | claude-opus-5-5 | req_011ChbL2iifcLwoTKDCXDzvS | ok | 1547 / 2464 / 0 / 0 | 0.091395 | 0.055468 | 0.682645 |
| MG-375/claude/tool_use | claude-opus-5-5 | req_011ChbL42iga2dgUnsNDmoqe | ok | 1566 / 4096 / 0 / 0 | 0.091490 | 0.088184 | 0.770829 |
| MG-375/claude/plan_only/rep2 | claude-opus-5-5 | req_011ChbL7haMa86cjV2Khz8zA | ok | 904 / 1324 / 0 / 0 | 0.089475 | 0.030096 | 0.800925 |
| MG-375/claude/plan_only/rep2 | claude-opus-5-5 | req_011ChbL8PMGkLfjvMHyDnh8g | ok | 902 / 806 / 0 / 0 | 0.089460 | 0.019728 | 0.820653 |
| MG-375/claude/plan_only/rep2 | claude-opus-5-5 | req_011ChbL8ryvXbe4gwevn8Kup | ok | 926 / 1835 / 0 / 0 | 0.089620 | 0.040404 | 0.861057 |
| MG-375/claude/plan_only/rep2 | claude-opus-5-5 | req_011ChbL9nekQKabhAzbucEiK | ok | 902 / 1248 / 0 / 0 | 0.089450 | 0.028568 | 0.889625 |
| MG-375/claude/plan_only/rep2 | claude-opus-5-5 | req_011ChbLAVRBy7CwRzT4ThtFa | ok | 900 / 640 / 0 / 0 | 0.089465 | 0.016400 | 0.906025 |
| MG-375/claude/plan_only/rep2 | claude-opus-5-5 | req_011ChbLAsM4SWF8XohWib3ZR | ok | 919 / 656 / 0 / 0 | 0.089560 | 0.016796 | 0.922821 |
| MG-375/claude/plan_only/rep2 | claude-opus-5-5 | req_011ChbLBHC1cGj95c9TNqdt2 | ok | 900 / 999 / 0 / 0 | 0.089425 | 0.023580 | 0.946401 |
| MG-375/claude/plan_only/rep2 | claude-opus-5-5 | req_011ChbLBtDvAGzezrAmWU5GR | ok | 918 / 716 / 0 / 0 | 0.089515 | 0.017992 | 0.964393 |
| MG-375/claude/plan_only/rep2 | claude-opus-5-5 | req_011ChbLCJf6zQBYqPPyYcHA1 | ok | 912 / 3225 / 0 / 0 | 0.089475 | 0.068148 | 1.032541 |
| MG-375/claude/tool_use/rep2 | claude-opus-5-5 | req_011ChbLEK5TeLsJhoPSWpE3T | ok | 1539 / 1287 / 0 / 0 | 0.091395 | 0.031896 | 1.064437 |
| MG-375/claude/tool_use/rep2 | claude-opus-5-5 | req_011ChbLF5Lz4GFbc9G7HPgdJ | ok | 1537 / 747 / 0 / 0 | 0.091380 | 0.021088 | 1.085525 |
| MG-375/claude/tool_use/rep2 | claude-opus-5-5 | req_011ChbLFbjbhGtG55o4wauuW | ok | 1561 / 1574 / 0 / 0 | 0.091540 | 0.037724 | 1.123249 |
| MG-375/claude/tool_use/rep2 | claude-opus-5-5 | req_011ChbLGSrL3UvoM7vaWdePf | ok | 1580 / 1919 / 0 / 0 | 0.091635 | 0.044700 | 1.167949 |
| MG-375/claude/tool_use/rep2 | claude-opus-5-5 | req_011ChbLHWJDfacsVURcQBzn9 | ok | 1580 / 2423 / 0 / 0 | 0.091635 | 0.054780 | 1.222729 |
| MG-375/claude/tool_use/rep2 | claude-opus-5-5 | req_011ChbLJo2ppYJ2KL7ayng4D | ok | 1537 / 1464 / 0 / 0 | 0.091370 | 0.035428 | 1.258157 |
| MG-375/claude/tool_use/rep2 | claude-opus-5-5 | req_011ChbLKkPcCkzsVeK3aqrbi | ok | 1535 / 687 / 0 / 0 | 0.091385 | 0.019880 | 1.278037 |
| MG-375/claude/tool_use/rep2 | claude-opus-5-5 | req_011ChbLLCF7mKfvPqYVA8H1c | ok | 1535 / 708 / 0 / 0 | 0.091345 | 0.020300 | 1.298337 |
| MG-375/claude/tool_use/rep2 | claude-opus-5-5 | req_011ChbLLfxjR8kUVVnSdg9nJ | ok | 1554 / 743 / 0 / 0 | 0.091440 | 0.021076 | 1.319413 |
| MG-375/claude/tool_use/rep2 | claude-opus-5-5 | req_011ChbLMB9uHKP6XrJuMtFrc | ok | 1547 / 1652 / 0 / 0 | 0.091395 | 0.039228 | 1.358641 |
| MG-375/claude/tool_use/rep2 | claude-opus-5-5 | req_011ChbLN6mWAB5UMdrUnGKuv | ok | 1566 / 4096 / 0 / 0 | 0.091490 | 0.088184 | 1.446825 |

Totals: 45 Claude requests dispatched (44 with reported usage, 1 without); tokens with reported usage: input 61190, output 58390, cache write 0, cache read 0; charged 1.446825 USD (worst cases reserved 3.885250 USD); remaining under the cap 8.553175 USD.

## Raised cap (30 USD total, then 79.231769 USD total)

Price source re-read 2026-12-01 (https://platform.claude.com/docs/en/about-claude/pricing): Claude Opus 5.5 input 4, 5-minute cache write 5, cache read 0.20, output 20 USD per million tokens - unchanged. Same rules as above with the cap at 30 USD total: the `real_validation` wire guard clamps any `--cap` to 30, checks the durable total of this file plus in-flight worst cases under a cross-process lock before every send, and each run was given a lower cumulative cap so that one target could not use the share planned for another. Request ids, usage and timing of every request are in this file and in each run's `wire.jsonl`.

| Target | Requests | HTTP 200 | Without result | Usage in / out / cache write / cache read | Worst cases USD | Charged USD | Running total USD | First .. last dispatch (UTC) |
|---|---|---|---|---|---|---|---|---|
| MG-286/claude | 334 | 334 | 0 | 1781863 / 294445 / 0 / 0 | 63.411530 | 13.016352 | 14.463177 | 2026-12-01T21:43:34.293Z .. 2026-12-01T23:45:04.490Z |
| MG-375/claude-full/plan_only | 209 | 209 | 0 | 191266 / 338752 / 0 / 0 | 18.721365 | 7.540104 | 22.003281 | 2026-12-01T21:46:28.855Z .. 2026-12-01T22:28:07.085Z |
| MG-375/claude-full/tool_use | 184 | 184 | 0 | 285042 / 304416 / 0 / 0 | 16.834420 | 7.228488 | 29.231769 | 2026-12-01T22:28:53.133Z .. 2026-12-01T23:07:58.984Z |
| MG-375/claude-effortmedium/pilot-plan_only | 7 | 7 | 0 | 6591 / 16621 / 0 / 0 | 1.202150 | 0.358784 | 29.590553 | 2026-12-02T14:55:01.345Z .. 2026-12-02T14:56:47.350Z |
| MG-375/claude-effortmedium/pilot-tool_use | 21 | 21 | 0 | 81285 / 30745 / 0 / 0 | 3.922775 | 0.940040 | 30.530593 | 2026-12-02T14:57:36.081Z .. 2026-12-02T15:01:29.563Z |
| MG-375/claude-effortmedium/full-plan_only | 144 | 144 | 0 | 136074 / 445741 / 0 / 0 | 24.739245 | 9.459116 | 39.989709 | 2026-12-02T15:02:33.560Z .. 2026-12-02T15:59:20.520Z |
| MG-375/claude-effortmedium/full-tool_use | 455 | 455 | 0 | 1990721 / 687957 / 0 / 0 | 86.172205 | 21.722024 | 61.711733 | 2026-12-02T15:59:51.244Z .. 2026-12-02T17:28:06.581Z |

Totals since the raise: 1354 Claude requests (0 without result); input 4472842, output 2118677 tokens; charged 60.264908 USD.

Cumulative after 2026-12-01 (MG-286 and MG-375 effort low): 29.231769 USD of the 30 USD cap then in force.

**Cumulative Claude spend 2026-12-01/02: 61.711733 USD of the 79.231769 USD cap (remaining 17.520036 USD).** The 2026-12-02 rows (MG-375 effort medium) ran under the clamp 79.231769 with per-run cumulative caps.
