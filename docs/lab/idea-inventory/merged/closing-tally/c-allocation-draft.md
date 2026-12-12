# Option C allocation draft (engineering review lane, 2026-12-12)

DRAFT backlog entries only: nothing here is written to `.autonomy/ledger.json` or `docs/lab/paper/ledger.json`. Allocation waits for the owner to extend the 22:07 allocate-as-backlog approval to the C features (steer.md 11.7.128). Grouping rule (Codex 11.7.127): one capability = one action family on one artifact for one actor; never by shared words alone. Membership changes are in capability-regroup.tsv. Each AC row names a planted failure and a test name; planted failures marked "planted:" are generated placeholders to be sharpened in Spec Kit specify.

Columns of c-allocation-draft.tsv: draft_id, name, actor, artifact, class, phase, ac_no, ac_action, ac_acceptance, planted_failure, test, unit_ids, source, nearest_mgs.

## Capability features (CAP)

All entries: phase Backlog (draft, owner approval pending). AC rows, planted failures, tests and unit ids are in the .tsv.

| draft id | name | actor | artifact | class | source | AC rows | nearest MGs |
|---|---|---|---|---|---|---|---|
| CAP-0001 | a/b compare screen / player: interact | musician | a/b compare screen / player | privacy-provider-consent-spend | eng | 1 | MG-1140, MG-1045, MG-269, MG-284, MG-526 |
| CAP-0002 | connect claude screen: guard | musician | connect claude screen | privacy-provider-consent-spend | eng | 2 | MG-062, MG-1076, MG-872, MG-598, MG-871 |
| CAP-0003 | connect claude screen: interact | musician | connect claude screen | privacy-provider-consent-spend | research | 1 | MG-590, MG-488, MG-485 |
| CAP-0004 | connect claude screen: persist | musician | connect claude screen | privacy-provider-consent-spend | eng | 1 | MG-590, MG-488, MG-485 |
| CAP-0005 | connect claude screen: present | musician | connect claude screen | privacy-provider-consent-spend | eng | 1 | MG-586, MG-171, MG-990 |
| CAP-0006 | connect claude screen / connection: present | musician | connect claude screen / connection | privacy-provider-consent-spend | eng | 1 | MG-062, MG-1076, MG-872, MG-598, MG-871 |
| CAP-0007 | connect claude screen / key: interact | musician | connect claude screen / key | privacy-provider-consent-spend | research | 1 | MG-590, MG-488, MG-485 |
| CAP-0008 | connect claude screen / provider: interact | musician | connect claude screen / provider | privacy-provider-consent-spend | eng | 1 | MG-590, MG-488, MG-485 |
| CAP-0009 | connect claude screen / provider: present | musician | connect claude screen / provider | privacy-provider-consent-spend | eng | 1 | MG-586, MG-171, MG-990 |
| CAP-0010 | consent dialog: persist | musician | consent dialog | privacy-provider-consent-spend | research | 1 | MG-486, MG-179, MG-576, MG-495, MG-1154 |
| CAP-0011 | consent dialog: present | musician | consent dialog | privacy-provider-consent-spend | eng | 1 | MG-677, MG-062, MG-179, MG-576, MG-590 |
| CAP-0012 | consent dialog / prompt: suggest | musician | consent dialog / prompt | privacy-provider-consent-spend | research | 1 | MG-677, MG-062, MG-179, MG-576, MG-590 |
| CAP-0013 | consent dialog / provider: interact | musician | consent dialog / provider | privacy-provider-consent-spend | eng | 1 | MG-486, MG-179, MG-576, MG-495, MG-1154 |
| CAP-0014 | experiment record / run: present | musician | experiment record / run | privacy-provider-consent-spend | research | 1 | MG-595, MG-1133, MG-1134 |
| CAP-0015 | export screen / song: create | musician | export screen / song | privacy-provider-consent-spend | eng | 1 | MG-202, MG-432 |
| CAP-0016 | note provenance / consent: persist | musician | note provenance / consent | privacy-provider-consent-spend | research | 1 | - |
| CAP-0017 | performance report / latency: persist | musician | performance report / latency | privacy-provider-consent-spend | eng | 1 | MG-329, MG-293 |
| CAP-0018 | piano roll screen: interact | musician | piano roll screen | privacy-provider-consent-spend | eng | 1 | MG-544, MG-429 |
| CAP-0019 | portable archive: create | musician | portable archive | privacy-provider-consent-spend | eng | 1 | MG-490 |
| CAP-0020 | proposal screen / history: create | musician | proposal screen / history | privacy-provider-consent-spend | eng | 1 | MG-473, MG-747, MG-688, MG-376 |
| CAP-0021 | proposal screen / review: present | musician | proposal screen / review | privacy-provider-consent-spend | eng | 1 | MG-1061, MG-1059 |
| CAP-0022 | provider call record / planner: interact | musician | provider call record / planner | privacy-provider-consent-spend | research | 1 | MG-588 |
| CAP-0023 | provider call record / structured: guard | musician | provider call record / structured | privacy-provider-consent-spend | research | 1 | MG-588 |
| CAP-0024 | revision history: present | musician | revision history | privacy-provider-consent-spend | eng | 1 | - |
| CAP-0025 | revision history / workspace: persist | musician | revision history / workspace | privacy-provider-consent-spend | eng | 1 | - |
| CAP-0026 | role task schedule / jobs: present | musician | role task schedule / jobs | privacy-provider-consent-spend | eng | 2 | MG-341, MG-468 |
| CAP-0027 | scope preview / erasure: measure | musician | scope preview / erasure | privacy-provider-consent-spend | eng | 1 | - |
| CAP-0028 | send preview: create | musician | send preview | privacy-provider-consent-spend | eng | 1 | MG-1080, MG-487, MG-453, MG-216, MG-388 |
| CAP-0029 | send preview: interact | musician | send preview | privacy-provider-consent-spend | eng | 1 | MG-1080, MG-487, MG-453, MG-216, MG-388 |
| CAP-0030 | send preview: present | musician | send preview | privacy-provider-consent-spend | eng | 2 | MG-1080, MG-487, MG-453, MG-216, MG-388 |
| CAP-0031 | session checkpoint / durability: guard | musician | session checkpoint / durability | privacy-provider-consent-spend | eng | 1 | MG-346, MG-330, MG-341 |
| CAP-0032 | spend ledger / ai: interact | musician | spend ledger / ai | privacy-provider-consent-spend | research | 1 | MG-463, MG-1128, MG-1134, MG-468, MG-509 |
| CAP-0033 | spend ledger / budget: create | musician | spend ledger / budget | privacy-provider-consent-spend | research | 1 | MG-463, MG-1128, MG-1134, MG-468, MG-509 |
| CAP-0034 | spend ledger / budget: present | musician | spend ledger / budget | privacy-provider-consent-spend | research | 1 | MG-463, MG-1128, MG-1134, MG-468, MG-509 |
| CAP-0035 | start screen: present | musician | start screen | privacy-provider-consent-spend | eng | 1 | MG-181 |
| CAP-0036 | start screen: suggest | musician | start screen | privacy-provider-consent-spend | eng | 1 | MG-181 |
| CAP-0037 | start screen / composer: present | musician | start screen / composer | privacy-provider-consent-spend | eng | 1 | MG-181 |
| CAP-0038 | start screen / composition: present | musician | start screen / composition | privacy-provider-consent-spend | eng | 1 | MG-181 |
| CAP-0039 | studio screen: guard | musician | studio screen | privacy-provider-consent-spend | eng | 1 | MG-550, MG-404 |
| CAP-0040 | studio screen: persist | musician | studio screen | privacy-provider-consent-spend | eng | 1 | MG-587, MG-471 |
| CAP-0041 | studio screen: present | musician | studio screen | privacy-provider-consent-spend | eng | 3 | MG-587, MG-471 |
| CAP-0042 | studio screen / retry: suggest | musician | studio screen / retry | privacy-provider-consent-spend | research | 1 | MG-590, MG-696, MG-450, MG-588 |
| CAP-0043 | take history: present | musician | take history | privacy-provider-consent-spend | eng | 1 | MG-341, MG-595 |
| CAP-0044 | adherence report / aisong: price | operator | adherence report / aisong | privacy-provider-consent-spend | research | 1 | - |
| CAP-0045 | connect claude screen: create | operator | connect claude screen | privacy-provider-consent-spend | research | 1 | MG-255 |
| CAP-0046 | connect claude screen / provider: persist | operator | connect claude screen / provider | privacy-provider-consent-spend | research | 1 | MG-255 |
| CAP-0047 | connect claude screen / studio: create | operator | connect claude screen / studio | privacy-provider-consent-spend | research | 1 | MG-255 |
| CAP-0048 | consent dialog: guard | operator | consent dialog | privacy-provider-consent-spend | research | 1 | - |
| CAP-0049 | egress check / secret: run | operator | egress check / secret | privacy-provider-consent-spend | research | 2 | - |
| CAP-0050 | experiment record / a2: persist | operator | experiment record / a2 | privacy-provider-consent-spend | research | 1 | MG-813 |
| CAP-0051 | experiment record / campaign: run | operator | experiment record / campaign | privacy-provider-consent-spend | research | 1 | MG-1140, MG-404 |
| CAP-0052 | experiment record / outage: interact | operator | experiment record / outage | privacy-provider-consent-spend | research | 1 | MG-341, MG-657, MG-1155, MG-1133, MG-101 |
| CAP-0053 | experiment record / run: persist | operator | experiment record / run | privacy-provider-consent-spend | research | 1 | MG-071, MG-180, MG-833, MG-588, MG-1133 |
| CAP-0054 | experiment record / scan: measure | operator | experiment record / scan | privacy-provider-consent-spend | research | 1 | MG-071, MG-180, MG-833, MG-588, MG-1133 |
| CAP-0055 | experiment report: present | operator | experiment report | privacy-provider-consent-spend | eng | 1 | MG-011 |
| CAP-0056 | form analysis / performance: meet | operator | form analysis / performance | privacy-provider-consent-spend | eng | 1 | MG-551, MG-316 |
| CAP-0057 | harmony analysis report / key: create | operator | harmony analysis report / key | privacy-provider-consent-spend | research | 1 | - |
| CAP-0058 | provider call record: persist | operator | provider call record | privacy-provider-consent-spend | research | 1 | MG-490, MG-1179, MG-487 |
| CAP-0059 | provider call record / audit: create | operator | provider call record / audit | privacy-provider-consent-spend | eng | 1 | MG-490, MG-1179, MG-487 |
| CAP-0060 | provider call record / config: persist | operator | provider call record / config | privacy-provider-consent-spend | research | 1 | MG-490, MG-1179, MG-487 |
| CAP-0061 | provider call record / timing: persist | operator | provider call record / timing | privacy-provider-consent-spend | research | 1 | MG-490, MG-1179, MG-487 |
| CAP-0062 | provider call record / wire: create | operator | provider call record / wire | privacy-provider-consent-spend | research | 1 | MG-490, MG-1179, MG-487 |
| CAP-0063 | provider call record / wire: persist | operator | provider call record / wire | privacy-provider-consent-spend | research | 1 | MG-490, MG-1179, MG-487 |
| CAP-0064 | send preview / payload: measure | operator | send preview / payload | privacy-provider-consent-spend | research | 1 | - |
| CAP-0065 | spend ledger: interact | operator | spend ledger | privacy-provider-consent-spend | research | 3 | - |
| CAP-0066 | spend ledger / and: interact | operator | spend ledger / and | privacy-provider-consent-spend | research | 1 | MG-677 |
| CAP-0067 | spend ledger / booking: persist | operator | spend ledger / booking | privacy-provider-consent-spend | research | 1 | - |
| CAP-0068 | spend ledger / budget: present | operator | spend ledger / budget | privacy-provider-consent-spend | eng | 1 | - |
| CAP-0069 | spend ledger / cost: persist | operator | spend ledger / cost | privacy-provider-consent-spend | research | 3 | - |
| CAP-0070 | spend ledger / cost: present | operator | spend ledger / cost | privacy-provider-consent-spend | joint | 2 | MG-677 |
| CAP-0071 | spend ledger / key: persist | operator | spend ledger / key | privacy-provider-consent-spend | research | 1 | - |
| CAP-0072 | spend ledger / ledgers: run | operator | spend ledger / ledgers | privacy-provider-consent-spend | research | 1 | MG-677 |
| CAP-0073 | spend ledger / paid: guard | operator | spend ledger / paid | privacy-provider-consent-spend | research | 2 | - |
| CAP-0074 | spend ledger / snapshot: present | operator | spend ledger / snapshot | privacy-provider-consent-spend | research | 1 | - |
| CAP-0075 | track locks / block: create | operator | track locks / block | privacy-provider-consent-spend | research | 1 | - |
| CAP-0076 | user documentation / readme: guard | operator | user documentation / readme | privacy-provider-consent-spend | eng | 1 | MG-637, MG-342, MG-609 |
| CAP-0077 | connect claude screen / planner: create | researcher | connect claude screen / planner | privacy-provider-consent-spend | research | 1 | - |
| CAP-0078 | egress check: persist | researcher | egress check | privacy-provider-consent-spend | research | 1 | - |
| CAP-0079 | experiment report / arm: create | researcher | experiment report / arm | privacy-provider-consent-spend | research | 1 | MG-287, MG-646, MG-434, MG-295, MG-440 |
| CAP-0080 | metric details / arm: guard | researcher | metric details / arm | privacy-provider-consent-spend | research | 1 | MG-402, MG-1076, MG-012, MG-818, MG-203 |
| CAP-0081 | provider call record / tool: present | researcher | provider call record / tool | privacy-provider-consent-spend | eng | 1 | - |
| CAP-0082 | adherence report / aisong: price | system | adherence report / aisong | privacy-provider-consent-spend | research | 1 | MG-488, MG-660, MG-1080 |
| CAP-0083 | connect claude screen / local: guard | system | connect claude screen / local | privacy-provider-consent-spend | research | 2 | - |
| CAP-0084 | connect claude screen / outbound: measure | system | connect claude screen / outbound | privacy-provider-consent-spend | research | 1 | - |
| CAP-0085 | connect claude screen / provider: create | system | connect claude screen / provider | privacy-provider-consent-spend | research | 1 | MG-106, MG-590 |
| CAP-0086 | connect claude screen / provider: measure | system | connect claude screen / provider | privacy-provider-consent-spend | research | 2 | - |
| CAP-0087 | connect claude screen / provider: present | system | connect claude screen / provider | privacy-provider-consent-spend | eng | 1 | - |
| CAP-0088 | critique findings / critic: persist | system | critique findings / critic | privacy-provider-consent-spend | eng | 1 | - |
| CAP-0089 | egress check: persist | system | egress check | privacy-provider-consent-spend | research | 1 | - |
| CAP-0090 | egress check / network: interact | system | egress check / network | privacy-provider-consent-spend | research | 1 | - |
| CAP-0091 | egress check / outbound: interact | system | egress check / outbound | privacy-provider-consent-spend | research | 1 | - |
| CAP-0092 | egress check / packet: persist | system | egress check / packet | privacy-provider-consent-spend | research | 1 | - |
| CAP-0093 | egress check / provider: force | system | egress check / provider | privacy-provider-consent-spend | research | 1 | - |
| CAP-0094 | egress check / provider: guard | system | egress check / provider | privacy-provider-consent-spend | research | 1 | - |
| CAP-0095 | egress check / transport: guard | system | egress check / transport | privacy-provider-consent-spend | research | 1 | - |
| CAP-0096 | experiment record / attempt: measure | system | experiment record / attempt | privacy-provider-consent-spend | research | 1 | MG-462, MG-1155, MG-1128 |
| CAP-0097 | experiment record / cells: persist | system | experiment record / cells | privacy-provider-consent-spend | research | 2 | MG-1079 |
| CAP-0098 | experiment record / cells: present | system | experiment record / cells | privacy-provider-consent-spend | research | 1 | MG-1109, MG-589, MG-956 |
| CAP-0099 | experiment record / driver: interact | system | experiment record / driver | privacy-provider-consent-spend | research | 1 | MG-462, MG-1155, MG-1128 |
| CAP-0100 | experiment record / dry: present | system | experiment record / dry | privacy-provider-consent-spend | research | 1 | MG-462, MG-1155, MG-1128 |
| CAP-0101 | experiment record / run: present | system | experiment record / run | privacy-provider-consent-spend | research | 1 | MG-1109, MG-589, MG-956 |
| CAP-0102 | lab check report / tool: guard | system | lab check report / tool | privacy-provider-consent-spend | research | 1 | - |
| CAP-0103 | plan fields / llm: create | system | plan fields / llm | privacy-provider-consent-spend | research | 1 | - |
| CAP-0104 | plan fields / local: create | system | plan fields / local | privacy-provider-consent-spend | research | 1 | - |
| CAP-0105 | plan fields / local: guard | system | plan fields / local | privacy-provider-consent-spend | research | 3 | - |
| CAP-0106 | proposal screen / soundfont: persist | system | proposal screen / soundfont | privacy-provider-consent-spend | eng | 1 | - |
| CAP-0107 | provider call record: guard | system | provider call record | privacy-provider-consent-spend | eng | 1 | MG-1147, MG-642, MG-176, MG-1128, MG-590 |
| CAP-0108 | provider call record: measure | system | provider call record | privacy-provider-consent-spend | research | 1 | MG-139, MG-660, MG-341 |
| CAP-0109 | provider call record: persist | system | provider call record | privacy-provider-consent-spend | joint | 3 | MG-106 |
| CAP-0110 | provider call record: present | system | provider call record | privacy-provider-consent-spend | research | 1 | MG-139, MG-660, MG-341 |
| CAP-0111 | provider call record / audit: persist | system | provider call record / audit | privacy-provider-consent-spend | eng | 1 | MG-1147, MG-642, MG-176, MG-1128, MG-590 |
| CAP-0112 | provider call record / max: interact | system | provider call record / max | privacy-provider-consent-spend | eng | 1 | MG-484, MG-590 |
| CAP-0113 | provider call record / plan: guard | system | provider call record / plan | privacy-provider-consent-spend | research | 2 | MG-139, MG-660, MG-341 |
| CAP-0114 | provider call record / request: create | system | provider call record / request | privacy-provider-consent-spend | research | 2 | MG-106 |
| CAP-0115 | provider call record / request: interact | system | provider call record / request | privacy-provider-consent-spend | research | 1 | MG-484, MG-590 |
| CAP-0116 | provider call record / request: persist | system | provider call record / request | privacy-provider-consent-spend | research | 1 | MG-106 |
| CAP-0117 | provider call record / resend: guard | system | provider call record / resend | privacy-provider-consent-spend | research | 1 | MG-139, MG-660, MG-341 |
| CAP-0118 | provider call record / resend: persist | system | provider call record / resend | privacy-provider-consent-spend | research | 1 | MG-484, MG-590 |
| CAP-0119 | provider call record / serialized: persist | system | provider call record / serialized | privacy-provider-consent-spend | research | 1 | MG-139, MG-660, MG-341 |
| CAP-0120 | provider call record / session: measure | system | provider call record / session | privacy-provider-consent-spend | eng | 1 | MG-106 |
| CAP-0121 | replay report / comparison: guard | system | replay report / comparison | privacy-provider-consent-spend | research | 1 | - |
| CAP-0122 | role task schedule / song: guard | system | role task schedule / song | privacy-provider-consent-spend | research | 1 | - |
| CAP-0123 | role task schedule / turn: present | system | role task schedule / turn | privacy-provider-consent-spend | research | 1 | - |
| CAP-0124 | send preview / payload: guard | system | send preview / payload | privacy-provider-consent-spend | research | 1 | MG-558, MG-509 |
| CAP-0125 | send preview / provider: guard | system | send preview / provider | privacy-provider-consent-spend | research | 1 | MG-558, MG-509 |
| CAP-0126 | send preview / redacted: guard | system | send preview / redacted | privacy-provider-consent-spend | eng | 1 | MG-558, MG-509 |
| CAP-0127 | send preview / request: measure | system | send preview / request | privacy-provider-consent-spend | research | 1 | MG-558, MG-509 |
| CAP-0128 | session checkpoint / run: persist | system | session checkpoint / run | privacy-provider-consent-spend | research | 2 | - |
| CAP-0129 | spend ledger: persist | system | spend ledger | privacy-provider-consent-spend | eng | 1 | - |
| CAP-0130 | spend ledger / budget: present | system | spend ledger / budget | privacy-provider-consent-spend | research | 1 | - |
| CAP-0131 | spend ledger / cost: measure | system | spend ledger / cost | privacy-provider-consent-spend | research | 1 | - |
| CAP-0132 | spend ledger / edit: guard | system | spend ledger / edit | privacy-provider-consent-spend | research | 1 | - |
| CAP-0133 | spend ledger / per: create | system | spend ledger / per | privacy-provider-consent-spend | research | 1 | - |
| CAP-0134 | spend ledger / preflight: tighten | system | spend ledger / preflight | privacy-provider-consent-spend | research | 1 | - |
| CAP-0135 | spend ledger / reservation: guard | system | spend ledger / reservation | privacy-provider-consent-spend | research | 1 | - |
| CAP-0136 | spend ledger / role: create | system | spend ledger / role | privacy-provider-consent-spend | research | 1 | - |
| CAP-0137 | spend ledger / role: guard | system | spend ledger / role | privacy-provider-consent-spend | research | 1 | - |
| CAP-0138 | spend ledger / usage: present | system | spend ledger / usage | privacy-provider-consent-spend | research | 1 | - |
| CAP-0139 | studio screen / product: interact | system | studio screen / product | privacy-provider-consent-spend | research | 2 | - |
| CAP-0140 | a/b compare screen: measure | musician | a/b compare screen | product | eng | 1 | MG-749, MG-284, MG-629, MG-640, MG-625 |
| CAP-0141 | a/b compare screen: present | musician | a/b compare screen | product | eng | 1 | MG-749, MG-284, MG-629, MG-640, MG-625 |
| CAP-0142 | a/b compare screen / comparison: measure | musician | a/b compare screen / comparison | product | eng | 1 | MG-1072, MG-1060, MG-1088, MG-207, MG-220 |
| CAP-0143 | a/b compare screen / player: create | musician | a/b compare screen / player | product | eng | 1 | MG-1140, MG-092 |
| CAP-0144 | a/b compare screen / player: interact | musician | a/b compare screen / player | product | eng | 3 | MG-1140, MG-1045, MG-269, MG-284, MG-526 |
| CAP-0145 | a/b compare screen / player: persist | musician | a/b compare screen / player | product | eng | 1 | MG-1072, MG-1060, MG-1088, MG-207, MG-220 |
| CAP-0146 | a/b compare screen / player: present | musician | a/b compare screen / player | product | eng | 1 | MG-1140, MG-092 |
| CAP-0147 | a/b compare screen / trajectory: measure | musician | a/b compare screen / trajectory | product | eng | 1 | MG-1072, MG-1060, MG-1088, MG-207, MG-220 |
| CAP-0148 | accessibility tree: present | musician | accessibility tree | product | eng | 2 | MG-537, MG-371, MG-534, MG-465 |
| CAP-0149 | accessibility tree / command: present | musician | accessibility tree / command | product | eng | 2 | MG-537, MG-371, MG-534, MG-465 |
| CAP-0150 | accessibility tree / shortcut: persist | musician | accessibility tree / shortcut | product | eng | 1 | MG-465, MG-537, MG-302, MG-437, MG-354 |
| CAP-0151 | action search: present | musician | action search | product | eng | 1 | - |
| CAP-0152 | adherence report: present | musician | adherence report | product | eng | 3 | MG-215, MG-659, MG-483, MG-662, MG-653 |
| CAP-0153 | adherence report / aisong: create | musician | adherence report / aisong | product | research | 1 | MG-817, MG-674, MG-084, MG-064, MG-885 |
| CAP-0154 | adherence report / brief: measure | musician | adherence report / brief | product | research | 1 | MG-211, MG-559, MG-027, MG-084, MG-716 |
| CAP-0155 | adherence report / brief: persist | musician | adherence report / brief | product | research | 1 | MG-817, MG-674, MG-084, MG-064, MG-885 |
| CAP-0156 | adherence report / brief: present | musician | adherence report / brief | product | research | 3 | MG-253, MG-394, MG-224, MG-735, MG-249 |
| CAP-0157 | adherence report / genre: interact | musician | adherence report / genre | product | eng | 1 | MG-817, MG-674, MG-084, MG-064, MG-885 |
| CAP-0158 | adherence report / genre: persist | musician | adherence report / genre | product | research | 1 | MG-817, MG-674, MG-084, MG-064, MG-885 |
| CAP-0159 | adherence report / mgl: create | musician | adherence report / mgl | product | research | 1 | MG-253, MG-394, MG-224, MG-735, MG-249 |
| CAP-0160 | adherence report / recipe: create | musician | adherence report / recipe | product | research | 1 | MG-211, MG-559, MG-027, MG-084, MG-716 |
| CAP-0161 | adherence report / recipe: present | musician | adherence report / recipe | product | research | 1 | MG-211, MG-559, MG-027, MG-084, MG-716 |
| CAP-0162 | album screen: create | musician | album screen | product | joint | 4 | MG-695, MG-768, MG-049, MG-703, MG-792 |
| CAP-0163 | album screen: present | musician | album screen | product | eng | 1 | MG-053, MG-695, MG-792, MG-746, MG-630 |
| CAP-0164 | album screen: suggest | musician | album screen | product | eng | 1 | MG-765, MG-630, MG-1161 |
| CAP-0165 | album screen / check: guard | musician | album screen / check | product | research | 1 | MG-695, MG-768, MG-049, MG-703, MG-792 |
| CAP-0166 | album screen / links: create | musician | album screen / links | product | research | 1 | MG-695, MG-768, MG-049, MG-703, MG-792 |
| CAP-0167 | album screen / links: present | musician | album screen / links | product | research | 1 | MG-053, MG-695, MG-792, MG-746, MG-630 |
| CAP-0168 | album screen / motif: measure | musician | album screen / motif | product | eng | 1 | MG-063, MG-106, MG-712, MG-759, MG-768 |
| CAP-0169 | album screen / order: suggest | musician | album screen / order | product | eng | 1 | MG-765, MG-630, MG-1161 |
| CAP-0170 | album screen / studio: create | musician | album screen / studio | product | research | 1 | MG-695, MG-768, MG-049, MG-703, MG-792 |
| CAP-0171 | candidate chooser: create | musician | candidate chooser | product | eng | 3 | MG-503, MG-039, MG-042, MG-227, MG-080 |
| CAP-0172 | candidate chooser: interact | musician | candidate chooser | product | eng | 3 | MG-440, MG-500, MG-114, MG-1073, MG-093 |
| CAP-0173 | candidate chooser: persist | musician | candidate chooser | product | eng | 4 | MG-503, MG-039, MG-042, MG-227, MG-080 |
| CAP-0174 | candidate chooser: present | musician | candidate chooser | product | eng | 4 | MG-240, MG-113, MG-1059, MG-497, MG-368 |
| CAP-0175 | candidate chooser: reorder | musician | candidate chooser | product | eng | 1 | MG-506, MG-1090, MG-1069 |
| CAP-0176 | candidate chooser / alternatives: create | musician | candidate chooser / alternatives | product | eng | 1 | MG-503, MG-039, MG-042, MG-227, MG-080 |
| CAP-0177 | candidate chooser / best: persist | musician | candidate chooser / best | product | research | 1 | MG-503, MG-039, MG-042, MG-227, MG-080 |
| CAP-0178 | candidate chooser / generate: measure | musician | candidate chooser / generate | product | research | 1 | MG-1149, MG-509, MG-234, MG-159, MG-815 |
| CAP-0179 | candidate chooser / inbox: guard | musician | candidate chooser / inbox | product | eng | 1 | MG-506, MG-1090, MG-1069 |
| CAP-0180 | candidate chooser / inbox: interact | musician | candidate chooser / inbox | product | eng | 1 | MG-088, MG-474, MG-646, MG-746, MG-274 |
| CAP-0181 | candidate chooser / inbox: present | musician | candidate chooser / inbox | product | eng | 1 | MG-240, MG-113, MG-1059, MG-497, MG-368 |
| CAP-0182 | candidate chooser / ranking: present | musician | candidate chooser / ranking | product | research | 1 | MG-440, MG-500, MG-114, MG-1073, MG-093 |
| CAP-0183 | candidate chooser / restyled: restyle | musician | candidate chooser / restyled | product | research | 1 | MG-506, MG-1090, MG-1069 |
| CAP-0184 | candidate chooser / song: create | musician | candidate chooser / song | product | research | 1 | MG-503, MG-039, MG-042, MG-227, MG-080 |
| CAP-0185 | candidate chooser / variant: present | musician | candidate chooser / variant | product | eng | 1 | MG-088, MG-474, MG-646, MG-746, MG-274 |
| CAP-0186 | candidate chooser / variation: persist | musician | candidate chooser / variation | product | eng | 1 | MG-506, MG-1090, MG-1069 |
| CAP-0187 | cli command output / diagnose: present | musician | cli command output / diagnose | product | eng | 2 | MG-543, MG-440, MG-374, MG-619 |
| CAP-0188 | cli command output / midigenesis: create | musician | cli command output / midigenesis | product | research | 1 | MG-890, MG-654, MG-035, MG-228, MG-209 |
| CAP-0189 | cli command output / option: create | musician | cli command output / option | product | research | 1 | MG-890, MG-654, MG-035, MG-228, MG-209 |
| CAP-0190 | cli command output / song: present | musician | cli command output / song | product | eng | 2 | MG-716, MG-668, MG-1054, MG-799, MG-084 |
| CAP-0191 | cli command output / ws: present | musician | cli command output / ws | product | eng | 2 | MG-543, MG-440, MG-374, MG-619 |
| CAP-0192 | control response report: present | musician | control response report | product | eng | 2 | MG-819, MG-1111, MG-648, MG-716, MG-003 |
| CAP-0193 | control response report / descriptions: present | musician | control response report / descriptions | product | research | 1 | MG-216, MG-114, MG-784, MG-441, MG-629 |
| CAP-0194 | control response report / engine: create | musician | control response report / engine | product | research | 2 | MG-819, MG-1111, MG-648, MG-716, MG-003 |
| CAP-0195 | critique findings: present | musician | critique findings | product | eng | 2 | MG-723, MG-725, MG-742, MG-444, MG-216 |
| CAP-0196 | critique findings: run | musician | critique findings | product | research | 1 | MG-682, MG-763, MG-725, MG-261, MG-747 |
| CAP-0197 | critique findings / finding: interact | musician | critique findings / finding | product | eng | 1 | MG-723, MG-457, MG-744, MG-067, MG-219 |
| CAP-0198 | critique findings / finding: localise | musician | critique findings / finding | product | eng | 1 | MG-723, MG-725, MG-742, MG-444, MG-216 |
| CAP-0199 | critique findings / round: present | musician | critique findings / round | product | eng | 3 | MG-723, MG-725, MG-742, MG-444, MG-216 |
| CAP-0200 | daw roundtrip report / export: present | musician | daw roundtrip report / export | product | research | 1 | MG-104, MG-295, MG-1090, MG-1156, MG-142 |
| CAP-0201 | daw roundtrip report / import: resolve | musician | daw roundtrip report / import | product | research | 1 | MG-104, MG-295, MG-1090, MG-1156, MG-142 |
| CAP-0202 | daw roundtrip report / project: create | musician | daw roundtrip report / project | product | research | 2 | MG-1038, MG-665, MG-1158, MG-129, MG-498 |
| CAP-0203 | experiment record / batch: measure | musician | experiment record / batch | product | eng | 1 | MG-092, MG-1134, MG-503 |
| CAP-0204 | experiment record / issue: attach | musician | experiment record / issue | product | eng | 1 | MG-523, MG-098, MG-294, MG-128, MG-295 |
| CAP-0205 | experiment record / mutation: create | musician | experiment record / mutation | product | research | 1 | MG-523, MG-098, MG-294, MG-128, MG-295 |
| CAP-0206 | experiment record / run: present | musician | experiment record / run | product | research | 1 | MG-092, MG-1134, MG-503 |
| CAP-0207 | experiment report / comparison: measure | musician | experiment report / comparison | product | eng | 2 | MG-756, MG-905, MG-714, MG-721, MG-455 |
| CAP-0208 | experiment report / comparison: present | musician | experiment report / comparison | product | eng | 2 | MG-733, MG-774, MG-599, MG-1136, MG-258 |
| CAP-0209 | experiment report / listening: attach | musician | experiment report / listening | product | eng | 1 | MG-756, MG-905, MG-714, MG-721, MG-455 |
| CAP-0210 | experiment report / listening: measure | musician | experiment report / listening | product | eng | 1 | MG-756, MG-905, MG-714, MG-721, MG-455 |
| CAP-0211 | export screen: interact | musician | export screen | product | eng | 1 | MG-766 |
| CAP-0212 | export screen: present | musician | export screen | product | eng | 2 | MG-830, MG-027, MG-517, MG-514, MG-1041 |
| CAP-0213 | export screen: run | musician | export screen | product | research | 1 | MG-830, MG-439 |
| CAP-0214 | export screen: update | musician | export screen | product | eng | 1 | MG-830, MG-027, MG-517, MG-514, MG-1041 |
| CAP-0215 | export screen / exported: guard | musician | export screen / exported | product | research | 1 | MG-637, MG-691, MG-648 |
| CAP-0216 | export screen / exported: persist | musician | export screen / exported | product | research | 1 | MG-830, MG-439 |
| CAP-0217 | export screen / exported: present | musician | export screen / exported | product | research | 1 | MG-102, MG-101, MG-670 |
| CAP-0218 | export screen / format: create | musician | export screen / format | product | research | 1 | MG-1157, MG-648, MG-346 |
| CAP-0219 | export screen / guided: create | musician | export screen / guided | product | eng | 1 | MG-648, MG-620, MG-103, MG-1041, MG-351 |
| CAP-0220 | export screen / lilypond: create | musician | export screen / lilypond | product | research | 1 | MG-1157, MG-648, MG-346 |
| CAP-0221 | export screen / midi: create | musician | export screen / midi | product | research | 1 | MG-637, MG-691, MG-648 |
| CAP-0222 | export screen / pre: interact | musician | export screen / pre | product | eng | 1 | MG-830, MG-439 |
| CAP-0223 | export screen / re: reconstruct | musician | export screen / re | product | research | 1 | MG-830, MG-439 |
| CAP-0224 | export screen / score: create | musician | export screen / score | product | eng | 3 | MG-637, MG-691, MG-648 |
| CAP-0225 | export screen / smf: create | musician | export screen / smf | product | research | 1 | MG-102, MG-101, MG-670 |
| CAP-0226 | export screen / smf: persist | musician | export screen / smf | product | research | 1 | MG-766 |
| CAP-0227 | export screen / song: create | musician | export screen / song | product | eng | 2 | MG-766 |
| CAP-0228 | export screen / song: interact | musician | export screen / song | product | eng | 1 | MG-766 |
| CAP-0229 | export screen / song: measure | musician | export screen / song | product | eng | 1 | MG-102, MG-101, MG-670 |
| CAP-0230 | export screen / song: persist | musician | export screen / song | product | eng | 2 | MG-648, MG-620, MG-103, MG-1041, MG-351 |
| CAP-0231 | export screen / song: present | musician | export screen / song | product | eng | 1 | MG-637, MG-691, MG-648 |
| CAP-0232 | export screen / song: round | musician | export screen / song | product | eng | 1 | MG-830, MG-439 |
| CAP-0233 | export screen / studio: create | musician | export screen / studio | product | research | 1 | MG-766 |
| CAP-0234 | export_report.json: interact | musician | export_report.json | product | research | 1 | MG-447, MG-014, MG-637 |
| CAP-0235 | export_report.json: persist | musician | export_report.json | product | joint | 2 | MG-012, MG-014 |
| CAP-0236 | export_report.json: present | musician | export_report.json | product | joint | 5 | MG-447, MG-014, MG-637 |
| CAP-0237 | export_report.json / confirmation: recheck | musician | export_report.json / confirmation | product | eng | 1 | MG-012, MG-014 |
| CAP-0238 | export_report.json / manifest: measure | musician | export_report.json / manifest | product | eng | 1 | MG-012, MG-014 |
| CAP-0239 | export_report.json / musicxml: guard | musician | export_report.json / musicxml | product | research | 1 | MG-012, MG-014 |
| CAP-0240 | form analysis / melody: suggest | musician | form analysis / melody | product | eng | 1 | MG-889, MG-798, MG-255, MG-307, MG-267 |
| CAP-0241 | form analysis / mgl: persist | musician | form analysis / mgl | product | research | 1 | MG-889, MG-798, MG-255, MG-307, MG-267 |
| CAP-0242 | form analysis / mgl: re | musician | form analysis / mgl | product | research | 1 | MG-894, MG-653, MG-680, MG-768, MG-746 |
| CAP-0243 | form analysis / platform: present | musician | form analysis / platform | product | eng | 1 | MG-889, MG-798, MG-255, MG-307, MG-267 |
| CAP-0244 | form analysis / realised: measure | musician | form analysis / realised | product | eng | 1 | MG-889, MG-798, MG-255, MG-307, MG-267 |
| CAP-0245 | form analysis / repetition: control | musician | form analysis / repetition | product | research | 1 | MG-746, MG-266, MG-152, MG-396, MG-716 |
| CAP-0246 | form analysis / repetition: present | musician | form analysis / repetition | product | eng | 1 | MG-920, MG-783, MG-191, MG-154, MG-623 |
| CAP-0247 | form analysis / score: present | musician | form analysis / score | product | eng | 2 | MG-920, MG-783, MG-191, MG-154, MG-623 |
| CAP-0248 | form analysis / section: create | musician | form analysis / section | product | research | 2 | MG-894, MG-653, MG-680, MG-768, MG-746 |
| CAP-0249 | form analysis / section: present | musician | form analysis / section | product | eng | 2 | MG-894, MG-653, MG-680, MG-768, MG-746 |
| CAP-0250 | form analysis / sonata: create | musician | form analysis / sonata | product | research | 1 | MG-746, MG-266, MG-152, MG-396, MG-716 |
| CAP-0251 | form analysis / transformation: present | musician | form analysis / transformation | product | eng | 1 | MG-920, MG-783, MG-191, MG-154, MG-623 |
| CAP-0252 | generator output: create | musician | generator output | product | eng | 1 | MG-220, MG-217, MG-834, MG-830, MG-815 |
| CAP-0253 | generator output: present | musician | generator output | product | eng | 3 | MG-499, MG-210, MG-028, MG-076 |
| CAP-0254 | generator output / band: measure | musician | generator output / band | product | research | 1 | MG-499, MG-210, MG-028, MG-076 |
| CAP-0255 | generator output / bass: create | musician | generator output / bass | product | eng | 1 | MG-154, MG-439, MG-845 |
| CAP-0256 | generator output / drum: create | musician | generator output / drum | product | joint | 2 | MG-220, MG-217, MG-834, MG-830, MG-815 |
| CAP-0257 | generator output / engine: present | musician | generator output / engine | product | joint | 2 | MG-030, MG-498, MG-1062, MG-630, MG-1057 |
| CAP-0258 | generator output / expression: create | musician | generator output / expression | product | research | 1 | MG-031, MG-084, MG-029 |
| CAP-0259 | generator output / generate: create | musician | generator output / generate | product | research | 2 | MG-634, MG-033, MG-283 |
| CAP-0260 | generator output / generated: create | musician | generator output / generated | product | research | 1 | MG-634, MG-033, MG-283 |
| CAP-0261 | generator output / lead: create | musician | generator output / lead | product | research | 3 | MG-220, MG-217, MG-834, MG-830, MG-815 |
| CAP-0262 | generator output / live: create | musician | generator output / live | product | research | 1 | MG-634, MG-033, MG-283 |
| CAP-0263 | generator output / melody: interact | musician | generator output / melody | product | research | 1 | MG-030, MG-498, MG-1062, MG-630, MG-1057 |
| CAP-0264 | generator output / melody: restyle | musician | generator output / melody | product | eng | 1 | MG-499, MG-210, MG-028, MG-076 |
| CAP-0265 | generator output / plan: interact | musician | generator output / plan | product | research | 1 | MG-031, MG-084, MG-029 |
| CAP-0266 | generator output / style: create | musician | generator output / style | product | research | 1 | MG-031, MG-084, MG-029 |
| CAP-0267 | generator output / track: create | musician | generator output / track | product | eng | 2 | MG-634, MG-033, MG-283 |
| CAP-0268 | harmony analysis report: present | musician | harmony analysis report | product | eng | 1 | MG-620, MG-742, MG-208, MG-437, MG-260 |
| CAP-0269 | harmony analysis report / chord: create | musician | harmony analysis report / chord | product | research | 1 | MG-065, MG-635, MG-757, MG-1049, MG-078 |
| CAP-0270 | harmony analysis report / clash: measure | musician | harmony analysis report / clash | product | eng | 1 | MG-1054, MG-260, MG-188, MG-111, MG-439 |
| CAP-0271 | harmony analysis report / counterpoint: interact | musician | harmony analysis report / counterpoint | product | research | 1 | MG-1054, MG-260, MG-188, MG-111, MG-439 |
| CAP-0272 | harmony analysis report / keyswitch: interact | musician | harmony analysis report / keyswitch | product | research | 1 | MG-1054, MG-260, MG-188, MG-111, MG-439 |
| CAP-0273 | harmony analysis report / overlay: interact | musician | harmony analysis report / overlay | product | eng | 1 | MG-1054, MG-260, MG-188, MG-111, MG-439 |
| CAP-0274 | harmony analysis report / overlay: present | musician | harmony analysis report / overlay | product | eng | 1 | MG-620, MG-742, MG-208, MG-437, MG-260 |
| CAP-0275 | harmony analysis report / voice: present | musician | harmony analysis report / voice | product | eng | 1 | MG-753, MG-1049, MG-661, MG-480, MG-261 |
| CAP-0276 | import preview: create | musician | import preview | product | eng | 1 | MG-1107, MG-1102, MG-617, MG-876, MG-879 |
| CAP-0277 | import preview: present | musician | import preview | product | eng | 4 | MG-879, MG-151 |
| CAP-0278 | import preview / diagnostic: present | musician | import preview / diagnostic | product | eng | 1 | MG-1107, MG-1102, MG-617, MG-876, MG-879 |
| CAP-0279 | import preview / imported: create | musician | import preview / imported | product | research | 4 | MG-1107, MG-1102, MG-617, MG-876, MG-879 |
| CAP-0280 | import preview / imported: interact | musician | import preview / imported | product | research | 1 | MG-333, MG-248, MG-014, MG-1037 |
| CAP-0281 | import preview / ws: present | musician | import preview / ws | product | eng | 1 | MG-879, MG-151 |
| CAP-0282 | integrity check report: guard | musician | integrity check report | product | research | 1 | - |
| CAP-0283 | lab rank output: present | musician | lab rank output | product | eng | 1 | MG-1157, MG-091, MG-274, MG-086, MG-1102 |
| CAP-0284 | lab rank output / attributes: present | musician | lab rank output / attributes | product | eng | 1 | MG-623, MG-274, MG-506, MG-287, MG-056 |
| CAP-0285 | lab rank output / drum: persist | musician | lab rank output / drum | product | research | 1 | MG-506, MG-687, MG-093, MG-1045, MG-089 |
| CAP-0286 | lab rank output / ranking: present | musician | lab rank output / ranking | product | joint | 2 | MG-1157, MG-091, MG-274, MG-086, MG-1102 |
| CAP-0287 | lab rank output / strategy: create | musician | lab rank output / strategy | product | research | 1 | MG-506, MG-687, MG-093, MG-1045, MG-089 |
| CAP-0288 | lab rank output / strategy: interact | musician | lab rank output / strategy | product | eng | 2 | MG-506, MG-687, MG-093, MG-1045, MG-089 |
| CAP-0289 | lab rank output / techno: persist | musician | lab rank output / techno | product | research | 1 | MG-506, MG-687, MG-093, MG-1045, MG-089 |
| CAP-0290 | lab rank output / transition: interact | musician | lab rank output / transition | product | research | 1 | MG-623, MG-274, MG-506, MG-287, MG-056 |
| CAP-0291 | merge report: guard | musician | merge report | product | eng | 1 | MG-499, MG-830 |
| CAP-0292 | merge report: interact | musician | merge report | product | eng | 1 | MG-036, MG-365, MG-744 |
| CAP-0293 | merge report: present | musician | merge report | product | eng | 2 | MG-499, MG-830 |
| CAP-0294 | merge report / conflict: interact | musician | merge report / conflict | product | eng | 1 | MG-499, MG-830 |
| CAP-0295 | merge report / conflict: persist | musician | merge report / conflict | product | eng | 1 | MG-036, MG-365, MG-744 |
| CAP-0296 | merge report / library: interact | musician | merge report / library | product | eng | 1 | MG-036, MG-365, MG-744 |
| CAP-0297 | metric catalog / calibrated: measure | musician | metric catalog / calibrated | product | research | 1 | MG-1063 |
| CAP-0298 | metric details: present | musician | metric details | product | eng | 3 | MG-272, MG-1061, MG-017, MG-753 |
| CAP-0299 | metric details / analysis: re | musician | metric details / analysis | product | eng | 1 | MG-646, MG-287, MG-462, MG-666, MG-634 |
| CAP-0300 | metric details / arrangement: create | musician | metric details / arrangement | product | research | 1 | MG-047, MG-064, MG-213, MG-263, MG-733 |
| CAP-0301 | metric details / clipping: present | musician | metric details / clipping | product | eng | 1 | MG-661, MG-613, MG-268, MG-154, MG-262 |
| CAP-0302 | metric details / contour: measure | musician | metric details / contour | product | eng | 1 | MG-213, MG-818, MG-028, MG-307, MG-037 |
| CAP-0303 | metric details / cross: interact | musician | metric details / cross | product | eng | 1 | MG-213, MG-818, MG-028, MG-307, MG-037 |
| CAP-0304 | metric details / cross: present | musician | metric details / cross | product | eng | 1 | MG-661, MG-613, MG-268, MG-154, MG-262 |
| CAP-0305 | metric details / crossing: present | musician | metric details / crossing | product | eng | 1 | MG-646, MG-287, MG-462, MG-666, MG-634 |
| CAP-0306 | metric details / duration: present | musician | metric details / duration | product | eng | 1 | MG-272, MG-1061, MG-017, MG-753 |
| CAP-0307 | metric details / evaluate: guard | musician | metric details / evaluate | product | eng | 1 | MG-047, MG-064, MG-213, MG-263, MG-733 |
| CAP-0308 | metric details / evaluate: measure | musician | metric details / evaluate | product | eng | 2 | MG-047, MG-064, MG-213, MG-263, MG-733 |
| CAP-0309 | metric details / evaluate: present | musician | metric details / evaluate | product | eng | 3 | MG-661, MG-613, MG-268, MG-154, MG-262 |
| CAP-0310 | metric details / evaluation: create | musician | metric details / evaluation | product | research | 2 | MG-213, MG-818, MG-028, MG-307, MG-037 |
| CAP-0311 | metric details / generation: present | musician | metric details / generation | product | research | 2 | MG-736, MG-183, MG-220, MG-247, MG-208 |
| CAP-0312 | metric details / ioi: present | musician | metric details / ioi | product | eng | 1 | MG-272, MG-1061, MG-017, MG-753 |
| CAP-0313 | metric details / kick: present | musician | metric details / kick | product | eng | 1 | MG-272, MG-1061, MG-017, MG-753 |
| CAP-0314 | metric details / method: present | musician | metric details / method | product | eng | 1 | MG-646, MG-287, MG-462, MG-666, MG-634 |
| CAP-0315 | metric details / pitch: suggest | musician | metric details / pitch | product | eng | 1 | MG-646 |
| CAP-0316 | metric details / playability: guard | musician | metric details / playability | product | research | 1 | MG-213, MG-818, MG-028, MG-307, MG-037 |
| CAP-0317 | metric details / quality: interact | musician | metric details / quality | product | eng | 1 | MG-047, MG-064, MG-213, MG-263, MG-733 |
| CAP-0318 | metric details / register: present | musician | metric details / register | product | eng | 1 | MG-646, MG-287, MG-462, MG-666, MG-634 |
| CAP-0319 | metric details / role: present | musician | metric details / role | product | research | 1 | MG-646 |
| CAP-0320 | metric details / silence: interact | musician | metric details / silence | product | eng | 1 | MG-646, MG-287, MG-462, MG-666, MG-634 |
| CAP-0321 | mgl diagnostics / compiled: create | musician | mgl diagnostics / compiled | product | research | 2 | MG-426, MG-716, MG-177, MG-181 |
| CAP-0322 | mgl diagnostics / diagnostic: persist | musician | mgl diagnostics / diagnostic | product | eng | 1 | MG-881, MG-396, MG-665, MG-806, MG-735 |
| CAP-0323 | mgl diagnostics / diagnostic: present | musician | mgl diagnostics / diagnostic | product | eng | 1 | MG-426, MG-716, MG-177, MG-181 |
| CAP-0324 | mgl diagnostics / editor: create | musician | mgl diagnostics / editor | product | eng | 2 | MG-162, MG-811, MG-286, MG-148 |
| CAP-0325 | mgl diagnostics / editor: present | musician | mgl diagnostics / editor | product | eng | 1 | MG-497, MG-881, MG-686, MG-173, MG-148 |
| CAP-0326 | mgl diagnostics / editor: suggest | musician | mgl diagnostics / editor | product | eng | 2 | MG-220, MG-638, MG-880, MG-734, MG-653 |
| CAP-0327 | mgl diagnostics / expression: express | musician | mgl diagnostics / expression | product | research | 1 | MG-881, MG-396, MG-665, MG-806, MG-735 |
| CAP-0328 | mgl diagnostics / lint: guard | musician | mgl diagnostics / lint | product | eng | 1 | MG-162, MG-811, MG-286, MG-148 |
| CAP-0329 | mgl diagnostics / validate: create | musician | mgl diagnostics / validate | product | research | 1 | MG-426, MG-716, MG-177, MG-181 |
| CAP-0330 | mgl diagnostics / validate: guard | musician | mgl diagnostics / validate | product | joint | 3 | MG-162, MG-811, MG-286, MG-148 |
| CAP-0331 | mgl diagnostics / validate: present | musician | mgl diagnostics / validate | product | eng | 2 | MG-497, MG-881, MG-686, MG-173, MG-148 |
| CAP-0332 | mgl diagnostics / validate: suggest | musician | mgl diagnostics / validate | product | research | 1 | MG-220, MG-638, MG-880, MG-734, MG-653 |
| CAP-0333 | mgl diagnostics / validation: guard | musician | mgl diagnostics / validation | product | joint | 1 | MG-220, MG-638, MG-880, MG-734, MG-653 |
| CAP-0334 | motif report: persist | musician | motif report | product | research | 1 | MG-272, MG-324, MG-092, MG-205 |
| CAP-0335 | motif report: present | musician | motif report | product | eng | 1 | MG-646, MG-733, MG-073, MG-049, MG-440 |
| CAP-0336 | motif report: suggest | musician | motif report | product | eng | 1 | MG-272, MG-324, MG-092, MG-205 |
| CAP-0337 | motif report / song: create | musician | motif report / song | product | research | 1 | MG-646, MG-733, MG-073, MG-049, MG-440 |
| CAP-0338 | motif report / theme: interact | musician | motif report / theme | product | research | 1 | MG-272, MG-324, MG-092, MG-205 |
| CAP-0339 | note provenance / author: measure | musician | note provenance / author | product | research | 1 | MG-158, MG-1054, MG-665, MG-013, MG-101 |
| CAP-0340 | note provenance / classification: present | musician | note provenance / classification | product | eng | 1 | MG-562, MG-1057, MG-477, MG-012, MG-665 |
| CAP-0341 | note provenance / plan: interact | musician | note provenance / plan | product | eng | 1 | MG-158, MG-1054, MG-665, MG-013, MG-101 |
| CAP-0342 | note provenance / prov: create | musician | note provenance / prov | product | research | 1 | MG-158, MG-1054, MG-665, MG-013, MG-101 |
| CAP-0343 | open result: interact | musician | open result | product | eng | 1 | - |
| CAP-0344 | originality_screen.json: present | musician | originality_screen.json | product | eng | 2 | MG-1128, MG-792, MG-307, MG-522, MG-114 |
| CAP-0345 | originality_screen.json: screen | musician | originality_screen.json | product | eng | 1 | MG-1128, MG-792, MG-307, MG-522, MG-114 |
| CAP-0346 | originality_screen.json / pattern: present | musician | originality_screen.json / pattern | product | eng | 1 | MG-893, MG-647, MG-670, MG-085, MG-746 |
| CAP-0347 | originality_screen.json / self: present | musician | originality_screen.json / self | product | eng | 1 | MG-893, MG-647, MG-670, MG-085, MG-746 |
| CAP-0348 | originality_screen.json / similarity: present | musician | originality_screen.json / similarity | product | eng | 1 | MG-893, MG-647, MG-670, MG-085, MG-746 |
| CAP-0349 | performance report / workbench: interact | musician | performance report / workbench | product | research | 1 | MG-329, MG-293 |
| CAP-0350 | piano roll screen: create (part 1 of 2) | musician | piano roll screen | product | eng | 8 | MG-549 |
| CAP-0351 | piano roll screen: create (part 2 of 2) | musician | piano roll screen | product | eng | 7 | - |
| CAP-0352 | piano roll screen: guard | musician | piano roll screen | product | eng | 5 | MG-412 |
| CAP-0353 | piano roll screen: interact (part 1 of 4) | musician | piano roll screen | product | eng | 7 | MG-420, MG-1160, MG-431, MG-083 |
| CAP-0354 | piano roll screen: interact (part 2 of 4) | musician | piano roll screen | product | eng | 7 | MG-408 |
| CAP-0355 | piano roll screen: interact (part 3 of 4) | musician | piano roll screen | product | eng | 7 | MG-272, MG-1055, MG-428 |
| CAP-0356 | piano roll screen: interact (part 4 of 4) | musician | piano roll screen | product | joint | 7 | MG-534, MG-527 |
| CAP-0357 | piano roll screen: measure | musician | piano roll screen | product | eng | 1 | MG-408 |
| CAP-0358 | piano roll screen: persist (part 1 of 3) | musician | piano roll screen | product | eng | 8 | MG-412 |
| CAP-0359 | piano roll screen: persist (part 2 of 3) | musician | piano roll screen | product | eng | 8 | MG-011, MG-1024, MG-521, MG-532 |
| CAP-0360 | piano roll screen: persist (part 3 of 3) | musician | piano roll screen | product | eng | 7 | MG-554 |
| CAP-0361 | piano roll screen: present (part 1 of 2) | musician | piano roll screen | product | eng | 6 | MG-412 |
| CAP-0362 | piano roll screen: present (part 2 of 2) | musician | piano roll screen | product | eng | 6 | MG-423 |
| CAP-0363 | piano roll screen: suggest | musician | piano roll screen | product | eng | 1 | - |
| CAP-0364 | piano roll screen: update | musician | piano roll screen | product | eng | 1 | MG-544, MG-429 |
| CAP-0365 | piano roll screen / note: interact | musician | piano roll screen / note | product | eng | 1 | MG-534, MG-527 |
| CAP-0366 | piano roll screen / quantised: create | musician | piano roll screen / quantised | product | research | 1 | - |
| CAP-0367 | piano roll screen / shrink: interact | musician | piano roll screen / shrink | product | eng | 1 | MG-422, MG-1110, MG-428, MG-520, MG-513 |
| CAP-0368 | piano roll screen / undo: persist | musician | piano roll screen / undo | product | eng | 2 | MG-544, MG-429 |
| CAP-0369 | piano roll screen / velocity: create | musician | piano roll screen / velocity | product | eng | 1 | MG-420, MG-1160, MG-431, MG-083 |
| CAP-0370 | plan fields: create | musician | plan fields | product | research | 1 | MG-361, MG-265 |
| CAP-0371 | plan fields: present | musician | plan fields | product | eng | 1 | MG-1054, MG-799, MG-806, MG-513, MG-328 |
| CAP-0372 | plan fields / attribute: control | musician | plan fields / attribute | product | research | 1 | MG-361, MG-265 |
| CAP-0373 | plan fields / confirmation: guard | musician | plan fields / confirmation | product | research | 1 | MG-361, MG-265 |
| CAP-0374 | plan fields / decompiled: create | musician | plan fields / decompiled | product | research | 1 | MG-361, MG-265 |
| CAP-0375 | plan fields / generate: create | musician | plan fields / generate | product | research | 1 | MG-361, MG-265 |
| CAP-0376 | plan fields / offline: measure | musician | plan fields / offline | product | research | 1 | MG-515, MG-886, MG-716, MG-1108, MG-293 |
| CAP-0377 | plan fields / song: create | musician | plan fields / song | product | research | 1 | MG-515, MG-886, MG-716, MG-1108, MG-293 |
| CAP-0378 | plan fields / song: measure | musician | plan fields / song | product | research | 1 | MG-515, MG-886, MG-716, MG-1108, MG-293 |
| CAP-0379 | plan fields / tempo: present | musician | plan fields / tempo | product | eng | 1 | MG-1054, MG-799, MG-806, MG-513, MG-328 |
| CAP-0380 | plan fields / tracks: measure | musician | plan fields / tracks | product | eng | 1 | MG-783, MG-681, MG-703, MG-513, MG-716 |
| CAP-0381 | portable archive: create | musician | portable archive | product | research | 1 | MG-348, MG-049, MG-266, MG-825 |
| CAP-0382 | portable archive: measure | musician | portable archive | product | eng | 1 | MG-514, MG-334 |
| CAP-0383 | portable archive / library: interact | musician | portable archive / library | product | eng | 1 | MG-354, MG-910, MG-503, MG-216, MG-1157 |
| CAP-0384 | portable archive / library: persist | musician | portable archive / library | product | eng | 1 | MG-514, MG-334 |
| CAP-0385 | portable archive / library: present | musician | portable archive / library | product | eng | 3 | MG-514, MG-334 |
| CAP-0386 | portable archive / open: persist | musician | portable archive / open | product | eng | 1 | MG-514, MG-334 |
| CAP-0387 | portable archive / project: create | musician | portable archive / project | product | eng | 1 | MG-348, MG-049, MG-266, MG-825 |
| CAP-0388 | portable archive / song: create | musician | portable archive / song | product | eng | 1 | MG-348, MG-049, MG-266, MG-825 |
| CAP-0389 | proposal screen: guard | musician | proposal screen | product | eng | 2 | MG-444, MG-1059, MG-452, MG-471 |
| CAP-0390 | proposal screen: interact | musician | proposal screen | product | eng | 2 | MG-444, MG-1059, MG-452, MG-471 |
| CAP-0391 | proposal screen: present | musician | proposal screen | product | eng | 3 | MG-386, MG-703, MG-687, MG-378, MG-468 |
| CAP-0392 | proposal screen: resolve | musician | proposal screen | product | eng | 1 | MG-473, MG-747, MG-688, MG-376 |
| CAP-0393 | proposal screen: suggest | musician | proposal screen | product | eng | 1 | MG-623, MG-361, MG-699, MG-508 |
| CAP-0394 | proposal screen / approvals: bring | musician | proposal screen / approvals | product | eng | 1 | MG-367, MG-496, MG-1101, MG-599 |
| CAP-0395 | proposal screen / approvals: interact | musician | proposal screen / approvals | product | eng | 1 | MG-473, MG-747, MG-688, MG-376 |
| CAP-0396 | proposal screen / approvals: present | musician | proposal screen / approvals | product | eng | 1 | MG-386, MG-703, MG-687, MG-378, MG-468 |
| CAP-0397 | proposal screen / approvals: re | musician | proposal screen / approvals | product | eng | 1 | MG-473, MG-747, MG-688, MG-376 |
| CAP-0398 | proposal screen / audio: interact | musician | proposal screen / audio | product | research | 1 | MG-402, MG-1102, MG-471 |
| CAP-0399 | proposal screen / import: suggest | musician | proposal screen / import | product | eng | 1 | MG-623, MG-361, MG-699, MG-508 |
| CAP-0400 | proposal screen / instrument: interact | musician | proposal screen / instrument | product | research | 1 | MG-402, MG-1102, MG-471 |
| CAP-0401 | proposal screen / instrument: present | musician | proposal screen / instrument | product | eng | 2 | MG-367, MG-496, MG-1101, MG-599 |
| CAP-0402 | proposal screen / plan: suggest | musician | proposal screen / plan | product | research | 1 | MG-623, MG-361, MG-699, MG-508 |
| CAP-0403 | proposal screen / review: interact | musician | proposal screen / review | product | eng | 1 | MG-402, MG-1102, MG-471 |
| CAP-0404 | proposal screen / review: measure | musician | proposal screen / review | product | eng | 1 | MG-367, MG-496, MG-1101, MG-599 |
| CAP-0405 | proposal screen / review: resolve | musician | proposal screen / review | product | eng | 1 | MG-473, MG-747, MG-688, MG-376 |
| CAP-0406 | proposal screen / take: create | musician | proposal screen / take | product | eng | 1 | MG-402, MG-1102, MG-471 |
| CAP-0407 | release package / ios: ship | musician | release package / ios | product | research | 1 | - |
| CAP-0408 | release package / windows: ship | musician | release package / windows | product | research | 1 | - |
| CAP-0409 | render output / articulation: interact | musician | render output / articulation | product | eng | 1 | MG-269, MG-526 |
| CAP-0410 | render output / audio: create | musician | render output / audio | product | eng | 3 | MG-526, MG-099, MG-429, MG-296, MG-502 |
| CAP-0411 | render output / audio: measure | musician | render output / audio | product | eng | 1 | MG-526, MG-099, MG-429, MG-296, MG-502 |
| CAP-0412 | render output / audio: persist | musician | render output / audio | product | eng | 2 | MG-537, MG-353, MG-347 |
| CAP-0413 | render output / audio: present | musician | render output / audio | product | eng | 1 | MG-294, MG-596, MG-1140, MG-097, MG-526 |
| CAP-0414 | render output / fractal: create | musician | render output / fractal | product | research | 1 | MG-130, MG-500, MG-518, MG-481 |
| CAP-0415 | render output / instrument: present | musician | render output / instrument | product | eng | 1 | MG-269, MG-526 |
| CAP-0416 | render output / midi: measure | musician | render output / midi | product | eng | 1 | MG-130, MG-500, MG-518, MG-481 |
| CAP-0417 | render output / mode: interact | musician | render output / mode | product | eng | 2 | MG-526, MG-099, MG-429, MG-296, MG-502 |
| CAP-0418 | render output / transport: create | musician | render output / transport | product | eng | 2 | MG-537, MG-353, MG-347 |
| CAP-0419 | render output / transport: interact | musician | render output / transport | product | eng | 5 | MG-537, MG-353, MG-347 |
| CAP-0420 | render output / transport: persist | musician | render output / transport | product | eng | 1 | MG-269, MG-526 |
| CAP-0421 | render output / transport: present | musician | render output / transport | product | eng | 3 | MG-537, MG-353, MG-347 |
| CAP-0422 | render output / tuning: create | musician | render output / tuning | product | research | 1 | MG-537, MG-353, MG-347 |
| CAP-0423 | render output / visualcore: measure | musician | render output / visualcore | product | research | 2 | MG-130, MG-500, MG-518, MG-481 |
| CAP-0424 | repair report / comparison: measure | musician | repair report / comparison | product | eng | 1 | MG-070, MG-203, MG-761, MG-1134, MG-260 |
| CAP-0425 | repair report / in: suggest | musician | repair report / in | product | research | 1 | MG-1054, MG-624, MG-628, MG-561, MG-280 |
| CAP-0426 | revision diff screen: present | musician | revision diff screen | product | eng | 1 | MG-471, MG-1044, MG-441 |
| CAP-0427 | revision diff screen / edit: present | musician | revision diff screen / edit | product | research | 2 | MG-322, MG-181, MG-375, MG-1197, MG-813 |
| CAP-0428 | revision history: clear | musician | revision history | product | research | 1 | MG-256, MG-795, MG-390 |
| CAP-0429 | revision history: persist | musician | revision history | product | eng | 3 | MG-341, MG-216, MG-1057, MG-396, MG-540 |
| CAP-0430 | revision history: present | musician | revision history | product | eng | 2 | MG-102, MG-219, MG-326, MG-518, MG-191 |
| CAP-0431 | revision history / branch: create | musician | revision history / branch | product | eng | 1 | MG-256, MG-795, MG-390 |
| CAP-0432 | revision history / branch: persist | musician | revision history / branch | product | research | 2 | MG-341, MG-216, MG-1057, MG-396, MG-540 |
| CAP-0433 | revision history / branch: present | musician | revision history / branch | product | eng | 1 | MG-1076, MG-507, MG-341 |
| CAP-0434 | revision history / commit: guard | musician | revision history / commit | product | research | 1 | MG-1076, MG-507, MG-341 |
| CAP-0435 | revision history / daw: round | musician | revision history / daw | product | research | 1 | MG-835, MG-548, MG-386, MG-379 |
| CAP-0436 | revision history / draft: create | musician | revision history / draft | product | eng | 1 | MG-256, MG-795, MG-390 |
| CAP-0437 | revision history / song: create | musician | revision history / song | product | joint | 3 | MG-256, MG-795, MG-390 |
| CAP-0438 | revision history / storage: present | musician | revision history / storage | product | eng | 1 | MG-1076, MG-507, MG-341 |
| CAP-0439 | revision history / version: present | musician | revision history / version | product | research | 1 | MG-835, MG-548, MG-386, MG-379 |
| CAP-0440 | revision history / workspace: persist | musician | revision history / workspace | product | joint | 3 | MG-256, MG-795, MG-390 |
| CAP-0441 | revision history / workspace: re | musician | revision history / workspace | product | research | 1 | MG-499, MG-1059, MG-106, MG-374, MG-758 |
| CAP-0442 | rhythm report / accent: present | musician | rhythm report / accent | product | eng | 1 | MG-080 |
| CAP-0443 | rhythm report / comparison: measure | musician | rhythm report / comparison | product | eng | 1 | MG-876, MG-629, MG-426, MG-233 |
| CAP-0444 | rhythm report / drum: measure | musician | rhythm report / drum | product | eng | 2 | MG-080 |
| CAP-0445 | rhythm report / drum: persist | musician | rhythm report / drum | product | eng | 1 | MG-876, MG-629, MG-426, MG-233 |
| CAP-0446 | rhythm report / infill: control | musician | rhythm report / infill | product | research | 1 | MG-876, MG-629, MG-426, MG-233 |
| CAP-0447 | rhythm report / melody: interact | musician | rhythm report / melody | product | research | 1 | MG-080 |
| CAP-0448 | rhythm report / mood: control | musician | rhythm report / mood | product | research | 1 | MG-876, MG-629, MG-426, MG-233 |
| CAP-0449 | rhythm report / song: interact | musician | rhythm report / song | product | eng | 1 | MG-080 |
| CAP-0450 | rhythm report / timing: present | musician | rhythm report / timing | product | eng | 1 | MG-080 |
| CAP-0451 | role task schedule: guard | musician | role task schedule | product | eng | 1 | MG-1141, MG-194, MG-303, MG-720, MG-463 |
| CAP-0452 | role task schedule: present | musician | role task schedule | product | eng | 3 | MG-116, MG-341, MG-1010, MG-203, MG-469 |
| CAP-0453 | role task schedule / ai: run | musician | role task schedule / ai | product | research | 1 | MG-116, MG-341, MG-1010, MG-203, MG-469 |
| CAP-0454 | role task schedule / auto: present | musician | role task schedule / auto | product | eng | 1 | MG-116, MG-341, MG-1010, MG-203, MG-469 |
| CAP-0455 | role task schedule / autonomous: present | musician | role task schedule / autonomous | product | research | 1 | MG-116, MG-341, MG-1010, MG-203, MG-469 |
| CAP-0456 | role task schedule / graph: present | musician | role task schedule / graph | product | eng | 2 | MG-477, MG-388, MG-654, MG-441, MG-480 |
| CAP-0457 | role task schedule / messages: guard | musician | role task schedule / messages | product | eng | 1 | MG-477, MG-388, MG-654, MG-441, MG-480 |
| CAP-0458 | role task schedule / progress: present | musician | role task schedule / progress | product | eng | 1 | MG-477, MG-388, MG-654, MG-441, MG-480 |
| CAP-0459 | role task schedule / run: interact | musician | role task schedule / run | product | eng | 1 | MG-116, MG-341, MG-1010, MG-203, MG-469 |
| CAP-0460 | role task schedule / tool: persist | musician | role task schedule / tool | product | research | 1 | MG-477, MG-388, MG-654, MG-441, MG-480 |
| CAP-0461 | role task schedule / tools: create | musician | role task schedule / tools | product | research | 1 | MG-477, MG-388, MG-654, MG-441, MG-480 |
| CAP-0462 | scope preview: guard | musician | scope preview | product | eng | 1 | MG-785, MG-746, MG-190 |
| CAP-0463 | scope preview: interact | musician | scope preview | product | eng | 3 | MG-452, MG-349, MG-474, MG-454, MG-782 |
| CAP-0464 | scope preview: persist | musician | scope preview | product | eng | 1 | MG-785, MG-746, MG-190 |
| CAP-0465 | scope preview: present | musician | scope preview | product | eng | 1 | MG-1102, MG-155, MG-785, MG-1059 |
| CAP-0466 | scope preview / apply: present | musician | scope preview / apply | product | eng | 1 | MG-1102, MG-155, MG-785, MG-1059 |
| CAP-0467 | scope preview / edit: interact | musician | scope preview / edit | product | research | 1 | MG-785, MG-746, MG-190 |
| CAP-0468 | scope preview / edit: present | musician | scope preview / edit | product | eng | 1 | MG-785, MG-746, MG-190 |
| CAP-0469 | scope preview / genre: present | musician | scope preview / genre | product | research | 1 | MG-1102, MG-155, MG-785, MG-1059 |
| CAP-0470 | scope preview / region: interact | musician | scope preview / region | product | eng | 1 | MG-1059, MG-655, MG-687, MG-773, MG-453 |
| CAP-0471 | scope preview / removal: present | musician | scope preview / removal | product | eng | 1 | MG-1102, MG-155, MG-785, MG-1059 |
| CAP-0472 | scope preview / repair: interact | musician | scope preview / repair | product | eng | 1 | MG-452, MG-349, MG-474, MG-454, MG-782 |
| CAP-0473 | scope preview / rhythm: interact | musician | scope preview / rhythm | product | eng | 1 | MG-785, MG-746, MG-190 |
| CAP-0474 | scope preview / strategy: guard | musician | scope preview / strategy | product | eng | 1 | MG-785, MG-746, MG-190 |
| CAP-0475 | scope preview / template: persist | musician | scope preview / template | product | eng | 1 | MG-1071, MG-1070, MG-264, MG-039, MG-1109 |
| CAP-0476 | seam table output: interact | musician | seam table output | product | eng | 1 | MG-759, MG-756, MG-785, MG-807, MG-760 |
| CAP-0477 | seam table output / boundary: present | musician | seam table output / boundary | product | eng | 1 | MG-759, MG-756, MG-785, MG-807, MG-760 |
| CAP-0478 | seam table output / boundary: suggest | musician | seam table output / boundary | product | eng | 1 | MG-756, MG-646, MG-526, MG-441, MG-768 |
| CAP-0479 | seam table output / cadence: present | musician | seam table output / cadence | product | eng | 1 | MG-759, MG-756, MG-785, MG-807, MG-760 |
| CAP-0480 | seam table output / join: present | musician | seam table output / join | product | eng | 1 | MG-756, MG-646, MG-526, MG-441, MG-768 |
| CAP-0481 | seam table output / lab: interact | musician | seam table output / lab | product | eng | 1 | MG-759, MG-756, MG-785, MG-807, MG-760 |
| CAP-0482 | seam table output / section: present | musician | seam table output / section | product | research | 1 | MG-987, MG-1061, MG-1059, MG-365, MG-673 |
| CAP-0483 | seam table output / transition: interact | musician | seam table output / transition | product | research | 1 | MG-756, MG-646, MG-526, MG-441, MG-768 |
| CAP-0484 | session checkpoint: persist | musician | session checkpoint | product | eng | 2 | MG-371, MG-625, MG-758, MG-436, MG-1133 |
| CAP-0485 | session checkpoint / draft: present | musician | session checkpoint / draft | product | eng | 1 | MG-654, MG-690, MG-287, MG-346, MG-498 |
| CAP-0486 | session checkpoint / recovery: guard | musician | session checkpoint / recovery | product | eng | 1 | MG-346, MG-330, MG-341 |
| CAP-0487 | session checkpoint / recovery: persist | musician | session checkpoint / recovery | product | eng | 1 | MG-371, MG-625, MG-758, MG-436, MG-1133 |
| CAP-0488 | session checkpoint / recovery: present | musician | session checkpoint / recovery | product | eng | 1 | MG-346, MG-330, MG-341 |
| CAP-0489 | session checkpoint / restore: persist | musician | session checkpoint / restore | product | eng | 1 | MG-351, MG-386, MG-390, MG-322, MG-1134 |
| CAP-0490 | session checkpoint / restore: present | musician | session checkpoint / restore | product | eng | 1 | MG-346, MG-330, MG-341 |
| CAP-0491 | session checkpoint / save: guard | musician | session checkpoint / save | product | eng | 1 | MG-351, MG-386, MG-390, MG-322, MG-1134 |
| CAP-0492 | session checkpoint / save: present | musician | session checkpoint / save | product | eng | 1 | MG-654, MG-690, MG-287, MG-346, MG-498 |
| CAP-0493 | start screen: persist | musician | start screen | product | eng | 1 | MG-603, MG-608, MG-1133, MG-1146, MG-1140 |
| CAP-0494 | start screen: present | musician | start screen | product | eng | 1 | MG-552, MG-1068, MG-1074, MG-322, MG-334 |
| CAP-0495 | start screen / composer: measure | musician | start screen / composer | product | eng | 1 | MG-603, MG-608, MG-1133, MG-1146, MG-1140 |
| CAP-0496 | start screen / new: measure | musician | start screen / new | product | eng | 1 | MG-552, MG-1068, MG-1074, MG-322, MG-334 |
| CAP-0497 | studio screen: bring | musician | studio screen | product | eng | 1 | MG-595 |
| CAP-0498 | studio screen: create | musician | studio screen | product | eng | 3 | MG-325, MG-609, MG-590 |
| CAP-0499 | studio screen: guard | musician | studio screen | product | eng | 3 | MG-595 |
| CAP-0500 | studio screen: interact (part 1 of 2) | musician | studio screen | product | eng | 5 | MG-595 |
| CAP-0501 | studio screen: interact (part 2 of 2) | musician | studio screen | product | eng | 5 | MG-325, MG-609, MG-590 |
| CAP-0502 | studio screen: maximise | musician | studio screen | product | eng | 1 | MG-608, MG-404, MG-597, MG-1059, MG-394 |
| CAP-0503 | studio screen: measure | musician | studio screen | product | eng | 3 | MG-371, MG-531, MG-596, MG-552, MG-110 |
| CAP-0504 | studio screen: persist (part 1 of 2) | musician | studio screen | product | eng | 6 | MG-325, MG-609, MG-590 |
| CAP-0505 | studio screen: persist (part 2 of 2) | musician | studio screen | product | eng | 6 | MG-584, MG-527, MG-405 |
| CAP-0506 | studio screen: present (part 1 of 2) | musician | studio screen | product | joint | 6 | MG-595 |
| CAP-0507 | studio screen: present (part 2 of 2) | musician | studio screen | product | eng | 5 | MG-513, MG-550, MG-284 |
| CAP-0508 | studio screen: suggest | musician | studio screen | product | eng | 1 | MG-550, MG-404 |
| CAP-0509 | studio screen / check: present | musician | studio screen / check | product | eng | 1 | MG-513, MG-550, MG-284 |
| CAP-0510 | studio screen / draft: present | musician | studio screen / draft | product | research | 1 | MG-889, MG-514, MG-603, MG-538 |
| CAP-0511 | studio screen / error: present | musician | studio screen / error | product | research | 1 | MG-369, MG-291, MG-079, MG-017, MG-503 |
| CAP-0512 | studio screen / inspector: interact | musician | studio screen / inspector | product | eng | 1 | MG-595 |
| CAP-0513 | studio screen / notification: persist | musician | studio screen / notification | product | eng | 1 | MG-404, MG-345, MG-584, MG-309, MG-305 |
| CAP-0514 | studio screen / recording: interact | musician | studio screen / recording | product | eng | 1 | MG-595 |
| CAP-0515 | studio screen / settings: present | musician | studio screen / settings | product | eng | 1 | MG-889, MG-514, MG-603, MG-538 |
| CAP-0516 | studio screen / song: present | musician | studio screen / song | product | eng | 4 | MG-369, MG-291, MG-079, MG-017, MG-503 |
| CAP-0517 | studio screen / timeline: interact | musician | studio screen / timeline | product | eng | 1 | MG-322, MG-470, MG-540 |
| CAP-0518 | studio screen / timeline: persist | musician | studio screen / timeline | product | eng | 1 | MG-584, MG-527, MG-405 |
| CAP-0519 | take history: guard | musician | take history | product | eng | 1 | MG-507, MG-691, MG-105, MG-1090, MG-648 |
| CAP-0520 | take history: measure | musician | take history | product | eng | 3 | MG-507, MG-691, MG-105, MG-1090, MG-648 |
| CAP-0521 | take history / recorded: persist | musician | take history / recorded | product | eng | 1 | MG-199, MG-340, MG-1145, MG-097, MG-280 |
| CAP-0522 | tension curve screen: present | musician | tension curve screen | product | research | 1 | MG-245, MG-441, MG-646, MG-623, MG-673 |
| CAP-0523 | tension curve screen / energy: measure | musician | tension curve screen / energy | product | eng | 1 | MG-245, MG-441, MG-646, MG-623, MG-673 |
| CAP-0524 | track locks / lock: guard | musician | track locks / lock | product | research | 1 | MG-889, MG-1054 |
| CAP-0525 | track locks / lock: interact | musician | track locks / lock | product | eng | 1 | MG-889, MG-1054 |
| CAP-0526 | user documentation: present | musician | user documentation | product | research | 1 | MG-574, MG-605, MG-584 |
| CAP-0527 | user documentation / help: present | musician | user documentation / help | product | eng | 1 | MG-574, MG-605, MG-584 |
| CAP-0528 | user documentation / songwriter: create | musician | user documentation / songwriter | product | research | 1 | MG-574, MG-605, MG-584 |
| CAP-0529 | user documentation / songwriter: guard | musician | user documentation / songwriter | product | research | 1 | MG-574, MG-605, MG-584 |
| CAP-0530 | adherence report / aisong: create | operator | adherence report / aisong | product | research | 1 | - |
| CAP-0531 | adherence report / aisong: guard | operator | adherence report / aisong | product | research | 1 | - |
| CAP-0532 | album screen / bible: run | operator | album screen / bible | product | research | 1 | MG-1111, MG-1138 |
| CAP-0533 | candidate chooser: create | operator | candidate chooser | product | research | 1 | - |
| CAP-0534 | candidate chooser / accept: guard | operator | candidate chooser / accept | product | research | 1 | - |
| CAP-0535 | candidate chooser / renderer: guard | operator | candidate chooser / renderer | product | eng | 1 | - |
| CAP-0536 | cli command output: create | operator | cli command output | product | eng | 1 | MG-494, MG-110, MG-740 |
| CAP-0537 | cli command output / analyze: create | operator | cli command output / analyze | product | research | 1 | MG-618, MG-878, MG-835, MG-657 |
| CAP-0538 | cli command output / midigenesis: interact | operator | cli command output / midigenesis | product | eng | 1 | MG-618, MG-878, MG-835, MG-657 |
| CAP-0539 | cli command output / midigenesis: present | operator | cli command output / midigenesis | product | eng | 1 | MG-041, MG-684, MG-259 |
| CAP-0540 | cli command output / plan: interact | operator | cli command output / plan | product | eng | 1 | MG-494, MG-110, MG-740 |
| CAP-0541 | cli command output / undo: persist | operator | cli command output / undo | product | research | 1 | MG-041, MG-684, MG-259 |
| CAP-0542 | cli command output / ws: interact | operator | cli command output / ws | product | eng | 2 | MG-618, MG-878, MG-835, MG-657 |
| CAP-0543 | cli command output / ws: measure | operator | cli command output / ws | product | eng | 3 | MG-618, MG-878, MG-835, MG-657 |
| CAP-0544 | cli command output / ws: present | operator | cli command output / ws | product | eng | 3 | MG-041, MG-684, MG-259 |
| CAP-0545 | control response report / cmakepresets: interact | operator | control response report / cmakepresets | product | research | 1 | MG-108, MG-256 |
| CAP-0546 | control response report / seed: present | operator | control response report / seed | product | research | 1 | MG-108, MG-256 |
| CAP-0547 | experiment record: guard | operator | experiment record | product | research | 1 | MG-199, MG-340, MG-791 |
| CAP-0548 | experiment record: present | operator | experiment record | product | research | 1 | MG-1127, MG-1096, MG-1128, MG-371, MG-739 |
| CAP-0549 | experiment record / attempt: interact | operator | experiment record / attempt | product | eng | 1 | MG-1127, MG-1096, MG-1128, MG-371, MG-739 |
| CAP-0550 | experiment record / campaign: persist | operator | experiment record / campaign | product | eng | 3 | MG-813 |
| CAP-0551 | experiment record / capture: measure | operator | experiment record / capture | product | eng | 1 | MG-341, MG-657, MG-1155, MG-1133, MG-101 |
| CAP-0552 | experiment record / catalog: present | operator | experiment record / catalog | product | eng | 1 | MG-1141 |
| CAP-0553 | experiment record / cell: persist | operator | experiment record / cell | product | research | 2 | MG-813 |
| CAP-0554 | experiment record / cells: persist | operator | experiment record / cells | product | research | 3 | MG-216, MG-611, MG-1154, MG-588, MG-790 |
| CAP-0555 | experiment record / corpus: create | operator | experiment record / corpus | product | research | 1 | MG-494, MG-1134, MG-782 |
| CAP-0556 | experiment record / driver: guard | operator | experiment record / driver | product | research | 1 | MG-494, MG-1134, MG-782 |
| CAP-0557 | experiment record / e15: recheck | operator | experiment record / e15 | product | research | 1 | MG-737, MG-888, MG-534, MG-1147, MG-1134 |
| CAP-0558 | experiment record / evidence: guard | operator | experiment record / evidence | product | research | 2 | MG-1141 |
| CAP-0559 | experiment record / evidence: interact | operator | experiment record / evidence | product | research | 2 | MG-1141 |
| CAP-0560 | experiment record / failure: measure | operator | experiment record / failure | product | research | 1 | MG-199, MG-340, MG-791 |
| CAP-0561 | experiment record / frozen: interact | operator | experiment record / frozen | product | research | 1 | MG-1141 |
| CAP-0562 | experiment record / hash: present | operator | experiment record / hash | product | eng | 1 | MG-1141 |
| CAP-0563 | experiment record / health: present | operator | experiment record / health | product | eng | 1 | MG-1141 |
| CAP-0564 | experiment record / index: persist | operator | experiment record / index | product | research | 2 | MG-494, MG-1134, MG-782 |
| CAP-0565 | experiment record / index: re | operator | experiment record / index | product | research | 1 | MG-737, MG-888, MG-534, MG-1147, MG-1134 |
| CAP-0566 | experiment record / local: persist | operator | experiment record / local | product | research | 1 | MG-737, MG-888, MG-534, MG-1147, MG-1134 |
| CAP-0567 | experiment record / manifest: create | operator | experiment record / manifest | product | eng | 1 | MG-341, MG-657, MG-1155, MG-1133, MG-101 |
| CAP-0568 | experiment record / manifest: guard | operator | experiment record / manifest | product | research | 1 | MG-199, MG-340, MG-791 |
| CAP-0569 | experiment record / mg: create | operator | experiment record / mg | product | research | 2 | MG-199, MG-340, MG-791 |
| CAP-0570 | experiment record / mg: measure | operator | experiment record / mg | product | research | 2 | MG-737, MG-888, MG-534, MG-1147, MG-1134 |
| CAP-0571 | experiment record / mg: persist | operator | experiment record / mg | product | research | 1 | MG-1155, MG-588, MG-341, MG-698, MG-103 |
| CAP-0572 | experiment record / new: persist | operator | experiment record / new | product | research | 1 | MG-813 |
| CAP-0573 | experiment record / offline: run | operator | experiment record / offline | product | research | 1 | MG-1140, MG-404 |
| CAP-0574 | experiment record / operator: interact | operator | experiment record / operator | product | research | 1 | - |
| CAP-0575 | experiment record / operator: persist | operator | experiment record / operator | product | research | 1 | MG-494, MG-1134, MG-782 |
| CAP-0576 | experiment record / repository: present | operator | experiment record / repository | product | research | 1 | MG-1127, MG-1096, MG-1128, MG-371, MG-739 |
| CAP-0577 | experiment record / run: create | operator | experiment record / run | product | research | 2 | MG-199, MG-340, MG-791 |
| CAP-0578 | experiment record / run: guard | operator | experiment record / run | product | joint | 2 | MG-1155, MG-588, MG-341, MG-698, MG-103 |
| CAP-0579 | experiment record / run: measure | operator | experiment record / run | product | eng | 1 | MG-341, MG-657, MG-1155, MG-1133, MG-101 |
| CAP-0580 | experiment record / run: persist | operator | experiment record / run | product | joint | 5 | MG-216, MG-611, MG-1154, MG-588, MG-790 |
| CAP-0581 | experiment record / run: present | operator | experiment record / run | product | eng | 2 | MG-1127, MG-1096, MG-1128, MG-371, MG-739 |
| CAP-0582 | experiment record / run: run | operator | experiment record / run | product | research | 1 | MG-1140, MG-404 |
| CAP-0583 | experiment record / runner: persist | operator | experiment record / runner | product | research | 1 | MG-813 |
| CAP-0584 | experiment report / comparison: guard | operator | experiment report / comparison | product | eng | 1 | MG-011 |
| CAP-0585 | experiment report / study: guard | operator | experiment report / study | product | research | 1 | MG-011 |
| CAP-0586 | experiment report / study: run | operator | experiment report / study | product | research | 1 | MG-011 |
| CAP-0587 | export screen: create | operator | export screen | product | research | 1 | MG-498 |
| CAP-0588 | export screen / bundle: run | operator | export screen / bundle | product | research | 1 | MG-498 |
| CAP-0589 | export screen / midi: create | operator | export screen / midi | product | eng | 1 | MG-498 |
| CAP-0590 | export screen / midi: measure | operator | export screen / midi | product | eng | 1 | MG-498 |
| CAP-0591 | export screen / smf: measure | operator | export screen / smf | product | eng | 1 | MG-498 |
| CAP-0592 | export screen / ws: guard | operator | export screen / ws | product | eng | 1 | MG-498 |
| CAP-0593 | form analysis / mgl: guard | operator | form analysis / mgl | product | eng | 1 | MG-545, MG-548 |
| CAP-0594 | form analysis / performance: create | operator | form analysis / performance | product | eng | 1 | MG-545, MG-548 |
| CAP-0595 | form analysis / performance: measure | operator | form analysis / performance | product | eng | 2 | MG-551, MG-316 |
| CAP-0596 | form analysis / platform: persist | operator | form analysis / platform | product | research | 1 | MG-545, MG-548 |
| CAP-0597 | freeze-env.json: persist | operator | freeze-env.json | product | research | 1 | - |
| CAP-0598 | generator output / engineering: persist | operator | generator output / engineering | product | research | 1 | - |
| CAP-0599 | generator output / generate: create | operator | generator output / generate | product | research | 1 | - |
| CAP-0600 | harmony analysis report / keyboard: present | operator | harmony analysis report / keyboard | product | research | 1 | - |
| CAP-0601 | import preview / ws: create | operator | import preview / ws | product | eng | 1 | - |
| CAP-0602 | import preview / ws: guard | operator | import preview / ws | product | eng | 1 | - |
| CAP-0603 | import preview / ws: present | operator | import preview / ws | product | eng | 2 | - |
| CAP-0604 | lab check report / canonical: persist | operator | lab check report / canonical | product | research | 1 | MG-698 |
| CAP-0605 | lab check report / certificate: persist | operator | lab check report / certificate | product | research | 1 | MG-698 |
| CAP-0606 | lab check report / ci: run | operator | lab check report / ci | product | research | 1 | MG-288, MG-1129 |
| CAP-0607 | lab check report / frozen: guard | operator | lab check report / frozen | product | research | 1 | MG-698 |
| CAP-0608 | lab check report / fuzz: guard | operator | lab check report / fuzz | product | research | 1 | MG-698 |
| CAP-0609 | lab check report / no: persist | operator | lab check report / no | product | research | 1 | MG-698 |
| CAP-0610 | lab check report / product: guard | operator | lab check report / product | product | research | 1 | MG-288, MG-1129 |
| CAP-0611 | lab check report / shrunk: create | operator | lab check report / shrunk | product | eng | 1 | MG-288, MG-1129 |
| CAP-0612 | lab check report / test: present | operator | lab check report / test | product | eng | 1 | MG-288, MG-1129 |
| CAP-0613 | lab rank output: persist | operator | lab rank output | product | eng | 1 | MG-035 |
| CAP-0614 | lab rank output / check: persist | operator | lab rank output / check | product | research | 1 | MG-035 |
| CAP-0615 | lab rank output / folder: persist | operator | lab rank output / folder | product | research | 1 | MG-035 |
| CAP-0616 | lab rank output / promotion: persist | operator | lab rank output / promotion | product | research | 1 | MG-035 |
| CAP-0617 | lab rank output / review: present | operator | lab rank output / review | product | research | 1 | MG-035 |
| CAP-0618 | mcp tool reply: present | operator | mcp tool reply | product | eng | 1 | MG-182 |
| CAP-0619 | mcp tool reply / and: create | operator | mcp tool reply / and | product | research | 1 | MG-331 |
| CAP-0620 | mcp tool reply / experiment: persist | operator | mcp tool reply / experiment | product | research | 1 | MG-331 |
| CAP-0621 | mcp tool reply / song: present | operator | mcp tool reply / song | product | eng | 2 | MG-331 |
| CAP-0622 | mcp tool reply / tools: interact | operator | mcp tool reply / tools | product | eng | 1 | MG-331 |
| CAP-0623 | mcp tool reply / version: present | operator | mcp tool reply / version | product | eng | 1 | MG-182 |
| CAP-0624 | merge report / mcp: guard | operator | merge report / mcp | product | eng | 1 | - |
| CAP-0625 | merge report / mg: guard | operator | merge report / mg | product | research | 1 | - |
| CAP-0626 | metric details / analysis: guard | operator | metric details / analysis | product | research | 1 | MG-1155, MG-798, MG-124 |
| CAP-0627 | metric details / analysis: interact | operator | metric details / analysis | product | research | 1 | MG-1155, MG-798, MG-124 |
| CAP-0628 | metric details / analysis: present | operator | metric details / analysis | product | research | 1 | MG-1155, MG-798, MG-124 |
| CAP-0629 | metric details / licence: guard | operator | metric details / licence | product | research | 1 | MG-1155, MG-798, MG-124 |
| CAP-0630 | metric details / re: measure | operator | metric details / re | product | research | 1 | MG-1155, MG-798, MG-124 |
| CAP-0631 | metric details / reanalysis: persist | operator | metric details / reanalysis | product | eng | 1 | MG-1155, MG-798, MG-124 |
| CAP-0632 | metric details / sccache: create | operator | metric details / sccache | product | research | 1 | MG-1155, MG-798, MG-124 |
| CAP-0633 | mg_ledger output: persist | operator | mg_ledger output | product | research | 1 | - |
| CAP-0634 | mg_ledger output / after: run | operator | mg_ledger output / after | product | research | 1 | - |
| CAP-0635 | mg_ledger output / gate: guard | operator | mg_ledger output / gate | product | eng | 1 | - |
| CAP-0636 | mgl diagnostics: measure | operator | mgl diagnostics | product | eng | 1 | MG-619, MG-166 |
| CAP-0637 | mgl diagnostics / code: persist | operator | mgl diagnostics / code | product | research | 1 | MG-201, MG-881 |
| CAP-0638 | mgl diagnostics / decompile: present | operator | mgl diagnostics / decompile | product | eng | 2 | MG-201, MG-881 |
| CAP-0639 | mgl diagnostics / mcp: create | operator | mgl diagnostics / mcp | product | eng | 1 | MG-831, MG-889, MG-874, MG-725, MG-735 |
| CAP-0640 | mgl diagnostics / mcp: guard | operator | mgl diagnostics / mcp | product | eng | 1 | MG-619, MG-166 |
| CAP-0641 | mgl diagnostics / model: create | operator | mgl diagnostics / model | product | research | 1 | MG-619, MG-166 |
| CAP-0642 | mgl diagnostics / owner: persist | operator | mgl diagnostics / owner | product | research | 1 | MG-831, MG-889, MG-874, MG-725, MG-735 |
| CAP-0643 | mgl diagnostics / real: create | operator | mgl diagnostics / real | product | eng | 1 | MG-619, MG-166 |
| CAP-0644 | mgl diagnostics / reference: present | operator | mgl diagnostics / reference | product | research | 1 | MG-831, MG-889, MG-874, MG-725, MG-735 |
| CAP-0645 | mgl diagnostics / validate: guard | operator | mgl diagnostics / validate | product | eng | 2 | MG-619, MG-166 |
| CAP-0646 | mgl diagnostics / validate: interact | operator | mgl diagnostics / validate | product | eng | 1 | MG-831, MG-889, MG-874, MG-725, MG-735 |
| CAP-0647 | mgl diagnostics / validate: present | operator | mgl diagnostics / validate | product | eng | 2 | MG-201, MG-881 |
| CAP-0648 | mgl diagnostics / ws: measure | operator | mgl diagnostics / ws | product | eng | 1 | MG-831, MG-889, MG-874, MG-725, MG-735 |
| CAP-0649 | note provenance / check: guard | operator | note provenance / check | product | research | 1 | - |
| CAP-0650 | note provenance / run: guard | operator | note provenance / run | product | research | 2 | - |
| CAP-0651 | originality_screen.json: present | operator | originality_screen.json | product | research | 1 | MG-669, MG-743, MG-893 |
| CAP-0652 | performance report / bench: guard | operator | performance report / bench | product | research | 1 | MG-1096 |
| CAP-0653 | performance report / bench: interact | operator | performance report / bench | product | research | 1 | MG-550, MG-545, MG-719, MG-526, MG-523 |
| CAP-0654 | performance report / bench: persist | operator | performance report / bench | product | research | 1 | MG-1096 |
| CAP-0655 | performance report / bench: rotate | operator | performance report / bench | product | research | 2 | MG-550, MG-545, MG-719, MG-526, MG-523 |
| CAP-0656 | performance report / benchmark: present | operator | performance report / benchmark | product | eng | 1 | MG-100, MG-802, MG-544, MG-294 |
| CAP-0657 | performance report / latency: create | operator | performance report / latency | product | eng | 1 | MG-550, MG-545, MG-719, MG-526, MG-523 |
| CAP-0658 | performance report / latency: measure | operator | performance report / latency | product | eng | 4 | MG-100, MG-802, MG-544, MG-294 |
| CAP-0659 | performance report / latency: persist | operator | performance report / latency | product | eng | 1 | MG-100, MG-802, MG-544, MG-294 |
| CAP-0660 | performance report / latency: present | operator | performance report / latency | product | eng | 1 | MG-550, MG-545, MG-719, MG-526, MG-523 |
| CAP-0661 | performance report / startup: guard | operator | performance report / startup | product | eng | 1 | MG-100, MG-802, MG-544, MG-294 |
| CAP-0662 | plan fields / generator: persist | operator | plan fields / generator | product | research | 1 | - |
| CAP-0663 | plan fields / offline: interact | operator | plan fields / offline | product | research | 1 | - |
| CAP-0664 | plan fields / round: create | operator | plan fields / round | product | research | 1 | - |
| CAP-0665 | portable archive: interact | operator | portable archive | product | research | 1 | MG-1127, MG-375, MG-813, MG-265, MG-124 |
| CAP-0666 | portable archive / backup: persist | operator | portable archive / backup | product | research | 1 | MG-567 |
| CAP-0667 | portable archive / evidence: persist | operator | portable archive / evidence | product | research | 1 | MG-567 |
| CAP-0668 | portable archive / saved: interact | operator | portable archive / saved | product | research | 1 | MG-1127, MG-375, MG-813, MG-265, MG-124 |
| CAP-0669 | portable archive / song: persist | operator | portable archive / song | product | research | 1 | MG-567 |
| CAP-0670 | portable archive / sphinx: create | operator | portable archive / sphinx | product | research | 1 | MG-567 |
| CAP-0671 | proposal screen / promoted: ship | operator | proposal screen / promoted | product | research | 1 | - |
| CAP-0672 | reference and licence labels: create | operator | reference and licence labels | product | research | 1 | - |
| CAP-0673 | release package: persist | operator | release package | product | research | 1 | MG-1097, MG-1113, MG-429, MG-1052, MG-096 |
| CAP-0674 | release package: run | operator | release package | product | eng | 1 | MG-201, MG-431, MG-119, MG-856 |
| CAP-0675 | release package / build: guard | operator | release package / build | product | research | 1 | MG-1097, MG-1113, MG-429, MG-1052, MG-096 |
| CAP-0676 | release package / ci: create | operator | release package / ci | product | eng | 1 | MG-201, MG-431, MG-119, MG-856 |
| CAP-0677 | release package / clean: guard | operator | release package / clean | product | joint | 2 | MG-1097, MG-1113, MG-429, MG-1052, MG-096 |
| CAP-0678 | release package / ctest: present | operator | release package / ctest | product | eng | 1 | MG-123 |
| CAP-0679 | release package / invocation: persist | operator | release package / invocation | product | research | 1 | MG-201, MG-431, MG-119, MG-856 |
| CAP-0680 | release package / launch: guard | operator | release package / launch | product | eng | 1 | MG-123 |
| CAP-0681 | release package / licence: present | operator | release package / licence | product | research | 1 | MG-123 |
| CAP-0682 | release package / portability: interact | operator | release package / portability | product | eng | 1 | MG-1097, MG-1113, MG-429, MG-1052, MG-096 |
| CAP-0683 | release package / sccache: create | operator | release package / sccache | product | research | 1 | MG-123 |
| CAP-0684 | render output: create | operator | render output | product | research | 1 | MG-294, MG-879 |
| CAP-0685 | render output: guard | operator | render output | product | eng | 1 | MG-294, MG-879 |
| CAP-0686 | replay report: measure | operator | replay report | product | eng | 1 | MG-1012, MG-772, MG-180, MG-752, MG-322 |
| CAP-0687 | replay report: persist | operator | replay report | product | eng | 1 | MG-002, MG-740, MG-363, MG-346 |
| CAP-0688 | replay report / cross: measure | operator | replay report / cross | product | eng | 1 | MG-1012, MG-772, MG-180, MG-752, MG-322 |
| CAP-0689 | replay report / offline: guard | operator | replay report / offline | product | research | 1 | MG-002, MG-740, MG-363, MG-346 |
| CAP-0690 | replay report / parity: interact | operator | replay report / parity | product | research | 1 | MG-1012, MG-772, MG-180, MG-752, MG-322 |
| CAP-0691 | revision history: persist | operator | revision history | product | joint | 2 | - |
| CAP-0692 | revision history / cell: create | operator | revision history / cell | product | research | 1 | - |
| CAP-0693 | revision history / portable: guard | operator | revision history / portable | product | research | 1 | - |
| CAP-0694 | revision history / workspace: guard | operator | revision history / workspace | product | research | 2 | - |
| CAP-0695 | revision history / workspace: persist | operator | revision history / workspace | product | research | 2 | - |
| CAP-0696 | revision history / workspace: present | operator | revision history / workspace | product | eng | 1 | - |
| CAP-0697 | role task schedule / adr: present | operator | role task schedule / adr | product | research | 1 | MG-892, MG-740, MG-692 |
| CAP-0698 | role task schedule / cells: create | operator | role task schedule / cells | product | research | 1 | MG-892, MG-740, MG-692 |
| CAP-0699 | role task schedule / driver: present | operator | role task schedule / driver | product | eng | 1 | MG-762, MG-505, MG-791 |
| CAP-0700 | role task schedule / evidence: present | operator | role task schedule / evidence | product | eng | 1 | MG-762, MG-505, MG-791 |
| CAP-0701 | role task schedule / run: measure | operator | role task schedule / run | product | research | 1 | MG-892, MG-740, MG-692 |
| CAP-0702 | session checkpoint / bench: persist | operator | session checkpoint / bench | product | research | 1 | MG-549 |
| CAP-0703 | session checkpoint / run: persist | operator | session checkpoint / run | product | research | 1 | MG-549 |
| CAP-0704 | session checkpoint / save: measure | operator | session checkpoint / save | product | eng | 1 | MG-549 |
| CAP-0705 | studio screen: present | operator | studio screen | product | eng | 2 | MG-215, MG-176, MG-770, MG-753, MG-578 |
| CAP-0706 | studio screen / analyze: guard | operator | studio screen / analyze | product | eng | 1 | MG-215, MG-176, MG-770, MG-753, MG-578 |
| CAP-0707 | studio screen / analyze: present | operator | studio screen / analyze | product | eng | 1 | MG-215, MG-176, MG-770, MG-753, MG-578 |
| CAP-0708 | studio screen / baseline: measure | operator | studio screen / baseline | product | eng | 1 | MG-215, MG-176, MG-770, MG-753, MG-578 |
| CAP-0709 | studio screen / script: present | operator | studio screen / script | product | eng | 1 | MG-215, MG-176, MG-770, MG-753, MG-578 |
| CAP-0710 | tension curve screen / sample: create | operator | tension curve screen / sample | product | research | 1 | - |
| CAP-0711 | user documentation: present | operator | user documentation | product | research | 1 | - |
| CAP-0712 | user documentation / adr: persist | operator | user documentation / adr | product | research | 2 | MG-008, MG-609, MG-309, MG-459, MG-466 |
| CAP-0713 | user documentation / changelog: create | operator | user documentation / changelog | product | research | 1 | MG-1076, MG-332, MG-662, MG-336 |
| CAP-0714 | user documentation / claude: persist | operator | user documentation / claude | product | research | 1 | - |
| CAP-0715 | user documentation / contributing: update | operator | user documentation / contributing | product | research | 3 | - |
| CAP-0716 | user documentation / help: measure | operator | user documentation / help | product | eng | 1 | MG-1076, MG-332, MG-662, MG-336 |
| CAP-0717 | user documentation / living: create | operator | user documentation / living | product | research | 1 | MG-1076, MG-332, MG-662, MG-336 |
| CAP-0718 | user documentation / professional: refresh | operator | user documentation / professional | product | eng | 1 | MG-008, MG-609, MG-309, MG-459, MG-466 |
| CAP-0719 | user documentation / prose: persist | operator | user documentation / prose | product | research | 1 | MG-008, MG-609, MG-309, MG-459, MG-466 |
| CAP-0720 | user documentation / readme: guard | operator | user documentation / readme | product | eng | 1 | MG-1076, MG-332, MG-662, MG-336 |
| CAP-0721 | user documentation / readme: update | operator | user documentation / readme | product | research | 2 | - |
| CAP-0722 | user documentation / reference: guard | operator | user documentation / reference | product | eng | 1 | MG-637, MG-342, MG-609 |
| CAP-0723 | user documentation / repo: create | operator | user documentation / repo | product | research | 1 | MG-1076, MG-332, MG-662, MG-336 |
| CAP-0724 | user documentation / repository: create | operator | user documentation / repository | product | research | 1 | MG-1076, MG-332, MG-662, MG-336 |
| CAP-0725 | user documentation / runbook: guard | operator | user documentation / runbook | product | research | 1 | MG-637, MG-342, MG-609 |
| CAP-0726 | user documentation / studio: interact | operator | user documentation / studio | product | research | 1 | MG-637, MG-342, MG-609 |
| CAP-0727 | user documentation / tutorial: present | operator | user documentation / tutorial | product | eng | 1 | - |
| CAP-0728 | user documentation / ux: guard | operator | user documentation / ux | product | eng | 1 | MG-1076, MG-332, MG-662, MG-336 |
| CAP-0729 | adherence report: present | researcher | adherence report | product | joint | 2 | - |
| CAP-0730 | adherence report / brief: create | researcher | adherence report / brief | product | research | 1 | - |
| CAP-0731 | adherence report / brief: guard | researcher | adherence report / brief | product | research | 1 | - |
| CAP-0732 | adherence report / brief: present | researcher | adherence report / brief | product | research | 1 | - |
| CAP-0733 | adherence report / genre: guard | researcher | adherence report / genre | product | research | 1 | - |
| CAP-0734 | album screen: measure | researcher | album screen | product | eng | 1 | MG-1136, MG-1101 |
| CAP-0735 | album screen / links: create | researcher | album screen / links | product | research | 1 | MG-1136, MG-1101 |
| CAP-0736 | control response report: guard | researcher | control response report | product | eng | 1 | MG-383, MG-042, MG-211, MG-088, MG-449 |
| CAP-0737 | control response report / seed: present | researcher | control response report / seed | product | eng | 1 | MG-383, MG-042, MG-211, MG-088, MG-449 |
| CAP-0738 | daw roundtrip report / round: present | researcher | daw roundtrip report / round | product | research | 1 | - |
| CAP-0739 | experiment record / arm: persist | researcher | experiment record / arm | product | research | 1 | MG-940, MG-944, MG-947 |
| CAP-0740 | experiment record / artifact: create | researcher | experiment record / artifact | product | research | 1 | MG-642, MG-496, MG-768, MG-270 |
| CAP-0741 | experiment record / artifact: present | researcher | experiment record / artifact | product | research | 1 | MG-129, MG-421 |
| CAP-0742 | experiment record / cells: persist | researcher | experiment record / cells | product | research | 2 | MG-940, MG-944, MG-947 |
| CAP-0743 | experiment record / corpus: persist | researcher | experiment record / corpus | product | joint | 3 | MG-642, MG-496, MG-768, MG-270 |
| CAP-0744 | experiment record / e08: create | researcher | experiment record / e08 | product | research | 1 | MG-642, MG-496, MG-768, MG-270 |
| CAP-0745 | experiment record / evidence: persist | researcher | experiment record / evidence | product | research | 1 | MG-940, MG-944, MG-947 |
| CAP-0746 | experiment record / fallback: measure | researcher | experiment record / fallback | product | research | 1 | MG-940, MG-944, MG-947 |
| CAP-0747 | experiment record / index: present | researcher | experiment record / index | product | research | 1 | MG-940, MG-944, MG-947 |
| CAP-0748 | experiment record / mg: create | researcher | experiment record / mg | product | research | 1 | MG-642, MG-496, MG-768, MG-270 |
| CAP-0749 | experiment record / mg: present | researcher | experiment record / mg | product | research | 1 | MG-129, MG-421 |
| CAP-0750 | experiment record / reference: persist | researcher | experiment record / reference | product | research | 1 | MG-940, MG-944, MG-947 |
| CAP-0751 | experiment record / run: present | researcher | experiment record / run | product | research | 1 | MG-129, MG-421 |
| CAP-0752 | experiment report: measure | researcher | experiment report | product | eng | 2 | MG-1088, MG-221, MG-555, MG-666, MG-758 |
| CAP-0753 | experiment report: present | researcher | experiment report | product | eng | 3 | MG-1109, MG-674, MG-099, MG-620, MG-1141 |
| CAP-0754 | experiment report / audition: guard | researcher | experiment report / audition | product | eng | 1 | MG-287, MG-646, MG-434, MG-295, MG-440 |
| CAP-0755 | experiment report / comparison: interact | researcher | experiment report / comparison | product | eng | 1 | MG-1109, MG-674, MG-099, MG-620, MG-1141 |
| CAP-0756 | experiment report / comparison: present | researcher | experiment report / comparison | product | joint | 2 | MG-1109, MG-674, MG-099, MG-620, MG-1141 |
| CAP-0757 | experiment report / protocol: present | researcher | experiment report / protocol | product | research | 1 | MG-1088, MG-221, MG-555, MG-666, MG-758 |
| CAP-0758 | experiment report / reader: measure | researcher | experiment report / reader | product | research | 1 | MG-287, MG-646, MG-434, MG-295, MG-440 |
| CAP-0759 | experiment report / study: present | researcher | experiment report / study | product | research | 1 | MG-1109, MG-674, MG-099, MG-620, MG-1141 |
| CAP-0760 | experiment report / validity: guard | researcher | experiment report / validity | product | eng | 1 | MG-287, MG-646, MG-434, MG-295, MG-440 |
| CAP-0761 | export screen / e07: create | researcher | export screen / e07 | product | research | 1 | - |
| CAP-0762 | export_report.json / smf: create | researcher | export_report.json / smf | product | research | 1 | - |
| CAP-0763 | form analysis / audit: guard | researcher | form analysis / audit | product | research | 1 | - |
| CAP-0764 | form analysis / plan: guard | researcher | form analysis / plan | product | research | 1 | - |
| CAP-0765 | generator output / track: persist | researcher | generator output / track | product | research | 1 | - |
| CAP-0766 | harmony analysis report / theory: persist | researcher | harmony analysis report / theory | product | eng | 1 | - |
| CAP-0767 | lab check report / continuity: create | researcher | lab check report / continuity | product | research | 1 | - |
| CAP-0768 | lab check report / continuity: measure | researcher | lab check report / continuity | product | research | 1 | MG-454, MG-472 |
| CAP-0769 | lab check report / e01: create | researcher | lab check report / e01 | product | research | 1 | - |
| CAP-0770 | lab check report / e01: present | researcher | lab check report / e01 | product | research | 1 | MG-454, MG-472 |
| CAP-0771 | lab check report / mgl: create | researcher | lab check report / mgl | product | eng | 3 | MG-454, MG-472 |
| CAP-0772 | lab check report / mgl: measure | researcher | lab check report / mgl | product | eng | 2 | - |
| CAP-0773 | lab check report / oracle: persist | researcher | lab check report / oracle | product | eng | 1 | MG-454, MG-472 |
| CAP-0774 | lab check report / route: guard | researcher | lab check report / route | product | research | 1 | - |
| CAP-0775 | lab check report / stats: persist | researcher | lab check report / stats | product | research | 1 | - |
| CAP-0776 | lab check report / studio: create | researcher | lab check report / studio | product | research | 2 | - |
| CAP-0777 | lab check report / studio: run | researcher | lab check report / studio | product | research | 1 | MG-454, MG-472 |
| CAP-0778 | lab check report / tolerance: measure | researcher | lab check report / tolerance | product | research | 1 | MG-454, MG-472 |
| CAP-0779 | lab rank output: guard | researcher | lab rank output | product | eng | 1 | MG-232, MG-215, MG-815, MG-919 |
| CAP-0780 | lab rank output: present | researcher | lab rank output | product | eng | 1 | MG-232, MG-215, MG-815, MG-919 |
| CAP-0781 | merge report / conflict: guard | researcher | merge report / conflict | product | research | 1 | - |
| CAP-0782 | metric catalog: present | researcher | metric catalog | product | research | 1 | MG-1129 |
| CAP-0783 | metric catalog / calibration: create | researcher | metric catalog / calibration | product | research | 1 | MG-1129 |
| CAP-0784 | metric catalog / calibration: persist | researcher | metric catalog / calibration | product | research | 1 | MG-1129 |
| CAP-0785 | metric catalog / check: create | researcher | metric catalog / check | product | research | 1 | MG-1129 |
| CAP-0786 | metric catalog / per: measure | researcher | metric catalog / per | product | research | 1 | MG-1129 |
| CAP-0787 | metric details: persist | researcher | metric details | product | research | 1 | MG-347, MG-749, MG-452 |
| CAP-0788 | metric details / cross: present | researcher | metric details / cross | product | research | 1 | MG-287, MG-273, MG-264 |
| CAP-0789 | metric details / evaluate: measure | researcher | metric details / evaluate | product | eng | 1 | MG-402, MG-1076, MG-012, MG-818, MG-203 |
| CAP-0790 | metric details / evidence: present | researcher | metric details / evidence | product | research | 1 | MG-347, MG-749, MG-452 |
| CAP-0791 | metric details / literature: guard | researcher | metric details / literature | product | research | 1 | MG-287, MG-273, MG-264 |
| CAP-0792 | metric details / literature: persist | researcher | metric details / literature | product | research | 1 | MG-347, MG-749, MG-452 |
| CAP-0793 | metric details / tool: present | researcher | metric details / tool | product | research | 1 | MG-287, MG-273, MG-264 |
| CAP-0794 | mg_ledger output: create | researcher | mg_ledger output | product | research | 1 | - |
| CAP-0795 | mg_ledger output / research: create | researcher | mg_ledger output / research | product | research | 1 | - |
| CAP-0796 | mg_ledger output / spec: create | researcher | mg_ledger output / spec | product | research | 1 | - |
| CAP-0797 | mgl diagnostics / error: create | researcher | mgl diagnostics / error | product | research | 1 | MG-739, MG-1023, MG-290, MG-701 |
| CAP-0798 | mgl diagnostics / error: track | researcher | mgl diagnostics / error | product | eng | 1 | MG-739, MG-1023, MG-290, MG-701 |
| CAP-0799 | mgl diagnostics / feasibility: create | researcher | mgl diagnostics / feasibility | product | research | 1 | MG-739, MG-1023, MG-290, MG-701 |
| CAP-0800 | mgl diagnostics / validation: measure | researcher | mgl diagnostics / validation | product | research | 1 | MG-739, MG-1023, MG-290, MG-701 |
| CAP-0801 | motif report: measure | researcher | motif report | product | research | 1 | - |
| CAP-0802 | motif report / recurrence: create | researcher | motif report / recurrence | product | research | 1 | - |
| CAP-0803 | motif report / recurrence: present | researcher | motif report / recurrence | product | research | 1 | - |
| CAP-0804 | note provenance: measure | researcher | note provenance | product | research | 1 | - |
| CAP-0805 | performance report / benchmark: measure | researcher | performance report / benchmark | product | research | 1 | - |
| CAP-0806 | performance report / benchmark: present | researcher | performance report / benchmark | product | research | 1 | - |
| CAP-0807 | plan fields / local: create | researcher | plan fields / local | product | research | 1 | - |
| CAP-0808 | plan fields / planting: plant | researcher | plan fields / planting | product | eng | 1 | - |
| CAP-0809 | portable archive / transfer: guard | researcher | portable archive / transfer | product | research | 1 | - |
| CAP-0810 | reference list check report: cross | researcher | reference list check report | product | research | 1 | - |
| CAP-0811 | replay report / equiv: interact | researcher | replay report / equiv | product | research | 1 | - |
| CAP-0812 | replay report / equiv: present | researcher | replay report / equiv | product | research | 1 | - |
| CAP-0813 | replay report / equivalence: interact | researcher | replay report / equivalence | product | research | 1 | - |
| CAP-0814 | research record / citation: guard | researcher | research record / citation | product | research | 2 | MG-663, MG-820, MG-1129, MG-1048 |
| CAP-0815 | research record / citation: present | researcher | research record / citation | product | research | 1 | MG-663, MG-820, MG-1129, MG-1048 |
| CAP-0816 | research record / manuscript: guard | researcher | research record / manuscript | product | research | 1 | MG-663, MG-820, MG-1129, MG-1048 |
| CAP-0817 | research record / rc1: measure | researcher | research record / rc1 | product | research | 1 | MG-663, MG-820, MG-1129, MG-1048 |
| CAP-0818 | research record / readiness: run | researcher | research record / readiness | product | research | 1 | MG-663, MG-820, MG-1129, MG-1048 |
| CAP-0819 | revision history / edit: measure | researcher | revision history / edit | product | research | 1 | - |
| CAP-0820 | studio screen: measure | researcher | studio screen | product | eng | 1 | MG-774 |
| CAP-0821 | user documentation / route: present | researcher | user documentation / route | product | research | 1 | MG-787 |
| CAP-0822 | user documentation / songwriter: create | researcher | user documentation / songwriter | product | research | 1 | MG-787 |
| CAP-0823 | adherence report: guard | system | adherence report | product | research | 1 | - |
| CAP-0824 | adherence report: measure | system | adherence report | product | eng | 1 | MG-783, MG-1062, MG-668 |
| CAP-0825 | adherence report: present | system | adherence report | product | research | 1 | MG-783, MG-1062, MG-668 |
| CAP-0826 | adherence report / brief: present | system | adherence report / brief | product | research | 1 | MG-783, MG-1062, MG-668 |
| CAP-0827 | adherence report / genre: measure | system | adherence report / genre | product | research | 1 | - |
| CAP-0828 | adherence report / mgl: create | system | adherence report / mgl | product | research | 1 | - |
| CAP-0829 | adherence report / plan: guard | system | adherence report / plan | product | research | 3 | - |
| CAP-0830 | adherence report / realisation: present | system | adherence report / realisation | product | research | 1 | MG-783, MG-1062, MG-668 |
| CAP-0831 | album screen / bible: guard | system | album screen / bible | product | research | 1 | MG-630, MG-1111 |
| CAP-0832 | album screen / check: present | system | album screen / check | product | eng | 1 | MG-630, MG-1111 |
| CAP-0833 | album screen / classic: present | system | album screen / classic | product | research | 1 | MG-630, MG-1111 |
| CAP-0834 | album screen / plan: present | system | album screen / plan | product | research | 1 | MG-630, MG-1111 |
| CAP-0835 | candidate chooser: persist | system | candidate chooser | product | eng | 1 | MG-339, MG-673 |
| CAP-0836 | candidate chooser / inbox: guard | system | candidate chooser / inbox | product | eng | 1 | MG-339, MG-673 |
| CAP-0837 | candidate chooser / lab: create | system | candidate chooser / lab | product | research | 2 | MG-085, MG-414, MG-356, MG-1059, MG-214 |
| CAP-0838 | candidate chooser / lab: guard | system | candidate chooser / lab | product | research | 1 | MG-339, MG-673 |
| CAP-0839 | candidate chooser / ranking: measure | system | candidate chooser / ranking | product | research | 1 | MG-085, MG-414, MG-356, MG-1059, MG-214 |
| CAP-0840 | candidate chooser / ranking: persist | system | candidate chooser / ranking | product | research | 1 | MG-085, MG-414, MG-356, MG-1059, MG-214 |
| CAP-0841 | candidate chooser / ranking: re | system | candidate chooser / ranking | product | research | 1 | MG-339, MG-673 |
| CAP-0842 | candidate chooser / selection: present | system | candidate chooser / selection | product | research | 1 | MG-339, MG-673 |
| CAP-0843 | candidate chooser / store: persist | system | candidate chooser / store | product | research | 1 | MG-339, MG-673 |
| CAP-0844 | cli command output / analyze: guard | system | cli command output / analyze | product | eng | 2 | - |
| CAP-0845 | cli command output / analyze: measure | system | cli command output / analyze | product | eng | 2 | - |
| CAP-0846 | cli command output / diagnose: present | system | cli command output / diagnose | product | eng | 1 | - |
| CAP-0847 | control response report / bench: guard | system | control response report / bench | product | research | 1 | MG-1040, MG-784, MG-1063 |
| CAP-0848 | critique findings: guard | system | critique findings | product | eng | 1 | MG-621, MG-453, MG-803 |
| CAP-0849 | critique findings: interact | system | critique findings | product | eng | 1 | MG-219 |
| CAP-0850 | critique findings: persist | system | critique findings | product | eng | 1 | MG-219 |
| CAP-0851 | critique findings: present | system | critique findings | product | eng | 2 | MG-742, MG-272, MG-247, MG-374 |
| CAP-0852 | critique findings / critic: guard | system | critique findings / critic | product | research | 2 | MG-621, MG-453, MG-803 |
| CAP-0853 | critique findings / critic: measure | system | critique findings / critic | product | research | 2 | MG-621, MG-453, MG-803 |
| CAP-0854 | critique findings / critic: present | system | critique findings / critic | product | research | 1 | MG-742, MG-272, MG-247, MG-374 |
| CAP-0855 | critique findings / finding: attach | system | critique findings / finding | product | eng | 1 | MG-621, MG-453, MG-803 |
| CAP-0856 | critique findings / finding: guard | system | critique findings / finding | product | research | 1 | MG-219 |
| CAP-0857 | critique findings / fitness: guard | system | critique findings / fitness | product | research | 1 | MG-621, MG-453, MG-803 |
| CAP-0858 | critique findings / loop: guard | system | critique findings / loop | product | research | 1 | MG-219 |
| CAP-0859 | daw roundtrip report / catalog: present | system | daw roundtrip report / catalog | product | research | 1 | MG-014 |
| CAP-0860 | daw roundtrip report / loss: measure | system | daw roundtrip report / loss | product | research | 1 | MG-014 |
| CAP-0861 | experiment record: measure | system | experiment record | product | research | 1 | MG-1147, MG-1059, MG-1134 |
| CAP-0862 | experiment record: persist | system | experiment record | product | research | 2 | MG-806, MG-625 |
| CAP-0863 | experiment record: present | system | experiment record | product | research | 3 | MG-1147, MG-1059, MG-1134 |
| CAP-0864 | experiment record / artifact: interact | system | experiment record / artifact | product | research | 1 | MG-806, MG-625 |
| CAP-0865 | experiment record / artifact: persist | system | experiment record / artifact | product | research | 1 | MG-1079 |
| CAP-0866 | experiment record / attempt: guard | system | experiment record / attempt | product | eng | 1 | MG-739, MG-1098, MG-367, MG-053 |
| CAP-0867 | experiment record / attempt: interact | system | experiment record / attempt | product | research | 1 | MG-806, MG-625 |
| CAP-0868 | experiment record / attempt: persist | system | experiment record / attempt | product | research | 4 | MG-931, MG-944, MG-633 |
| CAP-0869 | experiment record / batch: present | system | experiment record / batch | product | research | 2 | MG-739, MG-1098, MG-367, MG-053 |
| CAP-0870 | experiment record / cells: guard | system | experiment record / cells | product | research | 2 | MG-1079 |
| CAP-0871 | experiment record / corpus: guard | system | experiment record / corpus | product | research | 1 | MG-739, MG-1098, MG-367, MG-053 |
| CAP-0872 | experiment record / discovery: guard | system | experiment record / discovery | product | research | 2 | MG-761 |
| CAP-0873 | experiment record / driver: guard | system | experiment record / driver | product | research | 1 | MG-611, MG-782 |
| CAP-0874 | experiment record / driver: persist | system | experiment record / driver | product | research | 1 | MG-1147, MG-1059, MG-1134 |
| CAP-0875 | experiment record / evidence: interact | system | experiment record / evidence | product | research | 2 | MG-739, MG-1098, MG-367, MG-053 |
| CAP-0876 | experiment record / in: create | system | experiment record / in | product | research | 1 | MG-611, MG-782 |
| CAP-0877 | experiment record / index: persist | system | experiment record / index | product | research | 1 | MG-1079 |
| CAP-0878 | experiment record / local: persist | system | experiment record / local | product | research | 1 | MG-931, MG-944, MG-633 |
| CAP-0879 | experiment record / mg: create | system | experiment record / mg | product | research | 1 | MG-761 |
| CAP-0880 | experiment record / mg: guard | system | experiment record / mg | product | research | 1 | MG-1079 |
| CAP-0881 | experiment record / mg: interact | system | experiment record / mg | product | research | 1 | MG-806, MG-625 |
| CAP-0882 | experiment record / mg: persist | system | experiment record / mg | product | research | 2 | MG-1147, MG-1059, MG-1134 |
| CAP-0883 | experiment record / run: guard | system | experiment record / run | product | research | 2 | MG-611, MG-782 |
| CAP-0884 | experiment record / run: interact | system | experiment record / run | product | research | 1 | MG-611, MG-782 |
| CAP-0885 | experiment record / run: measure | system | experiment record / run | product | research | 2 | MG-611, MG-782 |
| CAP-0886 | experiment record / run: persist | system | experiment record / run | product | research | 4 | MG-806, MG-625 |
| CAP-0887 | experiment record / runner: guard | system | experiment record / runner | product | eng | 1 | MG-761 |
| CAP-0888 | experiment record / runner: persist | system | experiment record / runner | product | joint | 3 | MG-1147, MG-1059, MG-1134 |
| CAP-0889 | experiment record / stage: create | system | experiment record / stage | product | research | 1 | MG-611, MG-782 |
| CAP-0890 | experiment record / step: persist | system | experiment record / step | product | research | 1 | MG-931, MG-944, MG-633 |
| CAP-0891 | experiment report / comparison: guard | system | experiment report / comparison | product | eng | 1 | MG-705, MG-679, MG-1158, MG-287, MG-1047 |
| CAP-0892 | experiment report / judge: guard | system | experiment report / judge | product | research | 1 | MG-749 |
| CAP-0893 | experiment report / judge: measure | system | experiment report / judge | product | eng | 1 | MG-749 |
| CAP-0894 | experiment report / judge: persist | system | experiment report / judge | product | eng | 1 | MG-705, MG-679, MG-1158, MG-287, MG-1047 |
| CAP-0895 | experiment report / judge: present | system | experiment report / judge | product | eng | 1 | MG-705, MG-679, MG-1158, MG-287, MG-1047 |
| CAP-0896 | experiment report / package: guard | system | experiment report / package | product | eng | 1 | MG-705, MG-679, MG-1158, MG-287, MG-1047 |
| CAP-0897 | experiment report / preflight: guard | system | experiment report / preflight | product | research | 1 | MG-749 |
| CAP-0898 | experiment report / study: persist | system | experiment report / study | product | research | 1 | MG-749 |
| CAP-0899 | export screen: create | system | export screen | product | eng | 1 | MG-1039, MG-245 |
| CAP-0900 | export screen / exported: interact | system | export screen / exported | product | research | 1 | MG-1134 |
| CAP-0901 | export screen / exported: persist | system | export screen / exported | product | research | 1 | MG-1134 |
| CAP-0902 | export screen / exported: present | system | export screen / exported | product | research | 1 | MG-830, MG-894, MG-653 |
| CAP-0903 | export screen / mgl: present | system | export screen / mgl | product | research | 1 | MG-1134 |
| CAP-0904 | export screen / midi: persist | system | export screen / midi | product | research | 1 | MG-1039, MG-245 |
| CAP-0905 | export screen / musicxml: persist | system | export screen / musicxml | product | research | 2 | MG-1039, MG-245 |
| CAP-0906 | export screen / smf: guard | system | export screen / smf | product | research | 1 | MG-245, MG-526, MG-516, MG-1041 |
| CAP-0907 | export screen / song: create | system | export screen / song | product | eng | 2 | MG-245, MG-526, MG-516, MG-1041 |
| CAP-0908 | export screen / song: guard | system | export screen / song | product | eng | 1 | MG-1039, MG-245 |
| CAP-0909 | export screen / song: measure | system | export screen / song | product | eng | 1 | MG-245, MG-526, MG-516, MG-1041 |
| CAP-0910 | export screen / song: persist | system | export screen / song | product | joint | 6 | MG-830, MG-894, MG-653 |
| CAP-0911 | export_report.json: present | system | export_report.json | product | research | 1 | - |
| CAP-0912 | export_report.json / midi: present | system | export_report.json / midi | product | research | 1 | - |
| CAP-0913 | export_report.json / musicxml: measure | system | export_report.json / musicxml | product | research | 1 | - |
| CAP-0914 | export_report.json / structure: guard | system | export_report.json / structure | product | research | 1 | - |
| CAP-0915 | export_report.json / write: interact | system | export_report.json / write | product | eng | 1 | - |
| CAP-0916 | failed plan cell record: persist | system | failed plan cell record | product | research | 1 | - |
| CAP-0917 | form analysis: measure | system | form analysis | product | eng | 1 | MG-266, MG-589, MG-052 |
| CAP-0918 | form analysis / audit: guard | system | form analysis / audit | product | research | 1 | MG-807 |
| CAP-0919 | form analysis / brief: guard | system | form analysis / brief | product | research | 1 | MG-807 |
| CAP-0920 | form analysis / generated: interact | system | form analysis / generated | product | research | 1 | MG-266, MG-589, MG-052 |
| CAP-0921 | form analysis / mgl: create | system | form analysis / mgl | product | research | 1 | MG-807 |
| CAP-0922 | form analysis / performed: create | system | form analysis / performed | product | research | 1 | MG-266, MG-589, MG-052 |
| CAP-0923 | form analysis / phrase: guard | system | form analysis / phrase | product | research | 1 | MG-807 |
| CAP-0924 | form analysis / realised: create | system | form analysis / realised | product | research | 1 | MG-703, MG-245, MG-011, MG-807 |
| CAP-0925 | form analysis / realised: express | system | form analysis / realised | product | research | 1 | MG-266, MG-589, MG-052 |
| CAP-0926 | form analysis / recurrence: guard | system | form analysis / recurrence | product | research | 1 | MG-807 |
| CAP-0927 | form analysis / repetition: guard | system | form analysis / repetition | product | research | 1 | MG-807 |
| CAP-0928 | form analysis / repetition: measure | system | form analysis / repetition | product | research | 1 | MG-703, MG-245, MG-011, MG-807 |
| CAP-0929 | form analysis / return: interact | system | form analysis / return | product | research | 1 | MG-620, MG-688, MG-920, MG-917 |
| CAP-0930 | form analysis / section: interact | system | form analysis / section | product | eng | 1 | MG-266, MG-589, MG-052 |
| CAP-0931 | form analysis / section: persist | system | form analysis / section | product | research | 1 | MG-266, MG-589, MG-052 |
| CAP-0932 | form analysis / section: present | system | form analysis / section | product | eng | 2 | MG-620, MG-688, MG-920, MG-917 |
| CAP-0933 | form analysis / spec: measure | system | form analysis / spec | product | research | 1 | MG-807 |
| CAP-0934 | form analysis / structure: measure | system | form analysis / structure | product | joint | 2 | MG-266, MG-589, MG-052 |
| CAP-0935 | form analysis / value: present | system | form analysis / value | product | research | 1 | MG-620, MG-688, MG-920, MG-917 |
| CAP-0936 | form analysis / value: round | system | form analysis / value | product | research | 1 | MG-703, MG-245, MG-011, MG-807 |
| CAP-0937 | generator output: create | system | generator output | product | joint | 3 | MG-264, MG-635, MG-1063, MG-207 |
| CAP-0938 | generator output: measure | system | generator output | product | eng | 1 | MG-079, MG-620, MG-783, MG-621 |
| CAP-0939 | generator output: present | system | generator output | product | eng | 1 | MG-884, MG-715 |
| CAP-0940 | generator output / bar: present | system | generator output / bar | product | research | 1 | MG-638, MG-617 |
| CAP-0941 | generator output / diagnose: measure | system | generator output / diagnose | product | research | 1 | MG-036, MG-607 |
| CAP-0942 | generator output / drum: create | system | generator output / drum | product | joint | 5 | MG-264, MG-635, MG-1063, MG-207 |
| CAP-0943 | generator output / engine: guard | system | generator output / engine | product | research | 1 | MG-884, MG-715 |
| CAP-0944 | generator output / engine: present | system | generator output / engine | product | research | 1 | MG-638, MG-617 |
| CAP-0945 | generator output / evolve: guard | system | generator output / evolve | product | eng | 1 | MG-036, MG-607 |
| CAP-0946 | generator output / evolve: raise | system | generator output / evolve | product | research | 1 | MG-079, MG-620, MG-783, MG-621 |
| CAP-0947 | generator output / generated: guard | system | generator output / generated | product | research | 1 | MG-638, MG-617 |
| CAP-0948 | generator output / lead: create | system | generator output / lead | product | joint | 2 | MG-264, MG-635, MG-1063, MG-207 |
| CAP-0949 | generator output / machine: persist | system | generator output / machine | product | research | 1 | MG-638, MG-617 |
| CAP-0950 | generator output / math: create | system | generator output / math | product | research | 1 | MG-638, MG-617 |
| CAP-0951 | generator output / melody: interact | system | generator output / melody | product | research | 1 | MG-036, MG-607 |
| CAP-0952 | generator output / per: guard | system | generator output / per | product | research | 1 | MG-884, MG-715 |
| CAP-0953 | generator output / per: present | system | generator output / per | product | research | 1 | MG-079, MG-620, MG-783, MG-621 |
| CAP-0954 | generator output / revised: persist | system | generator output / revised | product | research | 1 | MG-638, MG-617 |
| CAP-0955 | generator output / rule: interact | system | generator output / rule | product | research | 1 | MG-638, MG-617 |
| CAP-0956 | generator output / rule: present | system | generator output / rule | product | research | 1 | MG-884, MG-715 |
| CAP-0957 | generator output / search: present | system | generator output / search | product | research | 1 | MG-079, MG-620, MG-783, MG-621 |
| CAP-0958 | governed report hash: persist | system | governed report hash | product | research | 1 | - |
| CAP-0959 | hard field check report: guard | system | hard field check report | product | research | 1 | - |
| CAP-0960 | harmony analysis report / cadence: create | system | harmony analysis report / cadence | product | research | 1 | MG-623, MG-621 |
| CAP-0961 | harmony analysis report / cadence: guard | system | harmony analysis report / cadence | product | joint | 2 | MG-623, MG-621 |
| CAP-0962 | harmony analysis report / cadence: measure | system | harmony analysis report / cadence | product | joint | 3 | MG-623, MG-621 |
| CAP-0963 | harmony analysis report / cadence: present | system | harmony analysis report / cadence | product | eng | 2 | MG-646, MG-733, MG-615, MG-1108 |
| CAP-0964 | harmony analysis report / chord: create | system | harmony analysis report / chord | product | research | 1 | MG-617, MG-668 |
| CAP-0965 | harmony analysis report / chord: measure | system | harmony analysis report / chord | product | research | 4 | MG-1106, MG-621, MG-189, MG-079 |
| CAP-0966 | harmony analysis report / chord: persist | system | harmony analysis report / chord | product | research | 1 | MG-617, MG-668 |
| CAP-0967 | harmony analysis report / chord: present | system | harmony analysis report / chord | product | eng | 1 | MG-646, MG-733, MG-615, MG-1108 |
| CAP-0968 | harmony analysis report / counterpoint: create | system | harmony analysis report / counterpoint | product | research | 1 | MG-1106, MG-621, MG-189, MG-079 |
| CAP-0969 | harmony analysis report / drum: measure | system | harmony analysis report / drum | product | eng | 1 | MG-621, MG-666, MG-646 |
| CAP-0970 | harmony analysis report / key: persist | system | harmony analysis report / key | product | research | 1 | MG-1106, MG-621, MG-189, MG-079 |
| CAP-0971 | harmony analysis report / key: present | system | harmony analysis report / key | product | eng | 1 | MG-733 |
| CAP-0972 | harmony analysis report / melody: create | system | harmony analysis report / melody | product | research | 1 | MG-623, MG-621 |
| CAP-0973 | harmony analysis report / melody: measure | system | harmony analysis report / melody | product | eng | 1 | MG-617, MG-668 |
| CAP-0974 | harmony analysis report / melody: present | system | harmony analysis report / melody | product | research | 1 | MG-621, MG-666, MG-646 |
| CAP-0975 | harmony analysis report / notes: present | system | harmony analysis report / notes | product | research | 2 | MG-733 |
| CAP-0976 | harmony analysis report / pitch: measure | system | harmony analysis report / pitch | product | eng | 1 | MG-261 |
| CAP-0977 | harmony analysis report / pitch: present | system | harmony analysis report / pitch | product | eng | 1 | MG-733 |
| CAP-0978 | harmony analysis report / plan: create | system | harmony analysis report / plan | product | eng | 1 | MG-1106, MG-621, MG-189, MG-079 |
| CAP-0979 | harmony analysis report / progression: measure | system | harmony analysis report / progression | product | eng | 1 | MG-261 |
| CAP-0980 | harmony analysis report / realised: measure | system | harmony analysis report / realised | product | research | 1 | MG-1106, MG-621, MG-189, MG-079 |
| CAP-0981 | harmony analysis report / realised: present | system | harmony analysis report / realised | product | research | 1 | MG-733 |
| CAP-0982 | harmony analysis report / register: present | system | harmony analysis report / register | product | research | 1 | MG-621, MG-666, MG-646 |
| CAP-0983 | harmony analysis report / scale: create | system | harmony analysis report / scale | product | eng | 1 | MG-623, MG-621 |
| CAP-0984 | harmony analysis report / scale: interact | system | harmony analysis report / scale | product | research | 1 | MG-1106, MG-621, MG-189, MG-079 |
| CAP-0985 | harmony analysis report / search: interact | system | harmony analysis report / search | product | research | 1 | MG-623, MG-621 |
| CAP-0986 | harmony analysis report / voice: interact | system | harmony analysis report / voice | product | eng | 1 | MG-646, MG-733, MG-615, MG-1108 |
| CAP-0987 | harmony analysis report / voice: measure | system | harmony analysis report / voice | product | joint | 2 | MG-617, MG-668 |
| CAP-0988 | harmony analysis report / voice: track | system | harmony analysis report / voice | product | eng | 2 | MG-733 |
| CAP-0989 | import preview / track: persist | system | import preview / track | product | research | 1 | MG-014, MG-876, MG-1039, MG-665, MG-1038 |
| CAP-0990 | lab check report / canonical: persist | system | lab check report / canonical | product | research | 1 | - |
| CAP-0991 | lab check report / contract: guard | system | lab check report / contract | product | eng | 1 | - |
| CAP-0992 | lab check report / effective: measure | system | lab check report / effective | product | research | 1 | - |
| CAP-0993 | lab check report / fuzz: guard | system | lab check report / fuzz | product | research | 1 | MG-023, MG-453, MG-082, MG-1066 |
| CAP-0994 | lab check report / initial: guard | system | lab check report / initial | product | research | 1 | MG-023, MG-453, MG-082, MG-1066 |
| CAP-0995 | lab check report / input: measure | system | lab check report / input | product | research | 1 | - |
| CAP-0996 | lab check report / mcp: persist | system | lab check report / mcp | product | research | 1 | MG-023, MG-453, MG-082, MG-1066 |
| CAP-0997 | lab check report / qualified: guard | system | lab check report / qualified | product | research | 1 | MG-023, MG-453, MG-082, MG-1066 |
| CAP-0998 | lab check report / sealing: guard | system | lab check report / sealing | product | research | 1 | MG-023, MG-453, MG-082, MG-1066 |
| CAP-0999 | lab check report / sqlite: persist | system | lab check report / sqlite | product | research | 1 | - |
| CAP-1000 | lab check report / statistics: create | system | lab check report / statistics | product | research | 2 | MG-023, MG-453, MG-082, MG-1066 |
| CAP-1001 | lab check report / tests: persist | system | lab check report / tests | product | research | 1 | - |
| CAP-1002 | lab check report / tolerance: persist | system | lab check report / tolerance | product | research | 1 | - |
| CAP-1003 | lab rank output: persist | system | lab rank output | product | research | 2 | MG-150, MG-091, MG-1054, MG-287 |
| CAP-1004 | lab rank output: present | system | lab rank output | product | eng | 1 | MG-150, MG-091, MG-1054, MG-287 |
| CAP-1005 | lab rank output: resolve | system | lab rank output | product | eng | 1 | MG-150, MG-091, MG-1054, MG-287 |
| CAP-1006 | lab rank output / harness: present | system | lab rank output / harness | product | research | 1 | MG-661 |
| CAP-1007 | lab rank output / hook-ranking: measure | system | lab rank output / hook-ranking | product | eng | 1 | MG-661 |
| CAP-1008 | lab rank output / pareto: measure | system | lab rank output / pareto | product | research | 1 | MG-661 |
| CAP-1009 | lab rank output / pareto: persist | system | lab rank output / pareto | product | research | 1 | MG-661 |
| CAP-1010 | lab rank output / ranking: present | system | lab rank output / ranking | product | research | 1 | MG-150, MG-091, MG-1054, MG-287 |
| CAP-1011 | lab rank output / strategy: persist | system | lab rank output / strategy | product | research | 1 | MG-661 |
| CAP-1012 | lab rank output / strategy: present | system | lab rank output / strategy | product | research | 1 | MG-661 |
| CAP-1013 | mcp tool reply / collision: screen | system | mcp tool reply / collision | product | research | 1 | MG-191, MG-198 |
| CAP-1014 | mcp tool reply / link: guard | system | mcp tool reply / link | product | research | 1 | MG-191, MG-198 |
| CAP-1015 | mcp tool reply / loop: guard | system | mcp tool reply / loop | product | research | 1 | MG-191, MG-198 |
| CAP-1016 | mcp tool reply / midigenesis: guard | system | mcp tool reply / midigenesis | product | research | 1 | MG-191, MG-198 |
| CAP-1017 | mcp tool reply / multiverse: create | system | mcp tool reply / multiverse | product | research | 1 | MG-191, MG-198 |
| CAP-1018 | mcp tool reply / tools: create | system | mcp tool reply / tools | product | research | 1 | MG-191, MG-198 |
| CAP-1019 | merge report / merged: guard | system | merge report / merged | product | research | 1 | MG-346, MG-560, MG-385, MG-384 |
| CAP-1020 | merge report / merged: recheck | system | merge report / merged | product | research | 1 | MG-346, MG-560, MG-385, MG-384 |
| CAP-1021 | merge report / proposal: guard | system | merge report / proposal | product | research | 1 | MG-346, MG-560, MG-385, MG-384 |
| CAP-1022 | metric catalog: create | system | metric catalog | product | research | 2 | - |
| CAP-1023 | metric catalog / calibrated: measure | system | metric catalog / calibrated | product | research | 1 | - |
| CAP-1024 | metric catalog / implementations: resolve | system | metric catalog / implementations | product | research | 1 | MG-788, MG-1107 |
| CAP-1025 | metric catalog / registry: create | system | metric catalog / registry | product | research | 2 | - |
| CAP-1026 | metric catalog / registry: interact | system | metric catalog / registry | product | research | 1 | MG-788, MG-1107 |
| CAP-1027 | metric catalog / registry: present | system | metric catalog / registry | product | research | 1 | MG-788, MG-1107 |
| CAP-1028 | metric catalog / renderer: interact | system | metric catalog / renderer | product | research | 1 | MG-788, MG-1107 |
| CAP-1029 | metric catalog / style: measure | system | metric catalog / style | product | research | 1 | - |
| CAP-1030 | metric details: measure | system | metric details | product | eng | 2 | MG-886 |
| CAP-1031 | metric details: persist | system | metric details | product | eng | 1 | MG-886 |
| CAP-1032 | metric details: present | system | metric details | product | joint | 7 | MG-885, MG-441, MG-266, MG-082, MG-807 |
| CAP-1033 | metric details / agreement: present | system | metric details / agreement | product | research | 1 | MG-733, MG-258, MG-555, MG-687, MG-619 |
| CAP-1034 | metric details / analysis: create | system | metric details / analysis | product | research | 1 | MG-807, MG-733, MG-083, MG-204 |
| CAP-1035 | metric details / analysis: interact | system | metric details / analysis | product | research | 2 | MG-886 |
| CAP-1036 | metric details / analysis: present | system | metric details / analysis | product | research | 2 | MG-733, MG-258, MG-555, MG-687, MG-619 |
| CAP-1037 | metric details / analyzer: measure | system | metric details / analyzer | product | research | 1 | MG-080, MG-623, MG-807 |
| CAP-1038 | metric details / articulation: interact | system | metric details / articulation | product | eng | 1 | MG-733, MG-258, MG-555, MG-687, MG-619 |
| CAP-1039 | metric details / closing: measure | system | metric details / closing | product | eng | 1 | MG-080, MG-623, MG-807 |
| CAP-1040 | metric details / comparison: present | system | metric details / comparison | product | research | 1 | MG-031, MG-513, MG-736, MG-730 |
| CAP-1041 | metric details / confidence: measure | system | metric details / confidence | product | research | 1 | MG-1129, MG-401, MG-498 |
| CAP-1042 | metric details / confidence: persist | system | metric details / confidence | product | research | 2 | MG-1129, MG-401, MG-498 |
| CAP-1043 | metric details / cross: present | system | metric details / cross | product | joint | 3 | MG-031, MG-513, MG-736, MG-730 |
| CAP-1044 | metric details / density: guard | system | metric details / density | product | eng | 1 | MG-807, MG-733, MG-083, MG-204 |
| CAP-1045 | metric details / density: present | system | metric details / density | product | eng | 1 | MG-031, MG-513, MG-736, MG-730 |
| CAP-1046 | metric details / dissonance: measure | system | metric details / dissonance | product | eng | 1 | MG-885, MG-441, MG-266, MG-082, MG-807 |
| CAP-1047 | metric details / dynamics: interact | system | metric details / dynamics | product | eng | 1 | MG-733, MG-258, MG-555, MG-687, MG-619 |
| CAP-1048 | metric details / empty: guard | system | metric details / empty | product | eng | 1 | MG-807, MG-733, MG-083, MG-204 |
| CAP-1049 | metric details / evaluate: measure | system | metric details / evaluate | product | eng | 5 | MG-886 |
| CAP-1050 | metric details / evaluate: present | system | metric details / evaluate | product | joint | 7 | MG-885, MG-441, MG-266, MG-082, MG-807 |
| CAP-1051 | metric details / evaluate: re | system | metric details / evaluate | product | research | 1 | MG-1129, MG-401, MG-498 |
| CAP-1052 | metric details / experiment: present | system | metric details / experiment | product | research | 1 | MG-667, MG-258, MG-550, MG-495, MG-085 |
| CAP-1053 | metric details / final: guard | system | metric details / final | product | eng | 1 | MG-667, MG-258, MG-550, MG-495, MG-085 |
| CAP-1054 | metric details / hard: guard | system | metric details / hard | product | research | 1 | MG-807, MG-733, MG-083, MG-204 |
| CAP-1055 | metric details / mg: persist | system | metric details / mg | product | research | 1 | MG-1129, MG-401, MG-498 |
| CAP-1056 | metric details / parallel: guard | system | metric details / parallel | product | eng | 1 | MG-886 |
| CAP-1057 | metric details / part: guard | system | metric details / part | product | research | 3 | MG-886 |
| CAP-1058 | metric details / register: create | system | metric details / register | product | eng | 1 | MG-885, MG-441, MG-266, MG-082, MG-807 |
| CAP-1059 | metric details / registration: guard | system | metric details / registration | product | research | 1 | MG-1129, MG-401, MG-498 |
| CAP-1060 | metric details / resolution: present | system | metric details / resolution | product | eng | 1 | MG-667, MG-258, MG-550, MG-495, MG-085 |
| CAP-1061 | metric details / role: interact | system | metric details / role | product | eng | 1 | MG-080, MG-623, MG-807 |
| CAP-1062 | metric details / role: persist | system | metric details / role | product | research | 1 | MG-807 |
| CAP-1063 | metric details / round: persist | system | metric details / round | product | research | 1 | MG-080, MG-623, MG-807 |
| CAP-1064 | metric details / timing: create | system | metric details / timing | product | eng | 1 | MG-885, MG-441, MG-266, MG-082, MG-807 |
| CAP-1065 | metric details / unresolved: guard | system | metric details / unresolved | product | eng | 1 | MG-886 |
| CAP-1066 | metric details / velocity: measure | system | metric details / velocity | product | eng | 1 | MG-137, MG-264, MG-261, MG-253, MG-733 |
| CAP-1067 | mg_ledger output: create | system | mg_ledger output | product | research | 1 | - |
| CAP-1068 | mg_ledger output: present | system | mg_ledger output | product | research | 1 | - |
| CAP-1069 | mgl diagnostics: create | system | mgl diagnostics | product | research | 1 | - |
| CAP-1070 | mgl diagnostics / analysis: create | system | mgl diagnostics / analysis | product | research | 1 | - |
| CAP-1071 | mgl diagnostics / compile: guard | system | mgl diagnostics / compile | product | research | 3 | - |
| CAP-1072 | mgl diagnostics / compile: persist | system | mgl diagnostics / compile | product | research | 1 | MG-173 |
| CAP-1073 | mgl diagnostics / compiled: persist | system | mgl diagnostics / compiled | product | eng | 1 | - |
| CAP-1074 | mgl diagnostics / compiled: present | system | mgl diagnostics / compiled | product | research | 1 | MG-173 |
| CAP-1075 | mgl diagnostics / compiler: guard | system | mgl diagnostics / compiler | product | research | 1 | - |
| CAP-1076 | mgl diagnostics / degeneracy: present | system | mgl diagnostics / degeneracy | product | research | 1 | MG-173 |
| CAP-1077 | mgl diagnostics / docs: present | system | mgl diagnostics / docs | product | research | 1 | MG-157 |
| CAP-1078 | mgl diagnostics / error: guard | system | mgl diagnostics / error | product | eng | 2 | MG-173 |
| CAP-1079 | mgl diagnostics / generated: interact | system | mgl diagnostics / generated | product | research | 1 | - |
| CAP-1080 | mgl diagnostics / lint: create | system | mgl diagnostics / lint | product | eng | 1 | - |
| CAP-1081 | mgl diagnostics / lint: guard | system | mgl diagnostics / lint | product | research | 1 | MG-157 |
| CAP-1082 | mgl diagnostics / mg: guard | system | mgl diagnostics / mg | product | research | 1 | MG-157 |
| CAP-1083 | mgl diagnostics / orchestration: guard | system | mgl diagnostics / orchestration | product | research | 1 | - |
| CAP-1084 | mgl diagnostics / orchestration: present | system | mgl diagnostics / orchestration | product | research | 1 | MG-157 |
| CAP-1085 | mgl diagnostics / role: interact | system | mgl diagnostics / role | product | research | 1 | - |
| CAP-1086 | mgl diagnostics / style: create | system | mgl diagnostics / style | product | research | 1 | - |
| CAP-1087 | mgl diagnostics / validation: guard | system | mgl diagnostics / validation | product | research | 1 | MG-157 |
| CAP-1088 | mgl diagnostics / validation: persist | system | mgl diagnostics / validation | product | research | 1 | MG-173 |
| CAP-1089 | mgl diagnostics / validator: guard | system | mgl diagnostics / validator | product | research | 1 | MG-157 |
| CAP-1090 | motif report: suggest | system | motif report | product | eng | 2 | MG-630 |
| CAP-1091 | motif report / development: present | system | motif report / development | product | research | 1 | MG-630 |
| CAP-1092 | motif report / hook-metrics: measure | system | motif report / hook-metrics | product | research | 1 | MG-623, MG-615, MG-266, MG-703 |
| CAP-1093 | motif report / match: guard | system | motif report / match | product | eng | 1 | MG-623, MG-615, MG-266, MG-703 |
| CAP-1094 | motif report / plan: present | system | motif report / plan | product | research | 1 | MG-630 |
| CAP-1095 | motif report / realisation: measure | system | motif report / realisation | product | research | 1 | MG-623, MG-615, MG-266, MG-703 |
| CAP-1096 | motif report / recurrence: interact | system | motif report / recurrence | product | research | 1 | MG-630 |
| CAP-1097 | motif report / recurrence: measure | system | motif report / recurrence | product | research | 1 | MG-680, MG-703, MG-1070, MG-049, MG-615 |
| CAP-1098 | motif report / recurrence: present | system | motif report / recurrence | product | research | 1 | MG-630 |
| CAP-1099 | name check: measure | system | name check | product | eng | 1 | - |
| CAP-1100 | note provenance: create | system | note provenance | product | research | 1 | MG-817, MG-064, MG-082, MG-042, MG-234 |
| CAP-1101 | note provenance / authorship: persist | system | note provenance / authorship | product | research | 1 | MG-1061, MG-787 |
| CAP-1102 | note provenance / cells: present | system | note provenance / cells | product | research | 1 | MG-471, MG-772, MG-645, MG-703, MG-378 |
| CAP-1103 | note provenance / classification: present | system | note provenance / classification | product | eng | 1 | MG-1061, MG-787 |
| CAP-1104 | note provenance / lineage: persist | system | note provenance / lineage | product | research | 1 | MG-1061, MG-787 |
| CAP-1105 | note provenance / reply: present | system | note provenance / reply | product | research | 1 | MG-471, MG-772, MG-645, MG-703, MG-378 |
| CAP-1106 | note provenance / revision: measure | system | note provenance / revision | product | research | 1 | MG-817, MG-064, MG-082, MG-042, MG-234 |
| CAP-1107 | note provenance / revision: present | system | note provenance / revision | product | eng | 1 | MG-817, MG-064, MG-082, MG-042, MG-234 |
| CAP-1108 | note provenance / song: present | system | note provenance / song | product | research | 1 | MG-471, MG-772, MG-645, MG-703, MG-378 |
| CAP-1109 | open result: guard | system | open result | product | eng | 2 | - |
| CAP-1110 | originality_screen.json: present | system | originality_screen.json | product | research | 1 | MG-045, MG-537, MG-792, MG-1110, MG-687 |
| CAP-1111 | originality_screen.json: screen | system | originality_screen.json | product | research | 2 | MG-792, MG-687, MG-703, MG-028, MG-493 |
| CAP-1112 | originality_screen.json / anti: present | system | originality_screen.json / anti | product | eng | 1 | MG-045, MG-537, MG-792, MG-1110, MG-687 |
| CAP-1113 | originality_screen.json / memorisation: screen | system | originality_screen.json / memorisation | product | research | 1 | MG-045, MG-537, MG-792, MG-1110, MG-687 |
| CAP-1114 | originality_screen.json / reference: guard | system | originality_screen.json / reference | product | research | 1 | MG-792, MG-687, MG-703, MG-028, MG-493 |
| CAP-1115 | originality_screen.json / reference: persist | system | originality_screen.json / reference | product | research | 1 | MG-792, MG-687, MG-703, MG-028, MG-493 |
| CAP-1116 | performance report / benchmark: measure | system | performance report / benchmark | product | research | 1 | - |
| CAP-1117 | piano roll screen: guard | system | piano roll screen | product | eng | 1 | MG-379, MG-845, MG-635 |
| CAP-1118 | piano roll screen: persist | system | piano roll screen | product | eng | 2 | MG-379, MG-845, MG-635 |
| CAP-1119 | plan fields / bar: persist | system | plan fields / bar | product | research | 1 | MG-211, MG-813, MG-664, MG-286, MG-439 |
| CAP-1120 | plan fields / failure: present | system | plan fields / failure | product | research | 1 | - |
| CAP-1121 | plan fields / fixed: create | system | plan fields / fixed | product | research | 1 | MG-211, MG-813, MG-664, MG-286, MG-439 |
| CAP-1122 | plan fields / in: interact | system | plan fields / in | product | research | 1 | - |
| CAP-1123 | plan fields / instrument: persist | system | plan fields / instrument | product | research | 1 | - |
| CAP-1124 | plan fields / instrument: update | system | plan fields / instrument | product | research | 1 | - |
| CAP-1125 | plan fields / lint: guard | system | plan fields / lint | product | research | 1 | MG-211, MG-813, MG-664, MG-286, MG-439 |
| CAP-1126 | plan fields / lint: measure | system | plan fields / lint | product | research | 1 | - |
| CAP-1127 | plan fields / llm: create | system | plan fields / llm | product | research | 1 | - |
| CAP-1128 | plan fields / mgl: interact | system | plan fields / mgl | product | research | 1 | - |
| CAP-1129 | plan fields / prompt: create | system | plan fields / prompt | product | research | 1 | - |
| CAP-1130 | plan fields / screening: measure | system | plan fields / screening | product | research | 1 | - |
| CAP-1131 | plan fields / song: interact | system | plan fields / song | product | research | 1 | - |
| CAP-1132 | plan fields / song: measure | system | plan fields / song | product | research | 1 | MG-211, MG-813, MG-664, MG-286, MG-439 |
| CAP-1133 | plan fields / tool: guard | system | plan fields / tool | product | research | 1 | - |
| CAP-1134 | plan fields / validation: guard | system | plan fields / validation | product | research | 1 | - |
| CAP-1135 | portable archive: persist | system | portable archive | product | research | 1 | - |
| CAP-1136 | portable archive / backup: create | system | portable archive / backup | product | eng | 1 | - |
| CAP-1137 | portable archive / backup: persist | system | portable archive / backup | product | eng | 2 | MG-661, MG-553 |
| CAP-1138 | portable archive / blob: interact | system | portable archive / blob | product | eng | 1 | - |
| CAP-1139 | portable archive / candidate: interact | system | portable archive / candidate | product | eng | 1 | MG-661, MG-553 |
| CAP-1140 | portable archive / math: create | system | portable archive / math | product | research | 1 | MG-661, MG-553 |
| CAP-1141 | portable archive / midi,: guard | system | portable archive / midi, | product | research | 1 | - |
| CAP-1142 | proposal screen: present | system | proposal screen | product | eng | 1 | MG-310, MG-688 |
| CAP-1143 | proposal screen / approval: guard | system | proposal screen / approval | product | research | 1 | MG-780, MG-362, MG-527, MG-391 |
| CAP-1144 | proposal screen / approvals: re | system | proposal screen / approvals | product | eng | 1 | MG-780, MG-362, MG-527, MG-391 |
| CAP-1145 | proposal screen / check: guard | system | proposal screen / check | product | eng | 2 | MG-310, MG-688 |
| CAP-1146 | proposal screen / expression: suggest | system | proposal screen / expression | product | research | 1 | MG-310, MG-688 |
| CAP-1147 | proposal screen / trace: measure | system | proposal screen / trace | product | eng | 1 | MG-310, MG-688 |
| CAP-1148 | refusal notice: present | system | refusal notice | product | eng | 1 | MG-1057, MG-1059 |
| CAP-1149 | release package / architecture: guard | system | release package / architecture | product | research | 1 | MG-1107, MG-648 |
| CAP-1150 | release package / ci: guard | system | release package / ci | product | research | 1 | MG-1107, MG-648 |
| CAP-1151 | release package / gitattributes: create | system | release package / gitattributes | product | research | 1 | MG-1107, MG-648 |
| CAP-1152 | release package / gitattributes: persist | system | release package / gitattributes | product | research | 2 | MG-1107, MG-648 |
| CAP-1153 | release package / include: persist | system | release package / include | product | research | 1 | MG-1107, MG-648 |
| CAP-1154 | release package / substream: guard | system | release package / substream | product | research | 1 | MG-1107, MG-648 |
| CAP-1155 | render output: create | system | render output | product | eng | 2 | - |
| CAP-1156 | render output / audio: guard | system | render output / audio | product | eng | 1 | - |
| CAP-1157 | render output / audio: measure | system | render output / audio | product | joint | 3 | - |
| CAP-1158 | render output / audio: present | system | render output / audio | product | eng | 3 | - |
| CAP-1159 | render output / cache: guard | system | render output / cache | product | eng | 1 | - |
| CAP-1160 | render output / cache: persist | system | render output / cache | product | eng | 1 | - |
| CAP-1161 | render output / cache: re | system | render output / cache | product | eng | 1 | - |
| CAP-1162 | render output / loudness: measure | system | render output / loudness | product | eng | 1 | - |
| CAP-1163 | render output / wav: create | system | render output / wav | product | eng | 1 | - |
| CAP-1164 | repair report / audit: guard | system | repair report / audit | product | research | 1 | MG-735 |
| CAP-1165 | repair report / loop: create | system | repair report / loop | product | research | 2 | MG-735 |
| CAP-1166 | repair report / native: create | system | repair report / native | product | research | 1 | MG-735 |
| CAP-1167 | repair report / native: persist | system | repair report / native | product | research | 1 | MG-682, MG-625 |
| CAP-1168 | repair report / plan: create | system | repair report / plan | product | research | 2 | MG-361, MG-162, MG-751, MG-374, MG-1054 |
| CAP-1169 | repair report / plan: measure | system | repair report / plan | product | research | 1 | MG-735 |
| CAP-1170 | repair report / repaired: persist | system | repair report / repaired | product | research | 1 | MG-682, MG-625 |
| CAP-1171 | repair report / request: create | system | repair report / request | product | research | 1 | MG-735 |
| CAP-1172 | repair report / request: persist | system | repair report / request | product | research | 1 | MG-735 |
| CAP-1173 | repair report / reviser: create | system | repair report / reviser | product | research | 1 | MG-682, MG-625 |
| CAP-1174 | repair report / turn: create | system | repair report / turn | product | research | 1 | MG-682, MG-625 |
| CAP-1175 | repair report / turn: persist | system | repair report / turn | product | research | 2 | MG-682, MG-625 |
| CAP-1176 | repair report / turn: present | system | repair report / turn | product | research | 1 | MG-361, MG-162, MG-751, MG-374, MG-1054 |
| CAP-1177 | replay report / parity: measure | system | replay report / parity | product | research | 1 | - |
| CAP-1178 | replay report / repeatability: present | system | replay report / repeatability | product | research | 1 | - |
| CAP-1179 | result.warnings: guard | system | result.warnings | product | eng | 1 | - |
| CAP-1180 | revision diff screen: measure | system | revision diff screen | product | eng | 1 | MG-101, MG-015, MG-259, MG-1058 |
| CAP-1181 | revision diff screen: present | system | revision diff screen | product | eng | 1 | - |
| CAP-1182 | revision diff screen: track | system | revision diff screen | product | eng | 2 | - |
| CAP-1183 | revision diff screen / edit: measure | system | revision diff screen / edit | product | research | 2 | MG-101, MG-015, MG-259, MG-1058 |
| CAP-1184 | revision history: create | system | revision history | product | research | 1 | MG-654 |
| CAP-1185 | revision history: guard | system | revision history | product | eng | 1 | MG-655, MG-795 |
| CAP-1186 | revision history: persist | system | revision history | product | joint | 5 | MG-655 |
| CAP-1187 | revision history: present | system | revision history | product | eng | 1 | MG-654 |
| CAP-1188 | revision history / adjust: interact | system | revision history / adjust | product | research | 1 | MG-321, MG-302, MG-702, MG-379, MG-736 |
| CAP-1189 | revision history / change: measure | system | revision history / change | product | research | 1 | MG-655, MG-795 |
| CAP-1190 | revision history / commit: guard | system | revision history / commit | product | eng | 2 | MG-277, MG-567, MG-194, MG-878 |
| CAP-1191 | revision history / critique: guard | system | revision history / critique | product | research | 2 | MG-775, MG-816, MG-381, MG-340, MG-697 |
| CAP-1192 | revision history / edit: interact | system | revision history / edit | product | research | 2 | MG-775, MG-816, MG-381, MG-340, MG-697 |
| CAP-1193 | revision history / hash: create | system | revision history / hash | product | research | 1 | MG-277, MG-567, MG-194, MG-878 |
| CAP-1194 | revision history / hash: persist | system | revision history / hash | product | eng | 1 | MG-277, MG-567, MG-194, MG-878 |
| CAP-1195 | revision history / loop: guard | system | revision history / loop | product | research | 3 | MG-655, MG-795 |
| CAP-1196 | revision history / new: create | system | revision history / new | product | research | 1 | MG-338 |
| CAP-1197 | revision history / parent: create | system | revision history / parent | product | research | 1 | MG-775, MG-816, MG-381, MG-340, MG-697 |
| CAP-1198 | revision history / song: create | system | revision history / song | product | research | 1 | MG-654 |
| CAP-1199 | revision history / workspace: guard | system | revision history / workspace | product | joint | 5 | MG-775, MG-816, MG-381, MG-340, MG-697 |
| CAP-1200 | revision history / workspace: interact | system | revision history / workspace | product | research | 1 | MG-655 |
| CAP-1201 | revision history / workspace: persist | system | revision history / workspace | product | joint | 4 | MG-655 |
| CAP-1202 | rhythm report: interact | system | rhythm report | product | eng | 1 | MG-646, MG-287, MG-250, MG-1063 |
| CAP-1203 | rhythm report: measure | system | rhythm report | product | eng | 1 | MG-064, MG-885, MG-753, MG-756, MG-203 |
| CAP-1204 | rhythm report: present | system | rhythm report | product | eng | 2 | MG-646, MG-287, MG-250, MG-1063 |
| CAP-1205 | rhythm report / accent: measure | system | rhythm report / accent | product | eng | 1 | MG-190, MG-263, MG-1065, MG-807 |
| CAP-1206 | rhythm report / groove: guard | system | rhythm report / groove | product | eng | 2 | MG-064, MG-885, MG-753, MG-756, MG-203 |
| CAP-1207 | rhythm report / humanization: create | system | rhythm report / humanization | product | research | 1 | MG-064, MG-885, MG-753, MG-756, MG-203 |
| CAP-1208 | rhythm report / meter: measure | system | rhythm report / meter | product | joint | 2 | MG-190, MG-263, MG-1065, MG-807 |
| CAP-1209 | rhythm report / metre: create | system | rhythm report / metre | product | eng | 1 | MG-064, MG-885, MG-753, MG-756, MG-203 |
| CAP-1210 | rhythm report / metre: guard | system | rhythm report / metre | product | eng | 1 | MG-064, MG-885, MG-753, MG-756, MG-203 |
| CAP-1211 | rhythm report / mgl: interact | system | rhythm report / mgl | product | research | 1 | MG-646, MG-287, MG-250, MG-1063 |
| CAP-1212 | rhythm report / microtiming: measure | system | rhythm report / microtiming | product | eng | 1 | MG-190, MG-263, MG-1065, MG-807 |
| CAP-1213 | rhythm report / plan: present | system | rhythm report / plan | product | research | 1 | MG-646, MG-287, MG-250, MG-1063 |
| CAP-1214 | rhythm report / timing: present | system | rhythm report / timing | product | eng | 1 | MG-646, MG-287, MG-250, MG-1063 |
| CAP-1215 | role task schedule: persist | system | role task schedule | product | eng | 1 | MG-779, MG-889, MG-894, MG-895, MG-890 |
| CAP-1216 | role task schedule / agent: guard | system | role task schedule / agent | product | research | 1 | MG-375, MG-1055, MG-747 |
| CAP-1217 | role task schedule / auto: persist | system | role task schedule / auto | product | eng | 1 | MG-779, MG-889, MG-894, MG-895, MG-890 |
| CAP-1218 | role task schedule / autonomous: persist | system | role task schedule / autonomous | product | research | 2 | MG-375, MG-1134, MG-452 |
| CAP-1219 | role task schedule / chain: guard | system | role task schedule / chain | product | research | 1 | MG-375, MG-1055, MG-747 |
| CAP-1220 | role task schedule / completion: guard | system | role task schedule / completion | product | research | 1 | MG-375, MG-1055, MG-747 |
| CAP-1221 | role task schedule / coordinator: create | system | role task schedule / coordinator | product | research | 1 | MG-779, MG-889, MG-894, MG-895, MG-890 |
| CAP-1222 | role task schedule / footprint: persist | system | role task schedule / footprint | product | eng | 1 | MG-779, MG-889, MG-894, MG-895, MG-890 |
| CAP-1223 | role task schedule / presence: interact | system | role task schedule / presence | product | research | 1 | MG-375, MG-1055, MG-747 |
| CAP-1224 | role task schedule / reader: interact | system | role task schedule / reader | product | research | 1 | MG-779, MG-889, MG-894, MG-895, MG-890 |
| CAP-1225 | role task schedule / run: interact | system | role task schedule / run | product | eng | 1 | MG-375, MG-1134, MG-452 |
| CAP-1226 | role task schedule / run: present | system | role task schedule / run | product | eng | 1 | MG-779, MG-889, MG-894, MG-895, MG-890 |
| CAP-1227 | role task schedule / tool: create | system | role task schedule / tool | product | research | 1 | MG-375, MG-1055, MG-747 |
| CAP-1228 | role task schedule / tool: suggest | system | role task schedule / tool | product | research | 1 | MG-375, MG-1134, MG-452 |
| CAP-1229 | role task schedule / trace: guard | system | role task schedule / trace | product | research | 1 | MG-779, MG-889, MG-894, MG-895, MG-890 |
| CAP-1230 | role task schedule / turn: guard | system | role task schedule / turn | product | research | 1 | MG-375, MG-1134, MG-452 |
| CAP-1231 | scope preview / catalog: present | system | scope preview / catalog | product | research | 1 | MG-617 |
| CAP-1232 | scope preview / region: persist | system | scope preview / region | product | research | 1 | MG-617 |
| CAP-1233 | seam table output: present | system | seam table output | product | eng | 2 | - |
| CAP-1234 | seam table output / cadence: measure | system | seam table output / cadence | product | research | 1 | - |
| CAP-1235 | seam table output / cadence: present | system | seam table output / cadence | product | research | 2 | - |
| CAP-1236 | seam table output / section: persist | system | seam table output / section | product | research | 1 | - |
| CAP-1237 | seam table output / transition: measure | system | seam table output / transition | product | research | 1 | - |
| CAP-1238 | seam table output / window: create | system | seam table output / window | product | research | 1 | - |
| CAP-1239 | session checkpoint: guard | system | session checkpoint | product | eng | 1 | MG-359, MG-494, MG-350, MG-1134 |
| CAP-1240 | session checkpoint / crash: guard | system | session checkpoint / crash | product | research | 1 | MG-359, MG-494, MG-350, MG-1134 |
| CAP-1241 | session checkpoint / save: persist | system | session checkpoint / save | product | eng | 2 | MG-359, MG-494, MG-350, MG-1134 |
| CAP-1242 | studio screen: persist | system | studio screen | product | eng | 1 | MG-685, MG-691 |
| CAP-1243 | studio screen / batch: interact | system | studio screen / batch | product | research | 1 | MG-685, MG-691 |
| CAP-1244 | studio screen / song: guard | system | studio screen / song | product | eng | 1 | MG-685, MG-691 |
| CAP-1245 | studio screen / timeline: present | system | studio screen / timeline | product | eng | 1 | MG-685, MG-691 |
| CAP-1246 | take history / manifest: persist | system | take history / manifest | product | eng | 1 | MG-1134, MG-641, MG-466, MG-443, MG-439 |
| CAP-1247 | tension curve screen: guard | system | tension curve screen | product | eng | 1 | MG-1105, MG-028 |
| CAP-1248 | tension curve screen: measure | system | tension curve screen | product | research | 1 | MG-1105, MG-028 |
| CAP-1249 | tension curve screen: present | system | tension curve screen | product | eng | 2 | MG-1105, MG-028 |
| CAP-1250 | tension curve screen / energy: measure | system | tension curve screen / energy | product | eng | 1 | MG-1105, MG-028 |
| CAP-1251 | tension curve screen / extension: create | system | tension curve screen / extension | product | research | 1 | MG-1105, MG-028 |
| CAP-1252 | track locks / lock: bind | system | track locks / lock | product | research | 2 | MG-1105, MG-830 |
| CAP-1253 | track locks / lock: guard | system | track locks / lock | product | research | 1 | MG-1105, MG-830 |
| CAP-1254 | user documentation / deviation: persist | system | user documentation / deviation | product | research | 1 | MG-375, MG-159 |
| CAP-1255 | user documentation / end: create | system | user documentation / end | product | research | 1 | MG-375, MG-159 |
| CAP-1256 | user documentation / product: guard | system | user documentation / product | product | research | 1 | MG-375, MG-159 |
| CAP-1257 | RS-001 residual: no cue sheet or transition preview in src (git grep cue.?sheet / transition.?preview: 0 hi | musician | - | product | eng | 1 | MG-630, MG-766 |
| CAP-1258 | RS-002 residual: no role-to-instrument routing dictionary in src/export (only MusicXML part names, package. | musician | - | product | eng | 1 | MG-1156, MG-1158 |
| CAP-1259 | RS-003 residual: base revision and stale refusal exist (a: MG-194, MG-360, MG-366 pass) but no one-bar diff | musician | - | product | eng | 1 | MG-194, MG-360, MG-366, MG-488 |
| CAP-1260 | RS-004 residual: compilePrompt (src/ai/ai.cpp:544-640) emits only the key-not-stated notice and never names | musician | - | product | eng | 1 | MG-674, MG-716 |
| CAP-1261 | RS-008 residual: RegionContext (MG-1061, region_context.h) reads only one bar before and after the scope; n | musician | - | product | eng | 1 | MG-1061, MG-1061, MG-113 |
| CAP-1262 | RS-009 residual: contextual AI actions (MG-594) carry no musical constraint fields such as notes per bar, a | musician | - | product | eng | 1 | MG-594, MG-594 |
| CAP-1263 | RS-010 residual: no loopback or device-delay measurement in src (MG-519 measures streaming first-chunk late | musician | - | product | eng | 1 | MG-519, MG-545 |
| CAP-1264 | RS-007 residual: Same gap as R-B-0020's view-history residual: no back/forward view history in src (git gre | musician | - | product | eng | 1 | MG-404 |
| CAP-1265 | RS-011 residual: src/gui/main.cpp parses --smoke-test, --smoke-offer-pending, --workspace, --shell only; no | musician | - | product | eng | 1 | - |
| CAP-1266 | RS-012 residual: no lock warning on tempo or key edits in src/workspace or src/orchestration; product decis | musician | - | product | eng | 1 | MG-443, MG-829 |
| CAP-1267 | RS-013 residual: LibraryEntry (include/midigenesis/workspace/library_index.h:50-62) keeps one versions/bran | musician | - | product | eng | 1 | MG-349 |
| CAP-1268 | RS-014 residual: cmdCommand (src/cli_ws/ws_cli.cpp:1603-1605) reads --request - to EOF with no time or size | musician | - | product | eng | 1 | MG-662 |
| CAP-1269 | RS-015 residual: role result schema in src/orchestration/result_ingestion.cpp has no claims field (git grep | musician | - | product | eng | 1 | - |
| CAP-1270 | RS-016 residual: no information-content or late_low_ic_share metric in src/analysis (git grep IDyOM, surpri | musician | - | product | eng | 1 | MG-617 |
| CAP-1271 | RS-017 residual: no sonification or earcon code in src (git grep earcon, sonif: 0 hits); nearest MG-541 (RS | musician | - | product | eng | 1 | MG-541 |
| CAP-1272 | RS-018 residual: no cache_control or prompt-cache layout in src (0 hits); backlog.md:36 R-10 "Prompt cache; | musician | - | product | eng | 1 | MG-588 |
| CAP-1273 | RS-023 residual: src/orchestration/role_tools.cpp:3 still says "MG-375 measured a benefit"; Round 8 chore n | musician | - | product | eng | 1 | MG-375 |
| CAP-1274 | RS-024 residual: docs/lab/engineering/runs/o-test.sh:88-91 prints result.json committed but counts PASS on  | musician | - | product | eng | 1 | - |
| CAP-1275 | CC-007 Planner prompt: tempo, key and metre only as the person set them | musician | - | privacy-provider-consent-spend | research | 1 | - |
## Rule-8 entries (R8): changes to passed MG ids need a new id

Grouped by passed MG and action family of the ask (one artifact scope per MG). Engineering b:id units on passed ids inside an owner-decided PG group are traced to that group instead.

| draft id | extends | MG name | action family | side | units | unit ids |
|---|---|---|---|---|---|---|
| R8-001 | MG-587 | One-step Claude connect | connect claude screen: present | engineering-only | 1 | P-E-0139 |
| R8-002 | MG-590 | Connection status and fallback | connect claude screen / connection: guard | engineering-only | 1 | CX015-0099 |
| R8-003 | MG-989, MG-990 | Credential store and transcript cipher on Linux, replacing DPAPI there | connect claude screen / credential: present | engineering-only | 1 | CX015-0172 |
| R8-004 | MG-485, MG-062, MG-763 | Provider budget ledger | connect claude screen / provider: interact | shared | 2 | R-IDEA-6251, CX015-0273 |
| R8-005 | MG-171, MG-486 | Network consent | connect claude screen / provider: present | engineering-only | 1 | CX008-0241 |
| R8-006 | MG-139, MG-486 | Provider networking policy | consent dialog: interact | engineering-only | 1 | P-E-0182 |
| R8-007 | MG-331, MG-496, MG-566 | MCP bridge | consent dialog: persist | engineering-only | 1 | CX016-0070 |
| R8-008 | MG-495, MG-484, MG-677, MG-576 | Provider privacy review | consent dialog: present | engineering-only | 3 | RR05-0053, CX007-0204, CX008-0229 |
| R8-009 | MG-585, MG-590 | Online-offer default policy | consent dialog: suggest | engineering-only | 1 | RR06-0011 |
| R8-010 | MG-179, MG-487, MG-576 | Privacy and retention | consent dialog / privacy: create | engineering-only | 1 | CX015-0103 |
| R8-011 | MG-178, MG-179 | Local Qwen / LM Studio | consent dialog / privacy: present | engineering-only | 1 | CX016-0157 |
| R8-012 | MG-449 | Prompt templates | consent dialog / screening: present | engineering-only | 1 | CX013-0204 |
| R8-013 | MG-595, MG-832 | AI activity view | experiment record / run: guard | engineering-only | 1 | R-B-0040 |
| R8-014 | MG-430, MG-544, MG-429 | Large-score indexing | piano roll screen: interact | engineering-only | 2 | RR04-0029, RR16-0007 |
| R8-015 | MG-490, MG-492 | Audit persistence | portable archive / open: interact | engineering-only | 1 | CX008-0238 |
| R8-016 | MG-341, MG-493, MG-468, MG-483 | In-flight uncertainty | role task schedule: present | engineering-only | 2 | codex-wave-009:283, RR05-0045 |
| R8-017 | MG-487 | Payload inspector | send preview: interact | engineering-only | 1 | CX011-0054 |
| R8-018 | MG-455, MG-471, MG-487, MG-488 | Proposal detail | send preview: present | engineering-only | 3 | CX013-0112, codex-wave-009:220, CX014-0078 |
| R8-019 | MG-388, MG-453, MG-488 | Candidate promotion | send preview / consent: interact | engineering-only | 1 | CX017-0005; CX017-0013 |
| R8-020 | MG-220, MG-588 | Context compression | send preview / request: present | engineering-only | 1 | CX015-0100 |
| R8-021 | MG-463, MG-558 | Cost and token view | spend ledger / budget: interact | engineering-only | 1 | CX014-0043 |
| R8-022 | MG-340, MG-372, MG-468, MG-479 | Request intent journal | spend ledger / role: present | engineering-only | 1 | CX016-0231; CX016-0232; CX016-0291 |
| R8-023 | MG-588, MG-589 | Automatic provider parameters | studio screen: guard | engineering-only | 1 | RR12-0017 |
| R8-024 | MG-590, MG-696 | Connection status and fallback | studio screen: interact | engineering-only | 1 | P-E-0077 |
| R8-025 | MG-587, MG-657, MG-455, MG-471 | One-step Claude connect | studio screen: present | engineering-only | 2 | RR07-0006, RR05-0022 |
| R8-026 | MG-492 | Transcript controls | studio screen / delete: guard | engineering-only | 1 | codex-wave-009:286 |
| R8-027 | MG-340, MG-341, MG-372, MG-595 | Request intent journal | take history: present | engineering-only | 2 | codex-wave-009:297, codex-wave-009:433; codex-wave-009:435 |
| R8-028 | MG-198 | MCP host configuration | connect claude screen / connection: present | engineering-only | 1 | CX016-0156 |
| R8-029 | MG-071, MG-073, MG-589 | MIDI-LLM adapter | experiment record / run: present | engineering-only | 2 | CX016-0045, CX015-0101 |
| R8-030 | MG-169, MG-567 | Secure API credentials | export_report.json / preflight: present | engineering-only | 1 | CX016-0242 |
| R8-031 | MG-545 | Interaction latency | form analysis / performance: meet | engineering-only | 1 | codex-wave-009:228 |
| R8-032 | MG-989 | Credential store and transcript cipher on Linux, replacing DPAPI there | harmony analysis report / studio: persist | engineering-only | 1 | RR13-0010 |
| R8-033 | MG-171, MG-487 | Network consent | provider call record / audit: present | engineering-only | 1 | CX015-0132 |
| R8-034 | MG-490 | Audit persistence | provider call record / usage: interact | engineering-only | 1 | CX016-0219 |
| R8-035 | MG-677, MG-833 | Audit telemetry fields and audit export | spend ledger / cost: present | engineering-only | 1 | RR19-0014 |
| R8-036 | MG-106, MG-490 | Reproducibility manifest | connect claude screen / provider: persist | engineering-only | 1 | CX014-0210 |
| R8-037 | MG-588 | Automatic provider parameters | connect claude screen / provider: present | engineering-only | 1 | codex-wave-010:162 |
| R8-038 | MG-589 | Local model auto-detect | experiment record / run: persist | engineering-only | 1 | CX015-0176 |
| R8-039 | MG-462, MG-590 | Offline fallback choice | experiment record / source: persist | engineering-only | 2 | E-IDEA-0002, RR11-0043 |
| R8-040 | MG-729, MG-956 | Operator wrapper: convenience entry point for recorded runs | experiment record / transcript: guard | engineering-only | 1 | CX015-0227 |
| R8-041 | MG-674 | Brief-constraint re-check gate | export screen / song: guard | engineering-only | 1 | P-E-0159; RR19-0010 |
| R8-042 | MG-150, MG-159, MG-166 | Semantic validation | metric details / threat: interact | research-only | 1 | R-IDEA-6218 |
| R8-043 | MG-139, MG-660 | Provider networking policy | provider call record: create | engineering-only | 1 | RR20-0008 |
| R8-044 | MG-559, MG-590 | Crash after dispatch | provider call record: guard | research-only | 1 | R-IDEA-22514:child; R-IDEA-22603:child |
| R8-045 | MG-341, MG-505 | In-flight uncertainty | provider call record: measure | engineering-only | 1 | CX014-0009 |
| R8-046 | MG-625, MG-642 | Prompt kit in the product | provider call record: persist | engineering-only | 1 | codex-wave-010:221 |
| R8-047 | MG-484, MG-590 | Role routing | provider call record: suggest | engineering-only | 1 | P-E-0167; RR19-0013 |
| R8-048 | MG-106, MG-487 | Reproducibility manifest | provider call record / audit: persist | shared | 1 | CX014-0184; R-IDEA-7530:copy2; R-IDEA-20900; R-IDEA-22063:child; R-IDEA-22731 |
| R8-049 | MG-484, MG-588 | Role routing | provider call record / plan: create | engineering-only | 1 | R-B-0015 |
| R8-050 | MG-176 | Cost and rate budget | provider call record / request: guard | research-only | 1 | R-IDEA-21960:child |
| R8-051 | MG-667 | Registry-wide metric report engine and seed variance | a/b compare screen: present | engineering-only | 1 | RR27-0004 |
| R8-052 | MG-617, MG-625, MG-629, MG-630 | Whole-melody metrics | a/b compare screen / blind: run | engineering-only | 1 | CX016-0123; CX016-0331 |
| R8-053 | MG-272, MG-374 | Metric localization | a/b compare screen / player: measure | engineering-only | 1 | CX008-0063 |
| R8-054 | MG-383, MG-498 | Version diff | a/b compare screen / player: present | engineering-only | 1 | CX014-0002 |
| R8-055 | MG-092, MG-500 | Audio evaluation | a/b compare screen / player: suggest | engineering-only | 1 | codex-wave-010:127 |
| R8-056 | MG-193, MG-668 | Evolution tools | accept check: interact | engineering-only | 1 | CX012-0011 |
| R8-057 | MG-302, MG-354, MG-528, MG-534 | Baseline UX inventory | accessibility tree: guard | engineering-only | 1 | CX015-0280; CX015-0281 |
| R8-058 | MG-308, MG-465, MG-397, MG-537 | Accessibility research | accessibility tree: present | engineering-only | 4 | codex-wave-009:142; codex-wave-009:143, codex-wave-009:420; codex-wave-009:423, codex-wave-009:116; codex-wave-009:405, codex-wave-009:146 |
| R8-059 | MG-529, MG-537 | Accessible naming | accessibility tree: raise | engineering-only | 1 | codex-wave-009:264 |
| R8-060 | MG-447, MG-527 | Natural-language brief | accessibility tree / command: create | engineering-only | 1 | CX014-0159 |
| R8-061 | MG-371, MG-396 | Cancellation semantics | accessibility tree / command: guard | engineering-only | 1 | CX012-0134 |
| R8-062 | MG-401, MG-598 | Command palette | accessibility tree / command: measure | engineering-only | 2 | RR03-0012, CX015-0104 |
| R8-063 | MG-527, MG-538 | Keyboard action map | accessibility tree / shortcut: persist | engineering-only | 1 | codex-wave-009:118; codex-wave-009:259 |
| R8-064 | MG-831, MG-224, MG-192, MG-215 | MGL: one validation for CLI and MCP, and a sounding PICKUP | adherence report: guard | engineering-only | 4 | CX008-0116, CX008-0162, CX008-0074, CX008-0001 |
| R8-065 | MG-441, MG-027, MG-228, MG-084 | Energy curve | adherence report: measure | engineering-only | 5 | CX008-0103, CX008-0157, CX007-0029, CX008-0071, CX008-0065 |
| R8-066 | MG-423, MG-885, MG-513, MG-668 | Velocity lane | adherence report: present | engineering-only | 7 | CX017-0033, CX015-0179, CX016-0133, CX016-0325, CX015-0316, CX015-0121; CX015-0228 ... |
| R8-067 | MG-624, MG-678, MG-682, MG-758 | Refused plan retention | adherence report: recheck | engineering-only | 1 | CX007-0009; CX007-0202; CX008-0210 |
| R8-068 | MG-394, MG-447 | Simple mode | adherence report / brief: create | engineering-only | 1 | CX014-0140 |
| R8-069 | MG-060 | Genre presets | adherence report / plan: suggest | engineering-only | 1 | CX017-0001 |
| R8-070 | MG-667 | Registry-wide metric report engine and seed variance | adherence report / realisations: interact | engineering-only | 1 | RR08-0001 |
| R8-071 | MG-638 | Whole-mix register planner | album screen: guard | engineering-only | 1 | codex-wave-009:15 |
| R8-072 | MG-759, MG-768 | Song-to-song key, tempo and seam relations | album screen: measure | engineering-only | 1 | CX008-0070 |
| R8-073 | MG-759 | Song-to-song key, tempo and seam relations | album screen: persist | engineering-only | 1 | CX008-0072 |
| R8-074 | MG-695, MG-629, MG-630, MG-759 | Album checks: palette, signature, arc baseline and order profiles | album screen: present | engineering-only | 3 | RR12-0011, CX015-0136, CX015-0192 |
| R8-075 | MG-702, MG-765 | Album arc check command and order-profile catalogue | album screen: suggest | engineering-only | 2 | RR08-0011, R-B-0011 |
| R8-076 | MG-049, MG-082, MG-691, MG-695 | Theme recurrence | album screen / order: interact | engineering-only | 3 | CX015-0180; CX015-0247, CX014-0171, CX016-0261 |
| R8-077 | MG-695, MG-701, MG-702 | Album checks: palette, signature, arc baseline and order profiles | album screen / order: measure | engineering-only | 1 | CX016-0028 |
| R8-078 | MG-695, MG-702, MG-641, MG-768 | Album checks: palette, signature, arc baseline and order profiles | album screen / order: present | engineering-only | 2 | CX014-0247, CX016-0279 |
| R8-079 | MG-497, MG-503 | Candidate browser | candidate chooser: guard | engineering-only | 1 | codex-wave-010:124 |
| R8-080 | MG-500, MG-594 | A/B playback | candidate chooser: interact | engineering-only | 1 | RR04-0002 |
| R8-081 | MG-039 | Groove and swing | candidate chooser: measure | engineering-only | 1 | CX008-0045 |
| R8-082 | MG-042, MG-080, MG-234, MG-263 | Bass generator | candidate chooser: persist | engineering-only | 1 | CX008-0012; CX008-0013; CX008-0021 |
| R8-083 | MG-259, MG-497, MG-764, MG-919 | Interval descriptors | candidate chooser: present | engineering-only | 4 | CX007-0040; CX008-0030, RR13-0009, CX007-0043, CX008-0189 |
| R8-084 | MG-622 | Anti-gaming guards | candidate chooser: suggest | engineering-only | 1 | CX008-0023 |
| R8-085 | MG-205, MG-440 | Melody specialist | candidate chooser / hook-chooser: interact | engineering-only | 1 | CX015-0278 |
| R8-086 | MG-504, MG-506 | Preference feedback | candidate chooser / preference: persist | engineering-only | 1 | CX014-0008 |
| R8-087 | MG-094, MG-283 | Personal preference learning | candidate chooser / preference: present | engineering-only | 1 | CX016-0077 |
| R8-088 | MG-093, MG-632 | Blind listening evaluation | candidate chooser / preferences: measure | engineering-only | 1 | RR07-0012 |
| R8-089 | MG-188, MG-200 | Harmony tools | candidate chooser / preview: interact | engineering-only | 1 | CX016-0115 |
| R8-090 | MG-653 | Parameter integrity: density, energy and integer checks | candidate chooser / preview: present | engineering-only | 1 | CX002-0016 |
| R8-091 | MG-114 | Variation browser | candidate chooser / variant: present | engineering-only | 1 | CX008-0100 |
| R8-092 | MG-267, MG-646 | Development metrics | candidate chooser / variation: interact | engineering-only | 1 | CX012-0189 |
| R8-093 | MG-499 | Side-by-side roll | candidate chooser / variation: persist | engineering-only | 1 | CX014-0192 |
| R8-094 | MG-246, MG-035 | Orchestration textures | cli command output / diagnose: guard | engineering-only | 2 | CX008-0214, CX007-0070 |
| R8-095 | MG-188 | Harmony tools | cli command output / diagnose: measure | engineering-only | 1 | CX008-0075 |
| R8-096 | MG-209, MG-233, MG-440, MG-620 | Percussion specialist | cli command output / diagnose: present | engineering-only | 4 | CX008-0088, CX007-0166, CX007-0041, CX007-0129 |
| R8-097 | MG-654, MG-745 | CLI and MCP promote and merge | cli command output / promote: guard | engineering-only | 1 | RR12-0025 |
| R8-098 | MG-220 | Context compression | cli command output / score: interact | engineering-only | 1 | CX015-0256 |
| R8-099 | MG-735, MG-637, MG-665 | Diagnostic code registry and diagnostic-quality census | cli command output / song: present | engineering-only | 2 | CX008-0068, CX007-0185 |
| R8-100 | MG-088, MG-114 | Evolutionary selection | control response report / analyze: present | engineering-only | 1 | CX015-0181 |
| R8-101 | MG-654, MG-690 | CLI and MCP promote and merge | control response report / run: persist | engineering-only | 1 | RR05-0009 |
| R8-102 | MG-261, MG-687 | Voice-leading descriptors | critique findings: critique | engineering-only | 1 | CX008-0062 |
| R8-103 | MG-444, MG-472 | Agent overlay | critique findings: interact | engineering-only | 1 | codex-wave-010:107 |
| R8-104 | MG-731, MG-747, MG-890, MG-272 | Critique commands | critique findings: present | engineering-only | 4 | RR13-0002, RR13-0005, CX007-0015, RR13-0003 |
| R8-105 | MG-472 | Agent findings view | critique findings / finding: interact | engineering-only | 1 | CX013-0222 |
| R8-106 | MG-625 | Prompt kit in the product | critique findings / round: create | engineering-only | 1 | codex-wave-009:20 |
| R8-107 | MG-701, MG-723, MG-741 | Frozen critique statement generator for checker validation | critique findings / round: interact | engineering-only | 1 | CX015-0148 |
| R8-108 | MG-457, MG-723, MG-741 | Candidate generation UI | critique findings / round: measure | engineering-only | 1 | CX015-0396 |
| R8-109 | MG-744, MG-749, MG-067, MG-272 | Prompt key-parser fix merge (pre-freeze parser input) | critique findings / round: persist | engineering-only | 3 | CX016-0006, CX008-0076, CX008-0090 |
| R8-110 | MG-749, MG-682, MG-748 | Explanation consistency across seeds and repeats | critique findings / round: present | engineering-only | 2 | CX007-0017, CX007-0018 |
| R8-111 | MG-101 | MIDI export package | daw roundtrip report / export: guard | engineering-only | 1 | CX015-0376 |
| R8-112 | MG-389, MG-503 | History storage budget | experiment record / cleanup: present | engineering-only | 1 | codex-wave-010:121; codex-wave-010:122 |
| R8-113 | MG-521, MG-523 | MIDI input | experiment record / midi: guard | engineering-only | 3 | RR16-0002, RR17-0008, RR20-0002 |
| R8-114 | MG-186 | Read-only inspection tools | experiment record / samples: present | engineering-only | 1 | CX016-0080 |
| R8-115 | MG-079 | Melody metrics | experiment report / comparison: interact | engineering-only | 1 | CX007-0200 |
| R8-116 | MG-258 | Pitch statistics | experiment report / comparison: present | engineering-only | 1 | CX008-0095 |
| R8-117 | MG-345, MG-346 | Graceful shutdown | export screen: create | engineering-only | 1 | CX014-0138 |
| R8-118 | MG-618, MG-691 | Gate failure reasons | export screen: present | engineering-only | 1 | CX017-0015 |
| R8-119 | MG-269, MG-517, MG-514, MG-515 | Audio preview descriptors | export screen / mixer: present | engineering-only | 2 | codex-wave-009:287, codex-wave-009:255 |
| R8-120 | MG-102, MG-207, MG-439 | MusicXML export | export screen / score: persist | shared | 2 | CX015-0263; R-IDEA-12005, codex-wave-009:311 |
| R8-121 | MG-648 | Package export fidelity report | export screen / song: create | research-only | 3 | R-IDEA-22500:child, R-IDEA-11724; R-IDEA-22501:child, R-IDEA-20712:child; R-IDEA-22336:child |
| R8-122 | MG-760, MG-766 | Boundary-aware melody engine | export screen / song: interact | engineering-only | 1 | RR27-0008 |
| R8-123 | MG-288, MG-101, MG-665 | Musical regression library | export screen / song: persist | engineering-only | 3 | CX016-0096, CX015-0028, CX007-0008 |
| R8-124 | MG-830 | MIDI fidelity: markers, key changes and one export report for every MIDI path | export screen / song: present | engineering-only | 1 | CX016-0083 |
| R8-125 | MG-014, MG-446, MG-508 | MIDI SMF reader | export_report.json: measure | engineering-only | 2 | CX017-0044, codex-wave-009:351 |
| R8-126 | MG-015, MG-513, MG-637, MG-665 | MIDI SMF writer | export_report.json: present | engineering-only | 5 | CX007-0140; CX007-0230, CX007-0186, CX007-0027, CX016-0092, CX014-0278/b-lead; CX015-0245; CX016-0001; CX016-0100 |
| R8-127 | MG-266, MG-673 | Form and recurrence metrics | form analysis / bar: create | engineering-only | 1 | CX013-0301 |
| R8-128 | MG-266 | Form and recurrence metrics | form analysis / bar: interact | engineering-only | 1 | CX013-0279 |
| R8-129 | MG-653, MG-894 | Parameter integrity: density, energy and integer checks | form analysis / generated: create | research-only | 1 | R-IDEA-11637:res1; R-IDEA-21304:child; R-IDEA-22052:child |
| R8-130 | MG-653 | Parameter integrity: density, energy and integer checks | form analysis / generated: guard | research-only | 1 | R-IDEA-11637:res2; R-IDEA-22415:child |
| R8-131 | MG-152, MG-203 | Harmony language | form analysis / plan: hit | engineering-only | 1 | CX008-0077 |
| R8-132 | MG-716, MG-886 | Brief-perturbation robustness harness on the plan path | form analysis / plan: persist | engineering-only | 1 | CX016-0117 |
| R8-133 | MG-160 | MGL preview and dry run | form analysis / plan: present | engineering-only | 1 | CX008-0204 |
| R8-134 | MG-623 | Song-level metrics | form analysis / section: guard | engineering-only | 1 | CX016-0051 |
| R8-135 | MG-441, MG-623 | Energy curve | form analysis / section: present | engineering-only | 1 | CX013-0047 |
| R8-136 | MG-743, MG-746 | Near-duplicate representations in the shared detector library | form analysis / similar: measure | engineering-only | 1 | codex-wave-010:203 |
| R8-137 | MG-475, MG-503 | Agent result summaries | form analysis / song: persist | engineering-only | 1 | codex-wave-010:84; codex-wave-010:110; codex-wave-010:130 |
| R8-138 | MG-668, MG-920 | Adherence instrument in the studio CLI and MCP | form analysis / strip: measure | engineering-only | 2 | RR12-0023, RR13-0011 |
| R8-139 | MG-021 | Scales and modes | form analysis / transform: guard | engineering-only | 1 | CX002-0023; CX007-0130 |
| R8-140 | MG-036 | Constrained melody search | generator output: create | engineering-only | 1 | CX008-0199 |
| R8-141 | MG-029, MG-229 | Counterpoint | generator output: interact | engineering-only | 1 | CX008-0144 |
| R8-142 | MG-028, MG-102, MG-162, MG-204 | Tension and resolution | generator output / constraint: present | engineering-only | 1 | CX016-0185; CX016-0221; CX016-0330 |
| R8-143 | MG-445, MG-499 | Timeline comparison | generator output / engine: create | engineering-only | 1 | CX015-0467 |
| R8-144 | MG-498, MG-897, MG-228, MG-233 | Before/after note diff | generator output / engine: present | engineering-only | 2 | CX015-0187, CX016-0120 |
| R8-145 | MG-187 | Generator tools | generator output / engines: interact | engineering-only | 1 | CX008-0193 |
| R8-146 | MG-256 | Generator UX | generator output / engines: present | engineering-only | 1 | codex-wave-009:33 |
| R8-147 | MG-634, MG-886 | Prompt aliases and analysis profiles | generator output / generate: create | engineering-only | 1 | P-E-0203 |
| R8-148 | MG-031 | Melodic contour | generator output / melody: bind | engineering-only | 1 | CX015-0248 |
| R8-149 | MG-033, MG-094, MG-283 | Motif transformation | generator output / melody: create | engineering-only | 1 | CX015-0246 |
| R8-150 | MG-261 | Voice-leading descriptors | generator output / melody: interact | engineering-only | 1 | CX015-0252 |
| R8-151 | MG-384, MG-830, MG-831, MG-834 | Selective merge | generator output / track: persist | engineering-only | 1 | CX016-0016; CX016-0041 |
| R8-152 | MG-311 | Wireframes | generator output / track: present | engineering-only | 1 | CX014-0149 |
| R8-153 | MG-374 | Critique revision loop | goal snapshot: interact | engineering-only | 1 | CX013-0305 |
| R8-154 | MG-078, MG-619, MG-620 | Harmony metrics | harmony analysis report: measure | engineering-only | 1 | CX016-0087 |
| R8-155 | MG-022, MG-111, MG-260, MG-439 | Chord vocabulary | harmony analysis report: present | engineering-only | 1 | CX016-0132; CX016-0168 |
| R8-156 | MG-028, MG-635 | Tension and resolution | harmony analysis report / cadence: create | engineering-only | 1 | CX015-0260 |
| R8-157 | MG-673, MG-753 | TENSION and CADENCE realisation | harmony analysis report / cadence: interact | engineering-only | 1 | CX012-0216 |
| R8-158 | MG-753, MG-890 | Located harmony and cadence checkers | harmony analysis report / cadence: present | engineering-only | 1 | CX015-0186 |
| R8-159 | MG-261, MG-623, MG-646, MG-730 | Voice-leading descriptors | harmony analysis report / chord: present | engineering-only | 2 | CX013-0314, RR10-0059 |
| R8-160 | MG-259, MG-733, MG-646 | Interval descriptors | harmony analysis report / interval: present | engineering-only | 2 | CX013-0006, RR10-0068 |
| R8-161 | MG-720 | Lab command surface for library-only capabilities | harmony analysis report / key: guard | engineering-only | 1 | CX015-0370 |
| R8-162 | MG-668, MG-425, MG-736 | Adherence instrument in the studio CLI and MCP | harmony analysis report / key: present | engineering-only | 3 | CX007-0007, CX013-0052, CX012-0023 |
| R8-163 | MG-623 | Song-level metrics | harmony analysis report / melody: present | engineering-only | 1 | RR11-0017 |
| R8-164 | MG-021, MG-707 | Scales and modes | harmony analysis report / spelling: present | engineering-only | 1 | CX008-0161 |
| R8-165 | MG-725, MG-882, MG-887 | Frozen theory definitions spec and constructed labelled fixtures | harmony analysis report / theory: interact | engineering-only | 1 | CX015-0199 |
| R8-166 | MG-725, MG-874, MG-877 | Frozen theory definitions spec and constructed labelled fixtures | harmony analysis report / theory: persist | engineering-only | 1 | CX015-0200 |
| R8-167 | MG-029, MG-210, MG-229 | Counterpoint | harmony analysis report / track: create | engineering-only | 1 | CX015-0250 |
| R8-168 | MG-742 | Located voice-leading checkers | harmony analysis report / voice: interact | engineering-only | 1 | CX013-0068 |
| R8-169 | MG-742, MG-877 | Located voice-leading checkers | harmony analysis report / voice: present | engineering-only | 1 | CX013-0070 |
| R8-170 | MG-226, MG-261 | Voice-leading optimization | harmony analysis report / voicing: persist | engineering-only | 1 | CX008-0159 |
| R8-171 | MG-261, MG-742 | Voice-leading descriptors | harmony analysis report / voicing: present | engineering-only | 1 | CX013-0071 |
| R8-172 | MG-061, MG-333 | Planner interface | import preview: interact | engineering-only | 1 | CX008-0067 |
| R8-173 | MG-017 | Import and normalization | import preview: persist | engineering-only | 1 | CX013-0285 |
| R8-174 | MG-017, MG-879, MG-011, MG-151 | Import and normalization | import preview: present | engineering-only | 2 | RR01-0002, CX016-0167 |
| R8-175 | MG-102 | MusicXML export | import preview / imported: persist | engineering-only | 1 | CX015-0262 |
| R8-176 | MG-879, MG-333, MG-550 | Warnings for implausible SMF values on import (RP-178 F3-09) | import preview / ws: create | engineering-only | 2 | P-E-0039, RR16-0005 |
| R8-177 | MG-086 | Composite quality scores | lab rank output: guard | engineering-only | 1 | CX006-0009 |
| R8-178 | MG-555 | Guided workflow | lab rank output: persist | engineering-only | 1 | CX008-0009 |
| R8-179 | MG-661, MG-274, MG-287, MG-506 | Human-referenced bands and style-band diagnosis | lab rank output: present (part 1 of 2) | engineering-only | 5 | CX008-0008, CX016-0271; CX016-0327, codex-wave-010:5, CX015-0094, CX008-0019; CX008-0036 |
| R8-180 | MG-647, MG-077, MG-094, MG-274 | Objective-conflict diagnostic, Chebyshev ranking and unknown policy | lab rank output: present (part 2 of 2) | engineering-only | 4 | CX007-0234, CX015-0129, CX007-0100, CX016-0094 |
| R8-181 | MG-668, MG-923 | Adherence instrument in the studio CLI and MCP | lab rank output / attributes: present | engineering-only | 1 | RR14-0004 |
| R8-182 | MG-615, MG-623 | Theme recurrence for MGL songs | lab rank output / hook-ranking: present | engineering-only | 1 | CX013-0049 |
| R8-183 | MG-506, MG-687 | Variant ranking | lab rank output / ranking: interact | engineering-only | 1 | CX014-0010 |
| R8-184 | MG-196, MG-331 | MCP permissions | mcp tool reply: create | engineering-only | 1 | codex-wave-009:237 |
| R8-185 | MG-400 | Progress and notifications | mcp tool reply: present | engineering-only | 1 | CX008-0234 |
| R8-186 | MG-365 | Conflict resolution | merge report: persist | engineering-only | 1 | CX008-0053 |
| R8-187 | MG-749, MG-385, MG-499, MG-830 | Explanation consistency across seeds and repeats | merge report: present | engineering-only | 3 | CX016-0033, RR05-0036, CX015-0021 |
| R8-188 | MG-036, MG-222 | Constrained melody search | merge report / conflict: present | engineering-only | 1 | P-E-0144; RR19-0003 |
| R8-189 | MG-272, MG-502 | Metric localization | metric details: measure | engineering-only | 1 | CX014-0006 |
| R8-190 | MG-267, MG-733, MG-287, MG-646 | Development metrics | metric details: present | engineering-only | 3 | CX013-0019, CX013-0016, CX012-0190 |
| R8-191 | MG-272, MG-502 | Metric localization | metric details / analysis: interact | engineering-only | 1 | CX014-0108 |
| R8-192 | MG-445 | Timeline comparison | metric details / analysis: measure | engineering-only | 1 | CX015-0440 |
| R8-193 | MG-028, MG-441 | Tension and resolution | metric details / curve: present | engineering-only | 1 | RR11-0022 |
| R8-194 | MG-013, MG-268 | Composition schema | metric details / delta: interact | engineering-only | 1 | CX015-0453 |
| R8-195 | MG-264 | Cross-track groove descriptors | metric details / delta: measure | engineering-only | 1 | CX015-0219 |
| R8-196 | MG-213, MG-661, MG-703 | Transition specialist | metric details / evaluate: interact | engineering-only | 2 | CX016-0076, CX002-0015 |
| R8-197 | MG-037, MG-502, MG-617, MG-259 | Markov melody | metric details / evaluate: measure | engineering-only | 3 | CX008-0148; CX008-0149, CX016-0085, CX008-0147 |
| R8-198 | MG-262, MG-260, MG-620, MG-753 | Tonal tension descriptors | metric details / evaluate: present (part 1 of 2) | engineering-only | 5 | CX008-0158, CX015-0394, CX007-0028, CX008-0033, CX008-0121 |
| R8-199 | MG-245, MG-257, MG-275, MG-756 | Narrative energy planning | metric details / evaluate: present (part 2 of 2) | engineering-only | 4 | CX008-0152, CX017-0002, CX008-0150; CX008-0151; CX008-0153, RR11-0001 |
| R8-200 | MG-441 | Energy curve | metric details / generation: create | engineering-only | 1 | CX015-0439 |
| R8-201 | MG-258, MG-272 | Pitch statistics | metric details / range: present | engineering-only | 1 | CX013-0025 |
| R8-202 | MG-646 | Per-metric validity record (MetricCard data) | metric details / role: present | engineering-only | 1 | RR10-0047 |
| R8-203 | MG-121, MG-148 | Command line | mgl diagnostics / diagnostic: measure | engineering-only | 1 | CX015-0402 |
| R8-204 | MG-156, MG-665 | Canonical formatter | mgl diagnostics / diff: measure | shared | 1 | CX015-0149; R-IDEA-12004 |
| R8-205 | MG-162, MG-750 | MGL studio editor | mgl diagnostics / editor: create | engineering-only | 2 | RR13-0004, RR27-0007 |
| R8-206 | MG-323, MG-352, MG-243 | SQLite adapter | mgl diagnostics / song: persist | engineering-only | 2 | codex-wave-009:244, CX008-0213 |
| R8-207 | MG-018, MG-181 | MIDI validation | mgl diagnostics / validate: guard | engineering-only | 1 | CX016-0326 |
| R8-208 | MG-716, MG-885 | Brief-perturbation robustness harness on the plan path | mgl diagnostics / validate: measure | engineering-only | 1 | CX016-0014 |
| R8-209 | MG-033, MG-620 | Motif transformation | mgl diagnostics / validate: persist | engineering-only | 1 |  |
| R8-210 | MG-173, MG-686, MG-735, MG-881 | Structured outputs | mgl diagnostics / validate: present | engineering-only | 1 | CX015-0211; CX016-0111 |
| R8-211 | MG-267, MG-646, MG-272, MG-733 | Development metrics | motif report: present | engineering-only | 3 | CX012-0191, CX013-0005, CX013-0048 |
| R8-212 | MG-039, MG-092, MG-619 | Groove and swing | motif report / map: track | engineering-only | 1 | CX007-0131; CX008-0039 |
| R8-213 | MG-205, MG-214 | Melody specialist | motif report / plan: create | engineering-only | 1 | CX008-0085 |
| R8-214 | MG-049, MG-214 | Theme recurrence | motif report / plan: interact | engineering-only | 1 | CX015-0458 |
| R8-215 | MG-441 | Energy curve | motif report / plan: persist | engineering-only | 1 | CX008-0216 |
| R8-216 | MG-615 | Theme recurrence for MGL songs | motif report / recurrence: interact | engineering-only | 1 | CX012-0002 |
| R8-217 | MG-703, MG-743 | Album motif map with chance baseline | motif report / recurrence: measure | engineering-only | 1 | CX014-0246 |
| R8-218 | MG-440, MG-687 | Motif lane | motif report / theme: interact | engineering-only | 1 | CX013-0262 |
| R8-219 | MG-617 | Whole-melody metrics | motif report / theme: present | engineering-only | 1 | CX015-0264 |
| R8-220 | MG-562, MG-595 | Crash during manual edit | note provenance / ai: interact | engineering-only | 1 | CX015-0097 |
| R8-221 | MG-378 | Revision metadata | note provenance / authorship: present | engineering-only | 1 | RR12-0022 |
| R8-222 | MG-101, MG-830 | MIDI export package | note provenance / disclosure: include | engineering-only | 1 | CX008-0113 |
| R8-223 | MG-331, MG-496 | MCP bridge | note provenance / revision: guard | engineering-only | 1 | CX008-0050 |
| R8-224 | MG-079, MG-114, MG-220 | Melody metrics | originality_screen.json: guard | engineering-only | 1 | CX015-0265 |
| R8-225 | MG-307 | Music co-creation research | originality_screen.json: measure | engineering-only | 1 | CX015-0249 |
| R8-226 | MG-273 | Metric calibration | originality_screen.json: persist | engineering-only | 1 | CX016-0338 |
| R8-227 | MG-669, MG-687 | Originality screen as a product command | originality_screen.json: present | engineering-only | 1 | CX002-0019 |
| R8-228 | MG-669, MG-893 | Originality screen as a product command | originality_screen.json: screen | engineering-only | 1 | RR12-0001 |
| R8-229 | MG-687, MG-746 | All-voices fingerprints and inner-voice motif search | originality_screen.json / section: present | engineering-only | 1 | CX012-0004 |
| R8-230 | MG-293, MG-329 | Composer workbench | performance report / workbench: create | engineering-only | 1 | RR28-0003 |
| R8-231 | MG-123, MG-549, MG-534, MG-609 | Windows deployment | piano roll screen: create | engineering-only | 4 | CX011-0055, CX015-0109, codex-wave-009:141, codex-wave-009:299 |
| R8-232 | MG-409, MG-411, MG-413 | Track layer model | piano roll screen: guard | engineering-only | 2 | codex-wave-009:266, CX014-0062 |
| R8-233 | MG-412, MG-408, MG-534, MG-422 | Ghost notes | piano roll screen: interact | engineering-only | 8 | R-G-0004; R-G-0012; codex-wave-009:265, codex-wave-009:211; codex-wave-009:404, RR05-0011, codex-wave-009:131, R-C-0009, CX014-0096 ... |
| R8-234 | MG-312, MG-412 | Design system | piano roll screen: measure | engineering-only | 1 | CX013-0098 |
| R8-235 | MG-403 | Theme tokens | piano roll screen: meet | engineering-only | 1 | RR05-0007 |
| R8-236 | MG-410, MG-532, MG-554, MG-596 | Track palette | piano roll screen: persist | engineering-only | 2 | codex-wave-009:210, codex-wave-010:175 |
| R8-237 | MG-431, MG-530, MG-418, MG-436 | Piano roll integration gate | piano roll screen: present | engineering-only | 5 | CX015-0106, codex-wave-009:271, codex-wave-009:276, codex-wave-009:138, CX013-0086 |
| R8-238 | MG-406, MG-521 | Shell integration | piano roll screen / controller: persist | engineering-only | 1 | codex-wave-009:457 |
| R8-239 | MG-212 | Expression specialist | piano roll screen / humanise: create | engineering-only | 1 | CX008-0174 |
| R8-240 | MG-422 | Copy paste duplicate | piano roll screen / paste: interact | engineering-only | 1 | CX013-0094 |
| R8-241 | MG-707, MG-715 | Metamorphic relation library | piano roll screen / transform: interact | engineering-only | 1 | CX015-0194 |
| R8-242 | MG-293, MG-329 | Composer workbench | plan fields: measure | engineering-only | 1 | CX014-0107 |
| R8-243 | MG-328, MG-451 | MGL bridge | plan fields: update | engineering-only | 1 | CX013-0206 |
| R8-244 | MG-681, MG-687, MG-703 | Seeded-fault song set and answer key | plan fields / completeness: present | engineering-only | 1 | CX016-0027 |
| R8-245 | MG-220, MG-361 | Context compression | plan fields / lyrics: measure | engineering-only | 1 | CX008-0138 |
| R8-246 | MG-447, MG-674 | Natural-language brief | plan fields / preview: present | engineering-only | 1 | codex-wave-010:74 |
| R8-247 | MG-248 | Expression generation | plan fields / tempo: create | engineering-only | 1 | CX008-0175 |
| R8-248 | MG-513, MG-716, MG-886 | Tempo and meter playback | plan fields / tempo: interact | engineering-only | 1 | CX017-0016 |
| R8-249 | MG-716, MG-886 | Brief-perturbation robustness harness on the plan path | plan fields / tempo: persist | engineering-only | 1 | CX011-0050 |
| R8-250 | MG-211 | Orchestrator role | plan fields / texture: interact | engineering-only | 1 | CX008-0145 |
| R8-251 | MG-211, MG-515 | Orchestrator role | plan fields / tracks: persist | engineering-only | 1 | CX008-0087 |
| R8-252 | MG-514, MG-567, MG-547, MG-550 | Instrument preview selector | portable archive: present | engineering-only | 2 | CX014-0052, CX014-0089 |
| R8-253 | MG-348, MG-386 | Backup scheduling | portable archive / branch: persist | engineering-only | 1 | codex-wave-009:130 |
| R8-254 | MG-334, MG-586 | Library integration | portable archive / open: interact | engineering-only | 1 | CX011-0052 |
| R8-255 | MG-353, MG-354 | Portable archive | portable archive / open: present | engineering-only | 1 | codex-wave-009:460; codex-wave-010:123 |
| R8-256 | MG-266, MG-764 | Form and recurrence metrics | portable archive / selection: present | engineering-only | 1 | CX015-0183 |
| R8-257 | MG-444, MG-508 | Agent overlay | proposal screen: guard | engineering-only | 1 | R-C-0022 |
| R8-258 | MG-471, MG-832 | Provenance badges | proposal screen: measure | engineering-only | 1 | CX007-0026 |
| R8-259 | MG-330, MG-402, MG-455 | Composer session bridge | proposal screen: persist | engineering-only | 2 | CX015-0098, CX014-0147 |
| R8-260 | MG-455, MG-688, MG-747 | Proposal detail | proposal screen: present | engineering-only | 2 | codex-wave-010:85, CX002-0005; CX008-0211 |
| R8-261 | MG-441, MG-623 | Energy curve | proposal screen: suggest | engineering-only | 1 | RR02-0004 |
| R8-262 | MG-461, MG-473 | Provider handoff UI | proposal screen / handoff: interact | engineering-only | 1 | CX015-0116 |
| R8-263 | MG-361, MG-611, MG-699 | Role context | proposal screen / lineage: measure | engineering-only | 1 | CX015-0111 |
| R8-264 | MG-451, MG-452 | Plan card | proposal screen / plan: interact | engineering-only | 1 | codex-wave-010:80 |
| R8-265 | MG-367, MG-499, MG-427, MG-508 | Guided mode | proposal screen / review: interact | engineering-only | 2 | codex-wave-009:394, codex-wave-009:377 |
| R8-266 | MG-036, MG-222 | Constrained melody search | refusal message: present | engineering-only | 1 | RR12-0021 |
| R8-267 | MG-443 | Region locks | relaxation report: present | engineering-only | 1 | CX015-0022 |
| R8-268 | MG-514 | Instrument preview selector | render output / audio: create | engineering-only | 1 | RR05-0049 |
| R8-269 | MG-099, MG-526 | Qt audio playback | render output / audio: guard | engineering-only | 1 | RR16-0001; RR20-0001 |
| R8-270 | MG-269, MG-596, MG-602 | Audio preview descriptors | render output / instrument: interact | engineering-only | 2 | CX016-0090, RR07-0009; RR07-0010 |
| R8-271 | MG-347, MG-353, MG-492 | Backup creation | render output / midi: interact | engineering-only | 1 | CX015-0275 |
| R8-272 | MG-429, MG-549 | Rendering acceleration | render output / mode: interact | engineering-only | 2 | RR17-0004, RR20-0005 |
| R8-273 | MG-097, MG-294, MG-514, MG-526 | Synth preview abstraction | render output / playback: present | engineering-only | 2 | CX016-0149, CX016-0047 |
| R8-274 | MG-512, MG-526 | Transport state | render output / transport: guard | engineering-only | 1 | codex-wave-009:251 |
| R8-275 | MG-396, MG-513 | Global transport | render output / transport: interact | engineering-only | 1 | codex-wave-009:252 |
| R8-276 | MG-529, MG-537 | Accessible naming | render output / transport: present | engineering-only | 1 | CX013-0087 |
| R8-277 | MG-130, MG-296 | VisualCore and projectM bridge | render output / visual: create | engineering-only | 1 | CX016-0118 |
| R8-278 | MG-296 | VisualCore/projectM interchange | render output / visualiser: guard | engineering-only | 1 | CX015-0277 |
| R8-279 | MG-143, MG-481 | Revised architecture contracts | render output / visualiser: interact | engineering-only | 1 | CX016-0067; CX016-0072 |
| R8-280 | MG-588 | Automatic provider parameters | repair report: measure | engineering-only | 1 | CX016-0182 |
| R8-281 | MG-258, MG-259, MG-260 | Pitch statistics | repair report: present | engineering-only | 1 | CX015-0393 |
| R8-282 | MG-091, MG-280, MG-511, MG-687 | Refinement orchestration | repair report / refinement: measure | engineering-only | 1 | CX015-0130; CX015-0153; CX015-0205; CX015-0239 |
| R8-283 | MG-759, MG-761 | Song-to-song key, tempo and seam relations | repair report / refinement: persist | engineering-only | 1 | CX016-0034 |
| R8-284 | MG-161, MG-162, MG-271, MG-326 | MGL CLI | replay report / parity: present | engineering-only | 2 | CX015-0027; CX015-0139; CX015-0190; CX016-0065; CX016-0066, CX016-0068; CX017-0008; CX017-0009; CX017-0010 |
| R8-285 | MG-322 | Workspace service API | revision diff screen: guard | engineering-only | 1 | CX017-0007 |
| R8-286 | MG-106 | Reproducibility manifest | revision diff screen: present | engineering-only | 1 | CX014-0172 |
| R8-287 | MG-386, MG-390, MG-499 | Revision restore | revision history: interact | engineering-only | 2 | CX013-0308, CX014-0153 |
| R8-288 | MG-391, MG-511, MG-569, MG-327 | History integration | revision history: persist (part 1 of 2) | engineering-only | 6 | CX013-0081, codex-wave-009:277, CX008-0224, CX017-0012, CX012-0126, CX014-0223 |
| R8-289 | MG-374, MG-194, MG-758, MG-764 | Critique revision loop | revision history: persist (part 2 of 2) | engineering-only | 5 | codex-wave-009:136, CX016-0223, CX008-0105, CX008-0055, codex-wave-009:154 |
| R8-290 | MG-379, MG-386, MG-388, MG-507 | Persistent undo | revision history: present | engineering-only | 3 | CX014-0154, CX007-0002, CX012-0241 |
| R8-291 | MG-256, MG-596 | Generator UX | revision history / edit: create | engineering-only | 1 | RR07-0003 |
| R8-292 | MG-540, MG-608 | Manual accessibility review | revision history / edit: meet | engineering-only | 1 | RR04-0019 |
| R8-293 | MG-311, MG-845 | Wireframes | revision history / edit: persist | engineering-only | 1 | RR06-0016 |
| R8-294 | MG-441, MG-669 | Energy curve | revision history / localized: persist | engineering-only | 1 | CX012-0019 |
| R8-295 | MG-349, MG-386 | Restore verification | revision history / parent: persist | engineering-only | 1 | R-B-0019 |
| R8-296 | MG-102 | MusicXML export | revision history / song: create | engineering-only | 1 | E-IDEA-0009 |
| R8-297 | MG-080, MG-263 | Rhythm metrics | rhythm report: present | engineering-only | 1 | CX013-0035 |
| R8-298 | MG-080, MG-263 | Rhythm metrics | rhythm report / lhl: present | engineering-only | 1 | RR11-0005 |
| R8-299 | MG-629, MG-695 | Album layer | rhythm report / plan: persist | engineering-only | 1 | CX008-0140 |
| R8-300 | MG-468, MG-477 | Role task cards | role task schedule: measure | engineering-only | 1 | codex-wave-010:101 |
| R8-301 | MG-313, MG-595 | Error and trust language | role task schedule: present | engineering-only | 1 | codex-wave-009:184 |
| R8-302 | MG-388, MG-654, MG-762 | Candidate promotion | role task schedule / autonomy: measure | engineering-only | 1 | CX015-0184 |
| R8-303 | MG-099 | Qt audio playback | role task schedule / bar: present | engineering-only | 1 | RR17-0003 |
| R8-304 | MG-468, MG-483 | Role task cards | role task schedule / cards: present | engineering-only | 1 | CX013-0218 |
| R8-305 | MG-116, MG-469 | Job manager | role task schedule / jobs: present | engineering-only | 1 | RR05-0056 |
| R8-306 | MG-116, MG-595, MG-469 | Job manager | role task schedule / progress: present | engineering-only | 2 | CX015-0178, CX014-0110 |
| R8-307 | MG-702, MG-765 | Album arc check command and order-profile catalogue | role task schedule / run: persist | engineering-only | 1 | CX007-0012 |
| R8-308 | MG-194, MG-467, MG-303, MG-466 | Transactional edit tools | role task schedule / run: present | engineering-only | 2 | CX007-0062, CX008-0181 |
| R8-309 | MG-155, MG-217 | Exact note directives | scope preview: create | engineering-only | 1 | CX008-0064 |
| R8-310 | MG-328, MG-464, MG-453, MG-508 | MGL bridge | scope preview: interact | engineering-only | 2 | CX014-0060, CX014-0160 |
| R8-311 | MG-208, MG-264 | Bass specialist | scope preview: persist | engineering-only | 1 | CX008-0054 |
| R8-312 | MG-734 | Formatter idempotence and parse-format round-trip property suite | scope preview: present | engineering-only | 1 | CX008-0093 |
| R8-313 | MG-160, MG-750 | MGL preview and dry run | scope preview / fix: interact | engineering-only | 2 | CX015-0189, CX015-0150 |
| R8-314 | MG-054 | Cellular automata | scope preview / pattern: interact | engineering-only | 1 | CX008-0207 |
| R8-315 | MG-039, MG-232 | Groove and swing | scope preview / rest: persist | engineering-only | 1 | CX015-0251 |
| R8-316 | MG-038, MG-264 | Euclidean rhythm | scope preview / rhythm: rotate | engineering-only | 1 | CX008-0166; CX008-0209 |
| R8-317 | MG-244 | Algorithmic form | scope preview / template: interact | engineering-only | 1 | CX016-0129 |
| R8-318 | MG-687, MG-746 | All-voices fingerprints and inner-voice motif search | scope preview / tension: interact | engineering-only | 1 | CX007-0207 |
| R8-319 | MG-266, MG-756 | Form and recurrence metrics | seam table output: present | engineering-only | 1 | CX013-0014 |
| R8-320 | MG-078, MG-646 | Harmony metrics | seam table output / harmony: present | engineering-only | 1 | CX012-0225 |
| R8-321 | MG-398 | Context inspector | seam table output / join: interact | engineering-only | 1 | CX008-0109 |
| R8-322 | MG-756, MG-526 | Seam metrics (frozen before any boundary-aware engine) | seam table output / lab: present | engineering-only | 3 | RR21-0005, CX015-0195, CX016-0170 |
| R8-323 | MG-213, MG-249 | Transition specialist | seam table output / plan: interact | engineering-only | 1 | CX008-0092 |
| R8-324 | MG-441 | Energy curve | seam table output / section: guard | engineering-only | 1 | CX015-0005 |
| R8-325 | MG-341, MG-833 | In-flight uncertainty | session checkpoint: interact | engineering-only | 1 | CX017-0011 |
| R8-326 | MG-322, MG-122 | Workspace service API | session checkpoint: persist | engineering-only | 2 | CX015-0044, RR28-0004 |
| R8-327 | MG-343, MG-346, MG-350, MG-386 | Periodic checkpoint | session checkpoint: present | engineering-only | 3 | codex-wave-009:358; codex-wave-009:359, CX015-0274, RR06-0013 |
| R8-328 | MG-654, MG-690 | CLI and MCP promote and merge | session checkpoint / draft: interact | engineering-only | 1 | CX013-0089 |
| R8-329 | MG-351, MG-386, MG-390 | Power-loss testing | session checkpoint / draft: persist | engineering-only | 1 | codex-wave-019:32 |
| R8-330 | MG-287, MG-730 | Metric validity study | session checkpoint / leap: present | engineering-only | 1 | RR10-0069 |
| R8-331 | MG-345, MG-346, MG-020, MG-122 | Graceful shutdown | session checkpoint / recovery: persist | engineering-only | 2 | RR05-0055, RR28-0001 |
| R8-332 | MG-498, MG-561, MG-343, MG-346 | Before/after note diff | session checkpoint / recovery: present | engineering-only | 3 | CX014-0046, CX013-0142, CX013-0144 |
| R8-333 | MG-347, MG-386, MG-572, MG-586 | Backup creation | start screen: measure | engineering-only | 1 | CX016-0125; CX016-0126 |
| R8-334 | MG-552, MG-586 | Task success harness | start screen: persist | engineering-only | 2 | RR04-0001, P-E-0138 |
| R8-335 | MG-608, MG-828 | Round 4 accessibility gate | start screen: present | engineering-only | 1 | P-E-0003 |
| R8-336 | MG-594 | Contextual AI actions | start screen / create: measure | engineering-only | 1 | RR07-0005 |
| R8-337 | MG-594 | Contextual AI actions | studio screen: bind | engineering-only | 1 | lead:eng-steer-baseline SB-22 |
| R8-338 | MG-832 | Provider cancel and timeouts: one cancel stops one request, paid answers are kept | studio screen: guard | engineering-only | 1 | codex-wave-009:239 |
| R8-339 | MG-424, MG-441, MG-261, MG-322 | Expression lanes | studio screen: interact | engineering-only | 5 | CX015-0026, CX007-0201, P-E-0205, P-E-0110, RR20-0006 |
| R8-340 | MG-402, MG-596 | Responsive layout | studio screen: measure | engineering-only | 1 | CX014-0119 |
| R8-341 | MG-533, MG-608 | Contrast validation | studio screen: meet | engineering-only | 2 | RR17-0007, lead:lead GUI-1 |
| R8-342 | MG-527, MG-531, MG-293, MG-596 | Keyboard action map | studio screen: persist (part 1 of 3) | engineering-only | 7 | codex-wave-009:193, R-D-0001, RR03-0002, CX016-0124, CX008-0099, RR04-0017 ... |
| R8-343 | MG-528, MG-406, MG-596, MG-302 | Focus traversal | studio screen: persist (part 2 of 3) | engineering-only | 7 | CX015-0271, CX014-0129, CX015-0276, CX015-0115, codex-wave-009:393, CX013-0187 ... |
| R8-344 | MG-596, MG-597, MG-395, MG-404 | Main window layout redesign | studio screen: persist (part 3 of 3) | engineering-only | 5 | codex-wave-010:170, CX014-0074, CX013-0113, codex-wave-009:172, codex-wave-009:125 |
| R8-345 | MG-326, MG-062, MG-514, MG-538 | Read models | studio screen: present (part 1 of 2) | engineering-only | 6 | CX008-0049, CX007-0045, CX015-0113, lead:lead GUI-3, codex-wave-009:392, RR05-0054 |
| R8-346 | MG-354, MG-550, MG-398, MG-393 | Archive import | studio screen: present (part 2 of 2) | engineering-only | 6 | RR05-0002, CX007-0183, CX014-0103, CX007-0039, RR17-0005, lead:lead GUI-2 |
| R8-347 | MG-367 | Guided mode | studio screen: run | engineering-only | 1 | codex-wave-009:395 |
| R8-348 | MG-183, MG-687 | Tool registry | studio screen / envelope: present | engineering-only | 1 | CX015-0089; CX016-0114; CX016-0158 |
| R8-349 | MG-309, MG-394 | Information architecture | studio screen / inspector: interact | engineering-only | 1 | CX014-0133 |
| R8-350 | MG-302 | Baseline UX inventory | studio screen / menu: present | engineering-only | 1 | CX015-0117 |
| R8-351 | MG-325, MG-345 | Per-project locking | studio screen / read: interact | engineering-only | 1 | CX013-0122 |
| R8-352 | MG-324, MG-325 | Single writer queue | studio screen / read: present | engineering-only | 1 | CX013-0123 |
| R8-353 | MG-668, MG-923, MG-736 | Adherence instrument in the studio CLI and MCP | studio screen / song: present | engineering-only | 2 | RR13-0007, RR13-0006 |
| R8-354 | MG-470 | Timeline task events | studio screen / timeline: present | engineering-only | 1 | CX008-0102 |
| R8-355 | MG-380, MG-690, MG-097, MG-514 | Named versions | take history: persist | engineering-only | 3 | CX013-0175, CX007-0047, CX007-0020 |
| R8-356 | MG-341, MG-497, MG-647, MG-706 | In-flight uncertainty | take history: present | engineering-only | 4 | CX005-0004; CX008-0047; CX008-0183, CX005-0001, CX007-0258, CX002-0020 |
| R8-357 | MG-105, MG-507, MG-691 | Batch export and library | take history / index: persist | engineering-only | 1 | CX015-0296; CX015-0297; CX015-0298 |
| R8-358 | MG-262, MG-673 | Tonal tension descriptors | tension curve screen: present | engineering-only | 1 | CX013-0012 |
| R8-359 | MG-245, MG-441 | Narrative energy planning | tension curve screen / energy: create | engineering-only | 1 | R-B-0001; R-B-0002; R-G-0006 |
| R8-360 | MG-081, MG-441, MG-623 | Arrangement metrics | tension curve screen / energy: present | engineering-only | 2 | CX013-0061, RR11-0015 |
| R8-361 | MG-599 | Panel help and empty states | user documentation / help: guard | engineering-only | 1 | lead:eng-steer-baseline SB-24 |
| R8-362 | MG-599, MG-605 | Panel help and empty states | user documentation / help: interact | engineering-only | 2 | RR07-0011, CX015-0105 |
| R8-363 | MG-126, MG-574 | User documentation | user documentation / readme: measure | engineering-only | 1 | CX016-0063 |
| R8-364 | MG-263, MG-635 | Rhythmic descriptors | cli command output / diagnose: guard | engineering-only | 1 | CX008-0006; CX008-0018; CX008-0044 |
| R8-365 | MG-689 | Edit-op and lock commands | cli command output / edit: measure | engineering-only | 1 | CX015-0056 |
| R8-366 | MG-662, MG-835, MG-878 | Studio CLI core: command family, JSON envelope, exit codes, dry run | cli command output / midigenesis: create | engineering-only | 1 | P-E-0092 |
| R8-367 | MG-737, MG-740 | Operator transcript as hash-chained evidence | cli command output / op: interact | engineering-only | 1 | CX015-0225 |
| R8-368 | MG-684 | Machine-readable command catalog from the registration table | cli command output / song: measure | engineering-only | 1 | CX008-0124 |
| R8-369 | MG-494 | Resume/retry routing | cli command output / ws: present | engineering-only | 1 | P-E-0020 |
| R8-370 | MG-256 | Generator UX | control response report / sweep: persist | engineering-only | 1 | codex-wave-009:26 |
| R8-371 | MG-832, MG-834 | Provider cancel and timeouts: one cancel stops one request, paid answers are kept | critique findings / round: present | engineering-only | 1 | CX008-0118 |
| R8-372 | MG-340, MG-555 | Request intent journal | experiment record / attempt: bind | engineering-only | 1 | CX016-0290 |
| R8-373 | MG-533, MG-534 | Contrast validation | experiment record / capture: measure | engineering-only | 1 | codex-wave-009:175; codex-wave-009:176; codex-wave-009:403 |
| R8-374 | MG-698 | Property-based schema fuzzing with an independent oracle | experiment record / evidence: guard | engineering-only | 1 | CX015-0085 |
| R8-375 | MG-951 | `mg_evidence run --entry`: the run_experiment.py Context, run folder, checks and song keeping | experiment record / evidence: present | engineering-only | 1 |  |
| R8-376 | MG-737 | Operator transcript as hash-chained evidence | experiment record / operator: present | engineering-only | 1 | CX015-0226 |
| R8-377 | MG-457 | Candidate generation UI | experiment record / run: interact | engineering-only | 1 | CX017-0020 |
| R8-378 | MG-494, MG-175 | Resume/retry routing | experiment record / run: persist | engineering-only | 2 | CX015-0175, CX005-0013 |
| R8-379 | MG-362, MG-490 | Structured result ingestion | experiment record / run: present | engineering-only | 1 | CX007-0225 |
| R8-380 | MG-180 | Session audit and replay | experiment record / workflow: measure | engineering-only | 1 | CX008-0111 |
| R8-381 | MG-498, MG-917 | Before/after note diff | export screen / smf: measure | engineering-only | 1 | RR14-0001 |
| R8-382 | MG-551 | Performance gate | form analysis / performance: measure | engineering-only | 1 | CX007-0049 |
| R8-383 | MG-545, MG-549, MG-542, MG-548 | Interaction latency | form analysis / performance: present | engineering-only | 2 | codex-wave-009:229; codex-wave-009:230, codex-wave-009:439 |
| R8-384 | MG-239 | Reaction-diffusion and automata | lab check report / census: persist | engineering-only | 1 | CX008-0208 |
| R8-385 | MG-331 | MCP bridge | mcp tool reply: guard | engineering-only | 1 | P-E-0101 |
| R8-386 | MG-182 | MCP protocol research | mcp tool reply: present | engineering-only | 1 | CX008-0232 |
| R8-387 | MG-665, MG-831 | Lossless decompile of same-pitch overlapping notes | mgl diagnostics / decompile: create | engineering-only | 1 | P-E-0061 |
| R8-388 | MG-619 | MGL plan lint | mgl diagnostics / guide: guard | engineering-only | 1 | P-E-0062 |
| R8-389 | MG-166, MG-698 | MGL robustness | mgl diagnostics / validate: guard | engineering-only | 1 | RR12-0027 |
| R8-390 | MG-725, MG-874, MG-877, MG-889 | Frozen theory definitions spec and constructed labelled fixtures | mgl diagnostics / validate: measure | engineering-only | 1 | CX015-0032 |
| R8-391 | MG-166, MG-735, MG-201, MG-831 | MGL robustness | mgl diagnostics / validate: present | engineering-only | 3 | P-E-0058, P-E-0143, RR11-0036 |
| R8-392 | MG-669 | Originality screen as a product command | originality_screen.json: measure | shared | 2 | P-E-0172; RR19-0022, R-IDEA-22537:child |
| R8-393 | MG-669 | Originality screen as a product command | originality_screen.json: present | engineering-only | 1 | P-E-0170 |
| R8-394 | MG-669, MG-743 | Originality screen as a product command | originality_screen.json: screen | shared | 2 | R-IDEA-22303:child,  |
| R8-395 | MG-124, MG-523, MG-526, MG-545 | Performance and memory | performance report / bench: present | engineering-only | 1 | CX015-0146; CX015-0212; CX016-0147 |
| R8-396 | MG-545, MG-551 | Interaction latency | performance report / latency: interact | engineering-only | 1 | CX014-0070 |
| R8-397 | MG-430, MG-544, MG-294, MG-514 | Large-score indexing | performance report / latency: measure | engineering-only | 2 | CX013-0083, CX014-0023 |
| R8-398 | MG-124 | Performance and memory | portable archive / project: create | engineering-only | 1 | CX016-0243 |
| R8-399 | MG-349, MG-567 | Restore verification | portable archive / ws: persist | engineering-only | 1 | P-E-0017 |
| R8-400 | MG-123 | Windows deployment | release package: run | engineering-only | 1 | P-E-0202 |
| R8-401 | MG-123, MG-553 | Windows deployment | release package / check: guard | engineering-only | 1 | CX015-0272 |
| R8-402 | MG-119, MG-431, MG-570 | Accessibility and polish | release package / ci: persist | engineering-only | 1 | CX016-0146 |
| R8-403 | MG-198, MG-201 | MCP host configuration | release package / host: persist | engineering-only | 1 | codex-wave-009:107 |
| R8-404 | MG-879 | Warnings for implausible SMF values on import (RP-178 F3-09) | render output: guard | engineering-only | 1 | P-E-0035 |
| R8-405 | MG-092 | Audio evaluation | render output: present | engineering-only | 1 | RR17-0002 |
| R8-406 | MG-670, MG-740 | Plan replay and reproduce for MGL songs | replay report: interact | engineering-only | 1 | CX007-0219 |
| R8-407 | MG-019, MG-106 | Deterministic random streams | replay report / cross: measure | engineering-only | 1 | CX014-0211 |
| R8-408 | MG-345, MG-346 | Graceful shutdown | replay report / shell: measure | engineering-only | 1 | CX014-0097 |
| R8-409 | MG-762, MG-922 | Decision log and promotion guard | role task schedule / auto: present | engineering-only | 1 | RR21-0006 |
| R8-410 | MG-116 | Job manager | role task schedule / job: present | engineering-only | 1 | CX008-0084 |
| R8-411 | MG-740, MG-958 | Deterministic agent-free operator replay | role task schedule / run: interact | engineering-only | 1 | CX007-0034 |
| R8-412 | MG-361, MG-692 | Role context | role task schedule / tool: present | engineering-only | 1 | codex-wave-009:313 |
| R8-413 | MG-008, MG-609 | Continuous integration | user documentation: persist | research-only | 1 | R-IDEA-31302 |
| R8-414 | MG-342 | Manual edit autosave | user documentation / ai: present | research-only | 1 | R-IDEA-6140 |
| R8-415 | MG-684 | Machine-readable command catalog from the registration table | user documentation / help: persist | engineering-only | 1 | CX015-0072 |
| R8-416 | MG-609 | Native screenshot re-capture | user documentation / kept: persist | research-only | 1 | R-IDEA-6029 |
| R8-417 | MG-553 | New user workflow | user documentation / readme: measure | engineering-only | 1 | CX008-0132 |
| R8-418 | MG-637 | Plan directive realization | user documentation / readme: persist | research-only | 1 | R-IDEA-31520 |
| R8-419 | MG-637 | Plan directive realization | user documentation / songwriter: guard | engineering-only | 1 | P-E-0173; RR19-0008 |
| R8-420 | MG-605 | Panel reference | user documentation / ux: measure | engineering-only | 1 | RR06-0001 |
| R8-421 | MG-632 | Owner preference loop | a/b compare screen / order: bind | engineering-only | 1 | CX015-0354 |
| R8-422 | MG-054, MG-241 | Cellular automata | control response report: create | engineering-only | 1 | CX008-0203; CX008-0205; codex-wave-009:90 |
| R8-423 | MG-042, MG-234 | Bass generator | control response report / seed: guard | engineering-only | 1 | CX008-0034; CX008-0041 |
| R8-424 | MG-748, MG-749 | Counterfactual planted-fault critique harness | critique findings: present | engineering-only | 1 | CX008-0126 |
| R8-425 | MG-671 | Recurrence ceilings and guards on campaigns | experiment record / campaign: guard | engineering-only | 1 | P-E-0178 |
| R8-426 | MG-270 | Originality and diversity | experiment record / diversity: measure | engineering-only | 1 | CX008-0180 |
| R8-427 | MG-467 | Role catalog view | experiment record / index: interact | engineering-only | 1 | CX015-0204 |
| R8-428 | MG-642 | Real song production check | experiment record / run: guard | engineering-only | 1 | CX016-0053 |
| R8-429 | MG-687 | All-voices fingerprints and inner-voice motif search | experiment report: interact | engineering-only | 1 | CX007-0133 |
| R8-430 | MG-221, MG-367, MG-555 | Composer session UI | experiment report: measure | engineering-only | 1 | CX015-0118 |
| R8-431 | MG-494 | Resume/retry routing | experiment report: present | engineering-only | 1 | CX016-0288 |
| R8-432 | MG-764 | Diversity-preserving candidate selection | experiment report / audit: guard | engineering-only | 1 | P-E-0148; RR19-0019 |
| R8-433 | MG-682, MG-758 | Located repair and resample strategies for the loop | experiment report / chart: present | engineering-only | 1 | CX015-0135 |
| R8-434 | MG-666, MG-760 | Preregistered experiment runner | experiment report / compare: present | engineering-only | 1 | RR11-0011 |
| R8-435 | MG-084, MG-674 | Prompt adherence | experiment report / comparison: interact | engineering-only | 1 | CX007-0236 |
| R8-436 | MG-714, MG-904 | Multiverse and specification-curve engine | experiment report / multiverse: present | engineering-only | 1 | CX016-0019 |
| R8-437 | MG-287 | Metric validity study | experiment report / split: guard | engineering-only | 1 | P-E-0160; RR19-0020 |
| R8-438 | MG-287, MG-646, MG-623 | Metric validity study | experiment report / validity: guard | engineering-only | 2 | R-B-0033, R-B-0036 |
| R8-439 | MG-215, MG-250 | Genre specialist | lab rank output: guard | engineering-only | 1 | CX008-0163 |
| R8-440 | MG-749 | Explanation consistency across seeds and repeats | metric details / delta: run | engineering-only | 1 | CX015-0159 |
| R8-441 | MG-273, MG-264 | Metric calibration | metric details / evaluate: present | engineering-only | 2 | CX008-0040, CX008-0167 |
| R8-442 | MG-137 | Baseline evidence reconciliation | metric details / migration: persist | engineering-only | 1 | CX016-0048 |
| R8-443 | MG-648 | Package export fidelity report | metric details / sensitivity: guard | engineering-only | 1 | CX007-0240 |
| R8-444 | MG-287, MG-646 | Metric validity study | metric details / validity: run | engineering-only | 1 | RR11-0031 |
| R8-445 | MG-028 | Tension and resolution | mgl diagnostics / checker: present | engineering-only | 1 | CX016-0013 |
| R8-446 | MG-442 | Arrangement templates | adaptation report: present | engineering-only | 1 | RR15-0014 |
| R8-447 | MG-193, MG-673 | Evolution tools | candidate chooser: interact | engineering-only | 1 | P-E-0163; RR19-0004 |
| R8-448 | MG-356, MG-372 | Persistence end-to-end | candidate chooser: persist | engineering-only | 1 | CX015-0007 |
| R8-449 | MG-339, MG-363 | Durable proposal receipt | candidate chooser / inbox: persist | engineering-only | 1 | CX013-0158 |
| R8-450 | MG-049, MG-214, MG-615 | Theme recurrence | candidate chooser / selection: persist | engineering-only | 1 | CX015-0051 |
| R8-451 | MG-085 | Originality screening | candidate chooser / variation: measure | engineering-only | 1 | CX014-0207 |
| R8-452 | MG-623 | Song-level metrics | critique findings: create | engineering-only | 1 | R-B-0014 |
| R8-453 | MG-725, MG-742 | Frozen theory definitions spec and constructed labelled fixtures | critique findings: measure | engineering-only | 1 | RR08-0017 |
| R8-454 | MG-272, MG-749 | Metric localization | critique findings: persist | engineering-only | 1 | RR12-0009 |
| R8-455 | MG-030, MG-247, MG-374, MG-731 | Instrument knowledge | critique findings: present | engineering-only | 2 | E-IDEA-0023, P-E-0177 |
| R8-456 | MG-219, MG-682 | Critique iteration | critique findings / round: persist | engineering-only | 1 | R-B-0010 |
| R8-457 | MG-011 | Time model | daw roundtrip report: persist | engineering-only | 1 | CX008-0060 |
| R8-458 | MG-559, MG-633 | Crash after dispatch | experiment record / index: persist | engineering-only | 1 | E-IDEA-0013 |
| R8-459 | MG-498 | Before/after note diff | experiment record / pipeline: present | engineering-only | 1 | CX016-0095 |
| R8-460 | MG-611 | Role tool sets and tool-use prompting | experiment record / studio: guard | engineering-only | 1 | CX015-0088 |
| R8-461 | MG-749 | Explanation consistency across seeds and repeats | experiment report / comparison: interact | engineering-only | 1 | P-E-0168; RR19-0021 |
| R8-462 | MG-631, MG-749 | Two-order LLM judge | experiment report / judge: guard | engineering-only | 1 | CX016-0079 |
| R8-463 | MG-516, MG-526 | Track mixer | export screen / mixer: measure | engineering-only | 1 | CX014-0020 |
| R8-464 | MG-214, MG-245, MG-653, MG-894 | Form specialist | export screen / song: create | engineering-only | 2 | P-E-0154; RR19-0006, RR07-0016 |
| R8-465 | MG-245, MG-441 | Narrative energy planning | export screen / song: persist | engineering-only | 1 | CX011-0075 |
| R8-466 | MG-830 | MIDI fidelity: markers, key changes and one export report for every MIDI path | export screen / song: present | research-only | 1 | R-IDEA-11516; R-IDEA-22002:child |
| R8-467 | MG-266, MG-920 | Form and recurrence metrics | form analysis: guard | engineering-only | 1 | CX013-0010 |
| R8-468 | MG-917, MG-920 | `studio smf dump`, `studio smf diff` and `studio smf write` | form analysis: present | engineering-only | 1 | CX013-0342 |
| R8-469 | MG-245, MG-638 | Narrative energy planning | form analysis / realised: raise | engineering-only | 1 | CX011-0045 |
| R8-470 | MG-011 | Time model | form analysis / time: guard | engineering-only | 1 | RR05-0013 |
| R8-471 | MG-033, MG-703 | Motif transformation | form analysis / transformation: measure | engineering-only | 1 | RR16-0010 |
| R8-472 | MG-053 | Fibonacci and integer sequences | generator output: guard | engineering-only | 1 | CX008-0246 |
| R8-473 | MG-208, MG-264 | Bass specialist | generator output / bass: measure | engineering-only | 1 | RR02-0003 |
| R8-474 | MG-715, MG-884 | Engine, analyzer and export metamorphic suite | generator output / guitar: create | engineering-only | 1 | E-IDEA-0010 |
| R8-475 | MG-620, MG-621 | Harmony-aware themes | generator output / melody: create | engineering-only | 1 | P-E-0145; RR19-0005 |
| R8-476 | MG-036, MG-222 | Constrained melody search | generator output / melody: guard | engineering-only | 1 | P-E-0153; RR19-0002 |
| R8-477 | MG-079, MG-260, MG-620 | Melody metrics | generator output / melody: re | engineering-only | 1 | CX015-0004; CX016-0036 |
| R8-478 | MG-607 | Real provider connect check | generator output / song: guard | research-only | 1 | R-IDEA-31333 |
| R8-479 | MG-760 | Boundary-aware melody engine | harmony analysis report / cadence: present | engineering-only | 1 | CX013-0042 |
| R8-480 | MG-620, MG-621, MG-623 | Harmony-aware themes | harmony analysis report / chord: guard | engineering-only | 1 | codex-wave-010:215 |
| R8-481 | MG-078, MG-646 | Harmony metrics | harmony analysis report / chord: interact | engineering-only | 1 | CX012-0219 |
| R8-482 | MG-620, MG-621 | Harmony-aware themes | harmony analysis report / chord: measure | engineering-only | 1 | CX007-0132 |
| R8-483 | MG-078, MG-646 | Harmony metrics | harmony analysis report / harmonic: measure | engineering-only | 1 | CX012-0218 |
| R8-484 | MG-078, MG-646 | Harmony metrics | harmony analysis report / harmonic: present | engineering-only | 1 | CX012-0224 |
| R8-485 | MG-668 | Adherence instrument in the studio CLI and MCP | harmony analysis report / key: measure | research-only | 1 | R-IDEA-22612:child |
| R8-486 | MG-617 | Whole-melody metrics | harmony analysis report / melody: measure | engineering-only | 1 | RR11-0019 |
| R8-487 | MG-262, MG-733 | Tonal tension descriptors | harmony analysis report / pitch: interact | engineering-only | 1 | CX013-0058 |
| R8-488 | MG-261, MG-725 | Voice-leading descriptors | harmony analysis report / theory: measure | engineering-only | 1 | CX015-0198 |
| R8-489 | MG-081, MG-733 | Arrangement metrics | harmony analysis report / voicing: present | engineering-only | 1 | CX013-0065 |
| R8-490 | MG-023 | Roman numeral harmony | lab check report / metamorphic: guard | engineering-only | 1 | CX015-0142 |
| R8-491 | MG-080, MG-661, MG-287, MG-730 | Rhythm metrics | lab rank output / ranking: measure | engineering-only | 2 | R-B-0003, CX013-0017 |
| R8-492 | MG-201 | MCP end-to-end | mcp tool reply: present | engineering-only | 1 | codex-wave-009:106 |
| R8-493 | MG-186, MG-191 | Read-only inspection tools | mcp tool reply / route: bind | engineering-only | 1 | CX016-0297 |
| R8-494 | MG-377, MG-384, MG-385 | Revision graph | merge report: guard | engineering-only | 1 | CX013-0172 |
| R8-495 | MG-346, MG-497, MG-560 | Startup recovery | merge report: present | engineering-only | 1 | CX015-0126 |
| R8-496 | MG-258, MG-730, MG-259, MG-733 | Pitch statistics | metric details: present | engineering-only | 2 | CX013-0023, CX013-0007 |
| R8-497 | MG-081, MG-733 | Arrangement metrics | metric details / articulation: interact | engineering-only | 1 | CX013-0066 |
| R8-498 | MG-733 | Metric documentation cards | metric details / contour: present | engineering-only | 1 | CX013-0015 |
| R8-499 | MG-383, MG-498 | Version diff | metric details / delta: guard | engineering-only | 1 | CX015-0196 |
| R8-500 | MG-441, MG-756 | Energy curve | metric details / density: present | engineering-only | 1 | RR11-0013 |
| R8-501 | MG-441, MG-623 | Energy curve | metric details / dynamics: interact | engineering-only | 1 | CX013-0196 |
| R8-502 | MG-687 | All-voices fingerprints and inner-voice motif search | metric details / evaluate: guard | engineering-only | 1 | CX007-0148 |
| R8-503 | MG-083, MG-268 | Expression metrics | metric details / evaluate: include | engineering-only | 1 | CX016-0137 |
| R8-504 | MG-258, MG-263 | Pitch statistics | metric details / evaluate: interact | engineering-only | 1 | CX015-0013 |
| R8-505 | MG-231, MG-264, MG-253, MG-261 | Rhythm grammar | metric details / evaluate: measure | engineering-only | 3 | CX008-0173, CX015-0095, CX008-0164 |
| R8-506 | MG-207, MG-623 | Rhythm specialist | metric details / evaluate: present | engineering-only | 2 | CX008-0178, codex-wave-009:103 |
| R8-507 | MG-081, MG-733 | Arrangement metrics | metric details / orchestration: measure | engineering-only | 1 | CX013-0063 |
| R8-508 | MG-885 | MG-753 quantisation guard checks onsets only (MG-756 red team B2) | metric details / relations: present | engineering-only | 1 | RR11-0028 |
| R8-509 | MG-220 | Context compression | metric details / score: persist | engineering-only | 1 | CX008-0056 |
| R8-510 | MG-081, MG-733 | Arrangement metrics | metric details / texture: include | engineering-only | 1 | CX013-0064 |
| R8-511 | MG-157 | MGL compiler | mgl diagnostics / compiled: persist | research-only | 1 | R-IDEA-11512; R-IDEA-11712; R-IDEA-20707:child; R-IDEA-22056:child |
| R8-512 | MG-173, MG-489 | Structured outputs | mgl diagnostics / validate: present | engineering-only | 1 | CX008-0222 |
| R8-513 | MG-049, MG-680, MG-703 | Theme recurrence | motif report: create | engineering-only | 1 | P-E-0146; RR19-0007 |
| R8-514 | MG-079, MG-630 | Melody metrics | motif report / development: present | engineering-only | 1 | CX015-0006 |
| R8-515 | MG-049, MG-222, MG-680 | Theme recurrence | motif report / feasibility: guard | engineering-only | 1 | CX015-0001 |
| R8-516 | MG-615, MG-623 | Theme recurrence for MGL songs | motif report / metrics: measure | engineering-only | 1 | RR11-0016 |
| R8-517 | MG-266, MG-703 | Form and recurrence metrics | motif report / recurrence: interact | engineering-only | 1 | CX014-0193 |
| R8-518 | MG-615, MG-687, MG-680, MG-703 | Theme recurrence for MGL songs | motif report / return: measure | engineering-only | 2 | CX013-0013, codex-wave-010:199 |
| R8-519 | MG-615 | Theme recurrence for MGL songs | motif report / theme: measure | research-only | 1 | R-IDEA-21204:child |
| R8-520 | MG-378, MG-471 | Revision metadata | note provenance / authorship: persist | engineering-only | 1 | P-E-0151; RR19-0026 |
| R8-521 | MG-505, MG-507, MG-645 | Revision request | note provenance / revision: persist | shared | 2 | CX015-0024, R-IDEA-11609:res1; R-IDEA-21403:child |
| R8-522 | MG-1110, MG-687 | FB-076 Brief overlap-audit tool (`mg_evidence`, counts only) | originality_screen.json / fingerprint: persist | engineering-only | 1 | CX012-0050 |
| R8-523 | MG-311 | Wireframes | piano roll screen: persist | engineering-only | 1 | CX014-0150 |
| R8-524 | MG-623, MG-635 | Song-level metrics | piano roll screen / snap: present | engineering-only | 1 | codex-wave-010:216 |
| R8-525 | MG-379, MG-545, MG-342 | Persistent undo | piano roll screen / undo: persist | engineering-only | 2 | CX013-0114, CX013-0141 |
| R8-526 | MG-044, MG-211 | Accompaniment | plan fields / roles: guard | engineering-only | 1 | CX016-0143 |
| R8-527 | MG-553, MG-564 | New user workflow | portable archive / project: persist | engineering-only | 1 | CX015-0279 |
| R8-528 | MG-362, MG-614, MG-527, MG-541 | Structured result ingestion | proposal screen: persist | engineering-only | 2 | P-E-0081, CX014-0042 |
| R8-529 | MG-391, MG-560, MG-688, MG-699 | History integration | proposal screen / approval: guard | engineering-only | 2 | CX015-0037, CX015-0140 |
| R8-530 | MG-739 | LLM-plan diagnostic taxonomy from stored Round 5 attempts | repair report: guard | engineering-only | 1 | CX015-0207 |
| R8-531 | MG-625, MG-682 | Prompt kit in the product | repair report: measure | engineering-only | 1 | codex-wave-010:205 |
| R8-532 | MG-374, MG-625 | Critique revision loop | repair report: present | engineering-only | 1 | codex-wave-010:204 |
| R8-533 | MG-162, MG-361, MG-625, MG-751 | MGL studio editor | repair report / prompt: create | engineering-only | 1 | CX015-0422; CX015-0452 |
| R8-534 | MG-625 | Prompt kit in the product | repair report / request: create | research-only | 1 | R-IDEA-22054:child |
| R8-535 | MG-015, MG-101, MG-131 | MIDI SMF writer | revision diff screen: guard | engineering-only | 1 | CX016-0062 |
| R8-536 | MG-267 | Development metrics | revision diff screen / refine: persist | engineering-only | 1 | E-IDEA-0032 |
| R8-537 | MG-340, MG-374, MG-692, MG-697 | Request intent journal | revision history: create | engineering-only | 1 | P-E-0166; RR19-0009 |
| R8-538 | MG-655 | Note-level section locks and declared scope | revision history: guard | research-only | 2 | R-IDEA-22444:child, R-IDEA-22007:child; R-IDEA-22330:child; R-IDEA-22717 |
| R8-539 | MG-670, MG-654, MG-658, MG-702 | Plan replay and reproduce for MGL songs | revision history: persist | shared | 5 | CX008-0127, R-IDEA-7433:copy2; R-IDEA-11603:res1; R-IDEA-20702:child, CX015-0031, CX016-0003, CX013-0286 |
| R8-540 | MG-313, MG-338 | Error and trust language | revision history: present | engineering-only | 1 | codex-wave-009:185 |
| R8-541 | MG-194, MG-731, MG-878 | Transactional edit tools | revision history / workspace: interact | engineering-only | 1 | CX016-0128 |
| R8-542 | MG-287, MG-646, MG-730 | Metric validity study | rhythm report: interact | engineering-only | 1 | CX013-0031 |
| R8-543 | MG-263 | Rhythmic descriptors | rhythm report: persist | engineering-only | 1 | CX013-0038 |
| R8-544 | MG-263 | Rhythmic descriptors | rhythm report / accent: measure | engineering-only | 1 | RR11-0032 |
| R8-545 | MG-747 | Critique-check studio command, MCP tool and commentary guard | role task schedule: guard | engineering-only | 1 | RR19-0012 |
| R8-546 | MG-452, MG-505 | Plan editing | role task schedule: update | engineering-only | 1 | codex-wave-010:132 |
| R8-547 | MG-375 | Full song workflow | role task schedule / tool: persist | research-only | 1 | R-IDEA-42301:res1 |
| R8-548 | MG-375 | Full song workflow | role task schedule / tools: persist | research-only | 1 | R-IDEA-8033; R-IDEA-11262 |
| R8-549 | MG-617 | Whole-melody metrics | scope preview / catalog: persist | research-only | 1 | R-IDEA-40614 |
| R8-550 | MG-359 | Session lifecycle | session checkpoint: measure | engineering-only | 1 | CX013-0207 |
| R8-551 | MG-345, MG-494 | Graceful shutdown | session checkpoint: persist | engineering-only | 1 | codex-wave-009:122 |
| R8-552 | MG-338, MG-350 | Atomic revision commit | session checkpoint / save: resolve | engineering-only | 1 | CX013-0137 |
| R8-553 | MG-685, MG-691 | Provider, consent and budget commands (offline default, mock and replay) | studio screen / action: guard | research-only | 1 | R-IDEA-40612 |
| R8-554 | MG-028, MG-441 | Tension and resolution | tension curve screen: interact | engineering-only | 1 | CX013-0056 |
| R8-555 | MG-830 | MIDI fidelity: markers, key changes and one export report for every MIDI path | track locks / lock: measure | engineering-only | 1 | CX008-0114 |
| R8-556 | MG-375 | Full song workflow | user documentation / source: persist | research-only | 1 | R-IDEA-43915; R-IDEA-11846 |
| R8-557 | MG-144, MG-159 | Security threat model | user documentation / threat: persist | engineering-only | 2 | RR16-0018, RR20-0007 |
| R8-558 | MG-003 | Dependency manifest | measure | research-only | 1 | R-IDEA-6306 |
| R8-559 | MG-039 | Groove and swing | create | research-only | 1 | R-IDEA-41909:res1 |
| R8-560 | MG-050 | Humanization | create | research-only | 1 | R-IDEA-42222 |
| R8-561 | MG-059 | Algorithm catalog | create | research-only | 1 | R-IDEA-40400 |
| R8-562 | MG-064 | Prompt compiler | measure | research-only | 1 | R-IDEA-6237 |
| R8-563 | MG-064 | Prompt compiler | create | research-only | 1 | R-IDEA-6315 |
| R8-564 | MG-081 | Arrangement metrics | present | research-only | 1 | R-IDEA-41305:res1 |
| R8-565 | MG-091 | Refinement orchestration | create | research-only | 1 | R-IDEA-42228 |
| R8-566 | MG-098 | FluidSynth integration | persist | research-only | 1 | R-IDEA-6199 |
| R8-567 | MG-098 | FluidSynth integration | other | research-only | 1 | R-IDEA-6202 |
| R8-568 | MG-102 | MusicXML export | create | research-only | 2 | R-IDEA-7333:res1, R-IDEA-7510:res1 |
| R8-569 | MG-102 | MusicXML export | persist | research-only | 2 | R-IDEA-7399:res2, R-IDEA-7478:res2 |
| R8-570 | MG-103 | Production bundle | create | research-only | 1 | R-IDEA-6318 |
| R8-571 | MG-104 | DAW compatibility | create | research-only | 1 | R-IDEA-6167 |
| R8-572 | MG-106 | Reproducibility manifest | interact | research-only | 1 | R-IDEA-6186 |
| R8-573 | MG-109 | Arrangement timeline | measure | research-only | 1 | R-IDEA-6229 |
| R8-574 | MG-113 | Selective regeneration | guard | research-only | 1 | R-IDEA-41630 |
| R8-575 | MG-118 | Project library | present | research-only | 1 | R-IDEA-6311 |
| R8-576 | MG-120 | Extension SDK | interact | research-only | 1 | R-IDEA-6189 |
| R8-577 | MG-121 | Command line | guard | research-only | 1 | R-IDEA-6316 |
| R8-578 | MG-123 | Windows deployment | create | research-only | 1 | R-IDEA-6154 |
| R8-579 | MG-128 | End-to-end hybrid composition | create | research-only | 2 | R-IDEA-6187, R-IDEA-6261 |
| R8-580 | MG-131 | Audiovisual production | create | research-only | 1 | R-IDEA-6320 |
| R8-581 | MG-133 | License release audit | other | research-only | 2 | R-IDEA-30375, R-IDEA-41358:res1 |
| R8-582 | MG-139 | Provider networking policy | create | research-only | 1 | R-IDEA-7764 |
| R8-583 | MG-143 | Revised architecture contracts | other | research-only | 2 | R-IDEA-6110, R-IDEA-6174 |
| R8-584 | MG-147 | MGL design contract | create | research-only | 1 | R-IDEA-6420 |
| R8-585 | MG-158 | MGL decompiler | create | research-only | 1 | R-IDEA-41407:res1 |
| R8-586 | MG-159 | MGL patches | interact | research-only | 1 | R-IDEA-41627 |
| R8-587 | MG-159 | MGL patches | other | research-only | 1 | R-IDEA-41633 |
| R8-588 | MG-161 | MGL CLI | guard | research-only | 1 | R-IDEA-6426 |
| R8-589 | MG-169 | Secure API credentials | interact | research-only | 2 | R-IDEA-6141, R-IDEA-6216 |
| R8-590 | MG-171 | Network consent | create | research-only | 1 | R-IDEA-6165 |
| R8-591 | MG-173 | Structured outputs | measure | research-only | 1 | R-IDEA-41602 |
| R8-592 | MG-176 | Cost and rate budget | interact | research-only | 1 | R-IDEA-6134 |
| R8-593 | MG-177 | Provider resilience | measure | research-only | 1 | R-IDEA-41653 |
| R8-594 | MG-177 | Provider resilience | interact | research-only | 1 | R-IDEA-6259 |
| R8-595 | MG-179 | Privacy and retention | present | research-only | 2 | R-IDEA-30350, R-IDEA-30726 |
| R8-596 | MG-180 | Session audit and replay | measure | research-only | 1 | R-IDEA-41649 |
| R8-597 | MG-181 | Actual provider smoke | interact | research-only | 1 | R-IDEA-6145 |
| R8-598 | MG-183 | Tool registry | interact | research-only | 1 | R-IDEA-6180 |
| R8-599 | MG-184 | MCP stdio transport | other | research-only | 1 | R-IDEA-6143 |
| R8-600 | MG-192 | Evaluation tools | guard | research-only | 1 | R-IDEA-6405 |
| R8-601 | MG-201 | MCP end-to-end | create | research-only | 1 | R-IDEA-6300 |
| R8-602 | MG-216 | Independent critic | present | research-only | 1 | R-IDEA-6580 |
| R8-603 | MG-218 | Agent coordination | persist | research-only | 1 | R-IDEA-6554 |
| R8-604 | MG-219 | Critique iteration | guard | research-only | 2 | R-IDEA-41631, R-IDEA-6295 |
| R8-605 | MG-221 | Composer session UI | create | research-only | 1 | R-IDEA-6163 |
| R8-606 | MG-222 | Constrained melody search | interact | research-only | 1 | R-IDEA-40403 |
| R8-607 | MG-223 | Motivic transformation library | create | research-only | 2 | R-IDEA-30511, R-IDEA-40402 |
| R8-608 | MG-228 | Tonal motion | create | research-only | 1 | R-IDEA-40410 |
| R8-609 | MG-229 | Counterpoint expansion | other | research-only | 1 | R-IDEA-40404 |
| R8-610 | MG-233 | Percussion composition | other | research-only | 1 | R-IDEA-40406 |
| R8-611 | MG-234 | Bass interaction | guard | research-only | 1 | R-IDEA-40405 |
| R8-612 | MG-237 | Integer sequence research | other | research-only | 1 | R-IDEA-40408 |
| R8-613 | MG-243 | Minimalism and phase | interact | research-only | 1 | R-IDEA-40409 |
| R8-614 | MG-248 | Expression generation | interact | research-only | 1 | R-IDEA-40411 |
| R8-615 | MG-250 | Genre profiles | measure | research-only | 1 | R-IDEA-6195 |
| R8-616 | MG-251 | Arrangement template catalog | create | research-only | 1 | R-IDEA-41669:res1 |
| R8-617 | MG-251 | Arrangement template catalog | present | research-only | 1 | R-IDEA-6146 |
| R8-618 | MG-252 | Catalog integration | persist | research-only | 2 | R-IDEA-6117, R-IDEA-6184 |
| R8-619 | MG-252 | Catalog integration | present | research-only | 1 | R-IDEA-6321 |
| R8-620 | MG-252 | Catalog integration | other | research-only | 1 | R-IDEA-6452 |
| R8-621 | MG-255 | Generator discovery lab | present | engineering-only | 3 | CX008-0007/b1, CX008-0011/b1, CX008-0042/b1 |
| R8-622 | MG-256 | Generator UX | interact | research-only | 1 | R-IDEA-31354 |
| R8-623 | MG-257 | Metric baseline audit | present | research-only | 1 | R-IDEA-6118 |
| R8-624 | MG-264 | Cross-track groove descriptors | measure | research-only | 1 | R-IDEA-41672 |
| R8-625 | MG-266 | Form and recurrence metrics | measure | research-only | 2 | R-IDEA-30378, R-IDEA-41609 |
| R8-626 | MG-266 | Form and recurrence metrics | persist | research-only | 1 | R-IDEA-41607 |
| R8-627 | MG-274 | Multiobjective ranking | present | research-only | 1 | R-IDEA-41663 |
| R8-628 | MG-274 | Multiobjective ranking | measure | research-only | 1 | R-IDEA-41664 |
| R8-629 | MG-279 | Diversity search | persist | research-only | 1 | R-IDEA-41666 |
| R8-630 | MG-282 | Campaign improvements | present | research-only | 1 | R-IDEA-6159 |
| R8-631 | MG-286 | Comparative benchmark | guard | research-only | 1 | R-IDEA-7665 |
| R8-632 | MG-293 | Composer workbench | create | research-only | 1 | R-IDEA-6128 |
| R8-633 | MG-295 | MIDI production enhancements | create | research-only | 1 | R-IDEA-41638 |
| R8-634 | MG-322 | Workspace service API | create | research-only | 2 | R-IDEA-6175, R-IDEA-6177 |
| R8-635 | MG-331 | MCP bridge | measure | research-only | 1 | R-IDEA-6343 |
| R8-636 | MG-332 | CLI bridge | interact | research-only | 1 | R-IDEA-6331 |
| R8-637 | MG-333 | Legacy import | create | research-only | 1 | R-IDEA-6334 |
| R8-638 | MG-340 | Request intent journal | persist | research-only | 1 | R-IDEA-6136 |
| R8-639 | MG-341 | In-flight uncertainty | interact | research-only | 1 | R-IDEA-30735 |
| R8-640 | MG-346 | Startup recovery | present | research-only | 1 | R-IDEA-6310 |
| R8-641 | MG-347 | Backup creation | persist | research-only | 1 | R-IDEA-6350 |
| R8-642 | MG-350 | Disk failure handling | interact | research-only | 1 | R-IDEA-42010 |
| R8-643 | MG-351 | Power-loss testing | persist | research-only | 1 | R-IDEA-30719 |
| R8-644 | MG-351 | Power-loss testing | guard | research-only | 1 | R-IDEA-6349 |
| R8-645 | MG-353 | Portable archive | persist | research-only | 4 | R-IDEA-41423:res2, R-IDEA-41644:res1, R-IDEA-6351, R-IDEA-7506 |
| R8-646 | MG-355 | Portable transcript option | persist | research-only | 1 | R-IDEA-6215 |
| R8-647 | MG-364 | Dependency invalidation | persist | research-only | 2 | R-IDEA-30527, R-IDEA-41411 |
| R8-648 | MG-365 | Conflict resolution | interact | research-only | 1 | R-IDEA-41625 |
| R8-649 | MG-367 | Guided mode | interact | research-only | 1 | R-IDEA-6129 |
| R8-650 | MG-373 | Parallel role execution | present | research-only | 1 | R-IDEA-30720 |
| R8-651 | MG-374 | Critique revision loop | measure | research-only | 1 | R-IDEA-41613 |
| R8-652 | MG-374 | Critique revision loop | present | research-only | 1 | R-IDEA-41626 |
| R8-653 | MG-374 | Critique revision loop | persist | research-only | 1 | R-IDEA-41658 |
| R8-654 | MG-377 | Revision graph | persist | research-only | 1 | R-IDEA-41642 |
| R8-655 | MG-377 | Revision graph | present | research-only | 1 | R-IDEA-6178 |
| R8-656 | MG-382 | Branch switch | persist | research-only | 1 | R-IDEA-6230 |
| R8-657 | MG-383 | Version diff | present | research-only | 1 | R-IDEA-41685:res1 |
| R8-658 | MG-385 | Three-way conflict UI contract | persist | research-only | 1 | R-IDEA-41643 |
| R8-659 | MG-385 | Three-way conflict UI contract | present | research-only | 1 | R-IDEA-42209 |
| R8-660 | MG-407 | Render architecture | persist | research-only | 1 | R-IDEA-6179 |
| R8-661 | MG-411 | Multi-track renderer | persist | research-only | 1 | R-IDEA-6223 |
| R8-662 | MG-424 | Expression lanes | create | research-only | 1 | R-IDEA-6227 |
| R8-663 | MG-427 | Proposal overlay | present | research-only | 1 | R-IDEA-6228 |
| R8-664 | MG-463 | Cost and token view | present | research-only | 2 | R-IDEA-30351, R-IDEA-7859 |
| R8-665 | MG-463 | Cost and token view | interact | research-only | 1 | R-IDEA-41651:res1 |
| R8-666 | MG-471 | Provenance badges | present | research-only | 2 | R-IDEA-30372, R-IDEA-7788 |
| R8-667 | MG-471 | Provenance badges | create | research-only | 1 | R-IDEA-30579 |
| R8-668 | MG-471 | Provenance badges | persist | research-only | 1 | R-IDEA-41307:res1 |
| R8-669 | MG-471 | Provenance badges | other | research-only | 1 | R-IDEA-41685:res2 |
| R8-670 | MG-482 | Unified provider factory | interact | research-only | 4 | R-IDEA-31350, R-IDEA-6108, R-IDEA-6127, R-IDEA-6210 |
| R8-671 | MG-483 | Provider profile IDs | interact | research-only | 1 | R-IDEA-6250 |
| R8-672 | MG-485 | Provider budget ledger | guard | research-only | 2 | R-IDEA-41654, R-IDEA-7537:res1 |
| R8-673 | MG-486 | Consent gate | persist | research-only | 1 | R-IDEA-41357:res1 |
| R8-674 | MG-486 | Consent gate | guard | research-only | 1 | R-IDEA-6133 |
| R8-675 | MG-487 | Payload inspector | interact | research-only | 1 | R-IDEA-41645 |
| R8-676 | MG-487 | Payload inspector | guard | research-only | 1 | R-IDEA-6263 |
| R8-677 | MG-488 | Context minimization | other | research-only | 1 | R-IDEA-30725 |
| R8-678 | MG-489 | Provider response isolation | measure | research-only | 1 | R-IDEA-41647 |
| R8-679 | MG-489 | Provider response isolation | interact | research-only | 1 | R-IDEA-6264 |
| R8-680 | MG-490 | Audit persistence | persist | research-only | 1 | R-IDEA-6217 |
| R8-681 | MG-490 | Audit persistence | create | research-only | 1 | R-IDEA-6266 |
| R8-682 | MG-491 | Optional encrypted transcripts | persist | research-only | 1 | R-IDEA-41648 |
| R8-683 | MG-493 | Provider failover policy | interact | research-only | 1 | R-IDEA-6255 |
| R8-684 | MG-494 | Resume/retry routing | persist | research-only | 1 | R-IDEA-41629 |
| R8-685 | MG-494 | Resume/retry routing | interact | research-only | 1 | R-IDEA-6137 |
| R8-686 | MG-495 | Provider privacy review | measure | research-only | 1 | R-IDEA-41646:res1 |
| R8-687 | MG-496 | Provider integration gate | interact | research-only | 1 | R-IDEA-6453 |
| R8-688 | MG-514 | Instrument preview selector | interact | research-only | 1 | R-IDEA-6198 |
| R8-689 | MG-567 | Archive portability test | persist | research-only | 1 | R-IDEA-30545 |
| R8-690 | MG-567 | Archive portability test | create | research-only | 1 | R-IDEA-41423:res1 |
| R8-691 | MG-573 | User quickstart | persist | research-only | 1 | R-IDEA-6322 |
| R8-692 | MG-586 | Start screen | interact | research-only | 2 | R-IDEA-6126, R-IDEA-6274 |
| R8-693 | MG-587 | One-step Claude connect | create | research-only | 1 | R-IDEA-6275 |
| R8-694 | MG-589 | Local model auto-detect | interact | research-only | 1 | R-IDEA-6260 |
| R8-695 | MG-590 | Connection status and fallback | interact | research-only | 1 | R-IDEA-6282 |
| R8-696 | MG-594 | Contextual AI actions | create | research-only | 1 | R-IDEA-30714 |
| R8-697 | MG-596 | Main window layout redesign | present | research-only | 1 | R-IDEA-6221 |
| R8-698 | MG-598 | Command palette | measure | research-only | 1 | R-IDEA-6233 |
| R8-699 | MG-611 | Role tool sets and tool-use prompting | persist | research-only | 1 | R-IDEA-7766 |
| R8-700 | MG-617 | Whole-melody metrics | measure | research-only | 2 | R-IDEA-7334, R-IDEA-7372 |
| R8-701 | MG-619 | MGL plan lint | guard | research-only | 1 | R-IDEA-43812 |
| R8-702 | MG-619 | MGL plan lint | create | research-only | 2 | R-IDEA-44318, R-IDEA-7414:res1 |
| R8-703 | MG-621 | Chord-aware melody engines | guard | research-only | 1 | R-IDEA-30905 |
| R8-704 | MG-621 | Chord-aware melody engines | interact | research-only | 1 | R-IDEA-31229 |
| R8-705 | MG-621 | Chord-aware melody engines | measure | research-only | 1 | R-IDEA-7880 |
| R8-706 | MG-622 | Anti-gaming guards | measure | research-only | 1 | R-IDEA-30127 |
| R8-707 | MG-622 | Anti-gaming guards | guard | research-only | 1 | R-IDEA-30739 |
| R8-708 | MG-622 | Anti-gaming guards | interact | research-only | 1 | R-IDEA-7544:res1 |
| R8-709 | MG-624 | Refused plan retention | persist | research-only | 1 | R-IDEA-7426:res1 |
| R8-710 | MG-624 | Refused plan retention | guard | research-only | 1 | R-IDEA-7872 |
| R8-711 | MG-625 | Prompt kit in the product | interact | research-only | 2 | R-IDEA-31335, R-IDEA-44220 |
| R8-712 | MG-625 | Prompt kit in the product | other | research-only | 2 | R-IDEA-31343, R-IDEA-6614 |
| R8-713 | MG-625 | Prompt kit in the product | present | research-only | 1 | R-IDEA-31344 |
| R8-714 | MG-625 | Prompt kit in the product | guard | research-only | 1 | R-IDEA-43814 |
| R8-715 | MG-625 | Prompt kit in the product | create | research-only | 3 | R-IDEA-44116, R-IDEA-6609, R-IDEA-7797 |
| R8-716 | MG-625 | Prompt kit in the product | persist | research-only | 1 | R-IDEA-6603 |
| R8-717 | MG-629 | Album layer | guard | research-only | 1 | R-IDEA-30105 |
| R8-718 | MG-629 | Album layer | interact | research-only | 2 | R-IDEA-31328, R-IDEA-44320 |
| R8-719 | MG-629 | Album layer | create | research-only | 1 | R-IDEA-31331 |
| R8-720 | MG-629 | Album layer | other | research-only | 1 | R-IDEA-6299 |
| R8-721 | MG-629 | Album layer | present | research-only | 1 | R-IDEA-6337 |
| R8-722 | MG-630 | Cross-track album metrics | interact | research-only | 1 | R-IDEA-44322 |
| R8-723 | MG-631 | Two-order LLM judge | interact | research-only | 1 | R-IDEA-6296 |
| R8-724 | MG-632 | Owner preference loop | other | research-only | 1 | R-IDEA-42233 |
| R8-725 | MG-633 | Provider batch campaigns | create | research-only | 2 | R-IDEA-31332, R-IDEA-31340 |
| R8-726 | MG-634 | Prompt aliases and analysis profiles | present | research-only | 3 | R-IDEA-41028, R-IDEA-6236, R-IDEA-7860 |
| R8-727 | MG-634 | Prompt aliases and analysis profiles | interact | research-only | 1 | R-IDEA-41701 |
| R8-728 | MG-634 | Prompt aliases and analysis profiles | measure | research-only | 1 | R-IDEA-7326 |
| R8-729 | MG-634 | Prompt aliases and analysis profiles | create | research-only | 1 | R-IDEA-7375 |
| R8-730 | MG-635 | Genre presets | other | research-only | 1 | R-IDEA-7471:res2 |
| R8-731 | MG-635 | Genre presets | present | research-only | 1 | R-IDEA-7517:res2 |
| R8-732 | MG-636 | Engine robustness per section | guard | research-only | 2 | R-IDEA-30941, R-IDEA-7800 |
| R8-733 | MG-636 | Engine robustness per section | create | research-only | 1 | R-IDEA-6293 |
| R8-734 | MG-636 | Engine robustness per section | measure | research-only | 1 | R-IDEA-6474:res1 |
| R8-735 | MG-636 | Engine robustness per section | interact | research-only | 1 | R-IDEA-6475:res1 |
| R8-736 | MG-637 | Plan directive realization | create | research-only | 2 | R-IDEA-30404, R-IDEA-30903 |
| R8-737 | MG-637 | Plan directive realization | guard | research-only | 1 | R-IDEA-7330:res1 |
| R8-738 | MG-638 | Whole-mix register planner | guard | research-only | 1 | R-IDEA-12001 |
| R8-739 | MG-638 | Whole-mix register planner | interact | research-only | 1 | R-IDEA-6294 |
| R8-740 | MG-644 | Round 6 tooling bootstrap | other | research-only | 1 | R-IDEA-3233 |
| R8-741 | MG-645 | Build provenance in manifests and per-revision engine version | persist | research-only | 5 | R-IDEA-31902, R-IDEA-41011, R-IDEA-41689:res1, R-IDEA-42030, R-IDEA-7794 |
| R8-742 | MG-645 | Build provenance in manifests and per-revision engine version | create | research-only | 2 | R-IDEA-41016, R-IDEA-4149 |
| R8-743 | MG-645 | Build provenance in manifests and per-revision engine version | guard | research-only | 1 | R-IDEA-7781 |
| R8-744 | MG-646 | Per-metric validity record (MetricCard data) | guard | research-only | 1 | R-IDEA-30536 |
| R8-745 | MG-646 | Per-metric validity record (MetricCard data) | measure | research-only | 1 | R-IDEA-31905 |
| R8-746 | MG-646 | Per-metric validity record (MetricCard data) | interact | research-only | 1 | R-IDEA-7136:res1 |
| R8-747 | MG-647 | Objective-conflict diagnostic, Chebyshev ranking and unknown policy | measure | research-only | 8 | R-IDEA-12028, R-IDEA-22738, R-IDEA-23500, R-IDEA-30327, R-IDEA-30567, R-IDEA-30805 ... |
| R8-748 | MG-647 | Objective-conflict diagnostic, Chebyshev ranking and unknown policy | interact | research-only | 5 | R-IDEA-23407, R-IDEA-30917, R-IDEA-31025, R-IDEA-31909, R-IDEA-40220 |
| R8-749 | MG-647 | Objective-conflict diagnostic, Chebyshev ranking and unknown policy | create | research-only | 1 | R-IDEA-32012 |
| R8-750 | MG-647 | Objective-conflict diagnostic, Chebyshev ranking and unknown policy | present | research-only | 2 | R-IDEA-40504, R-IDEA-7027 |
| R8-751 | MG-648 | Package export fidelity report | create | shared | 7 | CX013-0335/b1, R-IDEA-30362, R-IDEA-30761, R-IDEA-30909, R-IDEA-31686, R-IDEA-32008 ... |
| R8-752 | MG-648 | Package export fidelity report | present | research-only | 1 | R-IDEA-4144 |
| R8-753 | MG-648 | Package export fidelity report | guard | research-only | 1 | R-IDEA-7025 |
| R8-754 | MG-649 | Sealed holdout authoring | create | research-only | 1 | R-IDEA-32038 |
| R8-755 | MG-650 | Claims-code alignment: README, guides and spec text | create | research-only | 2 | R-IDEA-31961, R-IDEA-40253 |
| R8-756 | MG-651 | Stable goldens: structural MCP oracle, one update path, pin classes | other | research-only | 1 | R-IDEA-31962 |
| R8-757 | MG-653 | Parameter integrity: density, energy and integer checks | guard | research-only | 3 | R-IDEA-12030, R-IDEA-31230, R-IDEA-6431 |
| R8-758 | MG-653 | Parameter integrity: density, energy and integer checks | present | research-only | 7 | R-IDEA-30346, R-IDEA-41402:res1, R-IDEA-41406, R-IDEA-7376:res2, R-IDEA-7468, R-IDEA-7801 ... |
| R8-759 | MG-653 | Parameter integrity: density, energy and integer checks | persist | research-only | 1 | R-IDEA-30746 |
| R8-760 | MG-653 | Parameter integrity: density, energy and integer checks | other | research-only | 2 | R-IDEA-30901, R-IDEA-41337:res2 |
| R8-761 | MG-653 | Parameter integrity: density, energy and integer checks | create | research-only | 1 | R-IDEA-40210 |
| R8-762 | MG-653 | Parameter integrity: density, energy and integer checks | interact | research-only | 1 | R-IDEA-41402:res2 |
| R8-763 | MG-653 | Parameter integrity: density, energy and integer checks | measure | research-only | 1 | R-IDEA-6643 |
| R8-764 | MG-654 | CLI and MCP promote and merge | other | research-only | 1 | R-IDEA-31917 |
| R8-765 | MG-654 | CLI and MCP promote and merge | create | research-only | 1 | R-IDEA-32014 |
| R8-766 | MG-654 | CLI and MCP promote and merge | present | research-only | 1 | R-IDEA-7503 |
| R8-767 | MG-655 | Note-level section locks and declared scope | interact | research-only | 5 | R-IDEA-31918, R-IDEA-40216, R-IDEA-40809, R-IDEA-41636, R-IDEA-7693 |
| R8-768 | MG-655 | Note-level section locks and declared scope | create | research-only | 2 | R-IDEA-32011, R-IDEA-7367 |
| R8-769 | MG-656 | Fault-injection decorator over the scripted mock provider | interact | research-only | 1 | R-IDEA-31919 |
| R8-770 | MG-657 | Pinned model id in audit and run records | persist | research-only | 3 | R-IDEA-30341, R-IDEA-30915, R-IDEA-7768 |
| R8-771 | MG-657 | Pinned model id in audit and run records | measure | research-only | 1 | R-IDEA-30552 |
| R8-772 | MG-657 | Pinned model id in audit and run records | create | research-only | 2 | R-IDEA-31028, R-IDEA-40214 |
| R8-773 | MG-657 | Pinned model id in audit and run records | other | research-only | 1 | R-IDEA-40912 |
| R8-774 | MG-657 | Pinned model id in audit and run records | interact | research-only | 1 | R-IDEA-41021 |
| R8-775 | MG-659 | Frozen brief and fixture sets | persist | research-only | 1 | R-IDEA-31903 |
| R8-776 | MG-660 | Tool-result redaction and loopback-bind check | create | research-only | 3 | R-IDEA-22507, R-IDEA-32010, R-IDEA-40917 |
| R8-777 | MG-660 | Tool-result redaction and loopback-bind check | guard | research-only | 7 | R-IDEA-23200, R-IDEA-23202, R-IDEA-30324, R-IDEA-30547, R-IDEA-31032, R-IDEA-7339 ... |
| R8-778 | MG-660 | Tool-result redaction and loopback-bind check | interact | research-only | 1 | R-IDEA-30724 |
| R8-779 | MG-661 | Human-referenced bands and style-band diagnosis | measure | research-only | 1 | R-IDEA-13134 |
| R8-780 | MG-661 | Human-referenced bands and style-band diagnosis | present | research-only | 1 | R-IDEA-41659 |
| R8-781 | MG-661 | Human-referenced bands and style-band diagnosis | guard | research-only | 1 | R-IDEA-7471:res1 |
| R8-782 | MG-662 | Studio CLI core: command family, JSON envelope, exit codes, dry run | other | research-only | 1 | R-IDEA-31925 |
| R8-783 | MG-662 | Studio CLI core: command family, JSON envelope, exit codes, dry run | measure | research-only | 1 | R-IDEA-32026 |
| R8-784 | MG-662 | Studio CLI core: command family, JSON envelope, exit codes, dry run | interact | research-only | 1 | R-IDEA-40223 |
| R8-785 | MG-663 | Citation integrity check in the release | guard | research-only | 2 | R-IDEA-40226, R-IDEA-42202 |
| R8-786 | MG-663 | Citation integrity check in the release | persist | research-only | 2 | R-IDEA-42100, R-IDEA-7003 |
| R8-787 | MG-663 | Citation integrity check in the release | measure | research-only | 1 | R-IDEA-7001 |
| R8-788 | MG-664 | Recorded-plan corpus loader and source census | persist | research-only | 2 | R-IDEA-4006, R-IDEA-40250 |
| R8-789 | MG-665 | Lossless decompile of same-pitch overlapping notes | create | research-only | 1 | R-IDEA-30804 |
| R8-790 | MG-666 | Preregistered experiment runner | guard | research-only | 3 | R-IDEA-30335, R-IDEA-4000, R-IDEA-4002 |
| R8-791 | MG-666 | Preregistered experiment runner | persist | research-only | 4 | R-IDEA-31901, R-IDEA-32001, R-IDEA-40201, R-IDEA-7724 |
| R8-792 | MG-666 | Preregistered experiment runner | other | research-only | 2 | R-IDEA-32185, R-IDEA-4009 |
| R8-793 | MG-666 | Preregistered experiment runner | measure | research-only | 1 | R-IDEA-32186 |
| R8-794 | MG-667 | Registry-wide metric report engine and seed variance | present | research-only | 4 | R-IDEA-22736, R-IDEA-30563, R-IDEA-31904, R-IDEA-7754 |
| R8-795 | MG-667 | Registry-wide metric report engine and seed variance | create | research-only | 1 | R-IDEA-30215 |
| R8-796 | MG-667 | Registry-wide metric report engine and seed variance | measure | research-only | 1 | R-IDEA-30800 |
| R8-797 | MG-667 | Registry-wide metric report engine and seed variance | other | research-only | 2 | R-IDEA-40204, R-IDEA-4126 |
| R8-798 | MG-668 | Adherence instrument in the studio CLI and MCP | guard | research-only | 2 | R-IDEA-30768, R-IDEA-30835 |
| R8-799 | MG-668 | Adherence instrument in the studio CLI and MCP | present | research-only | 2 | R-IDEA-30769, R-IDEA-40704 |
| R8-800 | MG-668 | Adherence instrument in the studio CLI and MCP | measure | research-only | 3 | R-IDEA-30936, R-IDEA-31040, R-IDEA-7492:res1 |
| R8-801 | MG-669 | Originality screen as a product command | measure | research-only | 6 | R-IDEA-30580, R-IDEA-30932, R-IDEA-41039, R-IDEA-41354:res2, R-IDEA-4162, R-IDEA-7336 |
| R8-802 | MG-669 | Originality screen as a product command | persist | research-only | 2 | R-IDEA-31907, R-IDEA-41354:res1 |
| R8-803 | MG-669 | Originality screen as a product command | other | research-only | 1 | R-IDEA-41324 |
| R8-804 | MG-670 | Plan replay and reproduce for MGL songs | other | research-only | 1 | R-IDEA-22806 |
| R8-805 | MG-670 | Plan replay and reproduce for MGL songs | interact | research-only | 1 | R-IDEA-31210 |
| R8-806 | MG-670 | Plan replay and reproduce for MGL songs | create | research-only | 1 | R-IDEA-40208 |
| R8-807 | MG-670 | Plan replay and reproduce for MGL songs | persist | research-only | 1 | R-IDEA-7507 |
| R8-808 | MG-671 | Recurrence ceilings and guards on campaigns | interact | research-only | 5 | R-IDEA-30371, R-IDEA-30744, R-IDEA-7467, R-IDEA-7552:res1, R-IDEA-7813 |
| R8-809 | MG-671 | Recurrence ceilings and guards on campaigns | guard | research-only | 4 | R-IDEA-30510, R-IDEA-41608, R-IDEA-41662, R-IDEA-7777 |
| R8-810 | MG-671 | Recurrence ceilings and guards on campaigns | present | research-only | 1 | R-IDEA-41006 |
| R8-811 | MG-671 | Recurrence ceilings and guards on campaigns | create | research-only | 1 | R-IDEA-7411:res1 |
| R8-812 | MG-672 | Stored Round 5 critique subset read through the R6-220 corpus loader | create | research-only | 1 | R-IDEA-31946 |
| R8-813 | MG-673 | TENSION and CADENCE realisation | create | research-only | 9 | R-IDEA-11217, R-IDEA-11709, R-IDEA-30515, R-IDEA-31671, R-IDEA-31912, R-IDEA-32007 ... |
| R8-814 | MG-673 | TENSION and CADENCE realisation | interact | research-only | 1 | R-IDEA-41005 |
| R8-815 | MG-673 | TENSION and CADENCE realisation | guard | research-only | 1 | R-IDEA-41610 |
| R8-816 | MG-673 | TENSION and CADENCE realisation | present | research-only | 1 | R-IDEA-41612 |
| R8-817 | MG-674 | Brief-constraint re-check gate | measure | research-only | 2 | R-IDEA-11708, R-IDEA-30500 |
| R8-818 | MG-674 | Brief-constraint re-check gate | guard | research-only | 9 | R-IDEA-30501, R-IDEA-30534, R-IDEA-30713, R-IDEA-31662, R-IDEA-40205, R-IDEA-40820 ... |
| R8-819 | MG-674 | Brief-constraint re-check gate | present | research-only | 1 | R-IDEA-30700 |
| R8-820 | MG-674 | Brief-constraint re-check gate | create | research-only | 2 | R-IDEA-32004, R-IDEA-7404:res1 |
| R8-821 | MG-674 | Brief-constraint re-check gate | persist | research-only | 2 | R-IDEA-7751, R-IDEA-7751:copy2 |
| R8-822 | MG-675 | Planted-transform suite | measure | research-only | 2 | R-IDEA-32005, R-IDEA-40206 |
| R8-823 | MG-675 | Planted-transform suite | create | research-only | 1 | R-IDEA-32236 |
| R8-824 | MG-676 | Archive data-only renders and cross-version fixture | persist | research-only | 4 | R-IDEA-13121, R-IDEA-30722, R-IDEA-31687, R-IDEA-7439:res1 |
| R8-825 | MG-676 | Archive data-only renders and cross-version fixture | create | research-only | 2 | R-IDEA-31916, R-IDEA-4147 |
| R8-826 | MG-677 | Audit telemetry fields and audit export | persist | research-only | 10 | R-IDEA-13126, R-IDEA-30323, R-IDEA-30381, R-IDEA-30551, R-IDEA-30729, R-IDEA-32009 ... |
| R8-827 | MG-678 | Requested-form completion check, cap-hit counters and retry alignment | guard | research-only | 5 | R-IDEA-13131, R-IDEA-30736, R-IDEA-40916, R-IDEA-4158, R-IDEA-7540:res1 |
| R8-828 | MG-678 | Requested-form completion check, cap-hit counters and retry alignment | create | research-only | 1 | R-IDEA-30734 |
| R8-829 | MG-678 | Requested-form completion check, cap-hit counters and retry alignment | present | research-only | 3 | R-IDEA-40918, R-IDEA-42373, R-IDEA-7769 |
| R8-830 | MG-679 | Evidence bridge to the paper | present | research-only | 1 | R-IDEA-31933 |
| R8-831 | MG-680 | Development detector | create | research-only | 2 | R-IDEA-30706, R-IDEA-31914 |
| R8-832 | MG-680 | Development detector | measure | research-only | 1 | R-IDEA-7466 |
| R8-833 | MG-681 | Seeded-fault song set and answer key | measure | research-only | 1 | R-IDEA-31920 |
| R8-834 | MG-682 | Located repair and resample strategies for the loop | persist | research-only | 1 | R-IDEA-30310 |
| R8-835 | MG-682 | Located repair and resample strategies for the loop | create | research-only | 1 | R-IDEA-31815 |
| R8-836 | MG-682 | Located repair and resample strategies for the loop | guard | research-only | 1 | R-IDEA-7373:res1 |
| R8-837 | MG-683 | Round 6 scripted journeys | interact | research-only | 1 | R-IDEA-31924 |
| R8-838 | MG-685 | Provider, consent and budget commands (offline default, mock and replay) | interact | research-only | 2 | R-IDEA-31926, R-IDEA-40501 |
| R8-839 | MG-686 | Plan edit and MGL apply commands | create | research-only | 2 | R-IDEA-31928, R-IDEA-32030 |
| R8-840 | MG-686 | Plan edit and MGL apply commands | interact | research-only | 1 | R-IDEA-40511 |
| R8-841 | MG-688 | Role task and proposal commands | interact | research-only | 1 | R-IDEA-31927 |
| R8-842 | MG-688 | Role task and proposal commands | guard | research-only | 2 | R-IDEA-32029, R-IDEA-41037 |
| R8-843 | MG-689 | Edit-op and lock commands | interact | research-only | 1 | R-IDEA-30801 |
| R8-844 | MG-690 | Branch, promote, merge, restore and history commands | persist | research-only | 2 | R-IDEA-31929, R-IDEA-40510 |
| R8-845 | MG-691 | Album, export, analyze and metrics commands on workspace revisions | create | research-only | 1 | R-IDEA-40509 |
| R8-846 | MG-691 | Album, export, analyze and metrics commands on workspace revisions | other | research-only | 1 | R-IDEA-7020 |
| R8-847 | MG-691 | Album, export, analyze and metrics commands on workspace revisions | measure | research-only | 1 | R-IDEA-7377 |
| R8-848 | MG-692 | Tool contract audit: strict schemas and per-role subsets | guard | research-only | 2 | R-IDEA-31937, R-IDEA-32015 |
| R8-849 | MG-692 | Tool contract audit: strict schemas and per-role subsets | measure | research-only | 1 | R-IDEA-6374 |
| R8-850 | MG-693 | Operator guide for research sessions (written contract, no enforcement) | create | research-only | 1 | R-IDEA-31955 |
| R8-851 | MG-693 | Operator guide for research sessions (written contract, no enforcement) | interact | research-only | 1 | R-IDEA-32023 |
| R8-852 | MG-695 | Album checks: palette, signature, arc baseline and order profiles | guard | research-only | 2 | R-IDEA-13142, R-IDEA-32250 |
| R8-853 | MG-695 | Album checks: palette, signature, arc baseline and order profiles | create | research-only | 1 | R-IDEA-31922 |
| R8-854 | MG-695 | Album checks: palette, signature, arc baseline and order profiles | persist | research-only | 1 | R-IDEA-40222 |
| R8-855 | MG-695 | Album checks: palette, signature, arc baseline and order profiles | present | research-only | 1 | R-IDEA-41008 |
| R8-856 | MG-696 | Headless AI song flow command | interact | research-only | 1 | R-IDEA-31211 |
| R8-857 | MG-697 | Batch and script mode with transactional execution and transcript | persist | research-only | 1 | R-IDEA-31357 |
| R8-858 | MG-699 | Propose-only enforcement probes | persist | research-only | 1 | R-IDEA-31938 |
| R8-859 | MG-699 | Propose-only enforcement probes | guard | research-only | 1 | R-IDEA-40232 |
| R8-860 | MG-702 | Album arc check command and order-profile catalogue | guard | research-only | 1 | R-IDEA-41038 |
| R8-861 | MG-702 | Album arc check command and order-profile catalogue | present | research-only | 1 | R-IDEA-6605 |
| R8-862 | MG-703 | Album motif map with chance baseline | measure | research-only | 1 | R-IDEA-40230 |
| R8-863 | MG-703 | Album motif map with chance baseline | present | research-only | 1 | R-IDEA-41044 |
| R8-864 | MG-704 | Tool-call budget and loop-limit probes | create | research-only | 1 | R-IDEA-32104 |
| R8-865 | MG-704 | Tool-call budget and loop-limit probes | interact | research-only | 2 | R-IDEA-42354:res1, R-IDEA-42355:res1 |
| R8-866 | MG-704 | Tool-call budget and loop-limit probes | guard | research-only | 1 | R-IDEA-42374:res1 |
| R8-867 | MG-705 | Power and MDE calculator in the one stats package | other | research-only | 1 | R-IDEA-31939 |
| R8-868 | MG-705 | Power and MDE calculator in the one stats package | create | research-only | 1 | R-IDEA-32016 |
| R8-869 | MG-706 | Automatic preregistration-deviation report | persist | research-only | 1 | R-IDEA-30208 |
| R8-870 | MG-706 | Automatic preregistration-deviation report | create | research-only | 1 | R-IDEA-42722:res1 |
| R8-871 | MG-707 | Metamorphic relation library | create | research-only | 1 | R-IDEA-31941 |
| R8-872 | MG-707 | Metamorphic relation library | guard | research-only | 1 | R-IDEA-32017 |
| R8-873 | MG-708 | Equivalence testing (TOST) and null-result wording guard | guard | research-only | 1 | R-IDEA-40234 |
| R8-874 | MG-709 | Multiplicity registry with claim-reason families declared before any run | interact | research-only | 1 | R-IDEA-32112 |
| R8-875 | MG-710 | Effect sizes with cluster bootstrap, BCa and Newcombe intervals | interact | research-only | 1 | R-IDEA-31940 |
| R8-876 | MG-710 | Effect sizes with cluster bootstrap, BCa and Newcombe intervals | create | research-only | 1 | R-IDEA-7016 |
| R8-877 | MG-710 | Effect sizes with cluster bootstrap, BCa and Newcombe intervals | other | research-only | 1 | R-IDEA-7869 |
| R8-878 | MG-711 | Property-based harness with seeded generation and shrinking | create | research-only | 1 | R-IDEA-40236 |
| R8-879 | MG-713 | Deterministic brief paraphrase templates | interact | research-only | 1 | R-IDEA-30824 |
| R8-880 | MG-713 | Deterministic brief paraphrase templates | persist | research-only | 1 | R-IDEA-31942 |
| R8-881 | MG-714 | Multiverse and specification-curve engine | present | research-only | 1 | R-IDEA-7198 |
| R8-882 | MG-716 | Brief-perturbation robustness harness on the plan path | create | research-only | 2 | R-IDEA-30555, R-IDEA-7449 |
| R8-883 | MG-717 | Graded construct planting classes in the one planted-fixture generator (level set frozen by hash) | measure | research-only | 2 | R-IDEA-31943, R-IDEA-32018 |
| R8-884 | MG-719 | Headless performance benchmark suite for engines, analysis and the song pipeline | measure | research-only | 1 | R-IDEA-31944 |
| R8-885 | MG-719 | Headless performance benchmark suite for engines, analysis and the song pipeline | create | research-only | 1 | R-IDEA-32019 |
| R8-886 | MG-723 | Critique statement splitter with a recall test on real stored text | present | research-only | 1 | R-IDEA-31945 |
| R8-887 | MG-723 | Critique statement splitter with a recall test on real stored text | guard | research-only | 1 | R-IDEA-32020 |
| R8-888 | MG-724 | Machine-readable MGL text grammar generated from the parser | create | research-only | 3 | R-IDEA-32021, R-IDEA-40244, R-IDEA-7369 |
| R8-889 | MG-725 | Frozen theory definitions spec and constructed labelled fixtures | measure | research-only | 1 | R-IDEA-31952 |
| R8-890 | MG-725 | Frozen theory definitions spec and constructed labelled fixtures | guard | research-only | 1 | R-IDEA-32022 |
| R8-891 | MG-725 | Frozen theory definitions spec and constructed labelled fixtures | other | research-only | 1 | R-IDEA-42208 |
| R8-892 | MG-726 | Grammar-based sentence generator and fuzz harness | interact | research-only | 1 | R-IDEA-31948 |
| R8-893 | MG-728 | Reference theory checkers built from the frozen definitions spec | guard | research-only | 1 | R-IDEA-40246 |
| R8-894 | MG-729 | Operator wrapper: convenience entry point for recorded runs | persist | research-only | 1 | R-IDEA-31956 |
| R8-895 | MG-732 | CLI-GUI service-seam parity map, golden tests and repeat identity | interact | research-only | 1 | R-IDEA-31931 |
| R8-896 | MG-733 | Metric documentation cards | present | research-only | 2 | R-IDEA-11725, R-IDEA-7550:res1 |
| R8-897 | MG-733 | Metric documentation cards | interact | research-only | 2 | R-IDEA-32131, R-IDEA-7554:res1 |
| R8-898 | MG-733 | Metric documentation cards | measure | research-only | 1 | R-IDEA-40238 |
| R8-899 | MG-735 | Diagnostic code registry and diagnostic-quality census | create | research-only | 1 | R-IDEA-31949 |
| R8-900 | MG-736 | Single key-estimate module with shipped and notes-only modes | create | research-only | 2 | R-IDEA-30711, R-IDEA-4169 |
| R8-901 | MG-739 | LLM-plan diagnostic taxonomy from stored Round 5 attempts | interact | research-only | 1 | R-IDEA-44210 |
| R8-902 | MG-740 | Deterministic agent-free operator replay | create | research-only | 1 | R-IDEA-40248 |
| R8-903 | MG-740 | Deterministic agent-free operator replay | persist | research-only | 1 | R-IDEA-40817 |
| R8-904 | MG-742 | Located voice-leading checkers | measure | research-only | 1 | R-IDEA-31954 |
| R8-905 | MG-742 | Located voice-leading checkers | create | research-only | 1 | R-IDEA-40933 |
| R8-906 | MG-743 | Near-duplicate representations in the shared detector library | measure | engineering-only | 2 | CX008-0024/b1, CX008-0035/b1 |
| R8-907 | MG-743 | Near-duplicate representations in the shared detector library | persist | research-only | 1 | R-IDEA-30741 |
| R8-908 | MG-743 | Near-duplicate representations in the shared detector library | create | research-only | 1 | R-IDEA-41012 |
| R8-909 | MG-744 | Prompt key-parser fix merge (pre-freeze parser input) | present | research-only | 1 | R-IDEA-32002 |
| R8-910 | MG-744 | Prompt key-parser fix merge (pre-freeze parser input) | persist | research-only | 1 | R-IDEA-4005 |
| R8-911 | MG-744 | Prompt key-parser fix merge (pre-freeze parser input) | measure | research-only | 1 | R-IDEA-4172 |
| R8-912 | MG-745 | Semantic merge check | guard | research-only | 1 | R-IDEA-7432:res1 |
| R8-913 | MG-745 | Semantic merge check | persist | research-only | 1 | R-IDEA-7499:res1 |
| R8-914 | MG-746 | Album near-duplicate guard with intended-reuse exemption | guard | research-only | 1 | R-IDEA-12033 |
| R8-915 | MG-746 | Album near-duplicate guard with intended-reuse exemption | persist | research-only | 2 | R-IDEA-41683, R-IDEA-42239 |
| R8-916 | MG-746 | Album near-duplicate guard with intended-reuse exemption | measure | research-only | 1 | R-IDEA-7477 |
| R8-917 | MG-747 | Critique-check studio command, MCP tool and commentary guard | interact | research-only | 2 | R-IDEA-40242, R-IDEA-4137 |
| R8-918 | MG-747 | Critique-check studio command, MCP tool and commentary guard | measure | research-only | 1 | R-IDEA-41624 |
| R8-919 | MG-747 | Critique-check studio command, MCP tool and commentary guard | persist | research-only | 1 | R-IDEA-41632 |
| R8-920 | MG-748 | Counterfactual planted-fault critique harness | guard | research-only | 2 | R-IDEA-41618, R-IDEA-41660 |
| R8-921 | MG-748 | Counterfactual planted-fault critique harness | persist | research-only | 1 | R-IDEA-41670 |
| R8-922 | MG-750 | Machine-applicable fixes for the most frequent diagnostics | create | research-only | 1 | R-IDEA-44261 |
| R8-923 | MG-750 | Machine-applicable fixes for the most frequent diagnostics | interact | research-only | 1 | R-IDEA-7750 |
| R8-924 | MG-751 | Agent-facing MGL studio commands and grammar bundle | create | research-only | 1 | R-IDEA-41405:res1 |
| R8-925 | MG-753 | Located harmony and cadence checkers | guard | research-only | 1 | R-IDEA-42307:res1 |
| R8-926 | MG-753 | Located harmony and cadence checkers | present | research-only | 1 | R-IDEA-42320:res1 |
| R8-927 | MG-753 | Located harmony and cadence checkers | create | research-only | 2 | R-IDEA-44214, R-IDEA-7175 |
| R8-928 | MG-753 | Located harmony and cadence checkers | interact | research-only | 1 | R-IDEA-7752 |
| R8-929 | MG-756 | Seam metrics (frozen before any boundary-aware engine) | measure | research-only | 1 | R-IDEA-31913 |
| R8-930 | MG-756 | Seam metrics (frozen before any boundary-aware engine) | persist | research-only | 1 | R-IDEA-7185 |
| R8-931 | MG-758 | Autonomous production loop controller | guard | research-only | 2 | R-IDEA-31934, R-IDEA-32072 |
| R8-932 | MG-758 | Autonomous production loop controller | create | research-only | 1 | R-IDEA-40228 |
| R8-933 | MG-760 | Boundary-aware melody engine | interact | research-only | 1 | R-IDEA-32254:res1 |
| R8-934 | MG-760 | Boundary-aware melody engine | present | research-only | 1 | R-IDEA-4118 |
| R8-935 | MG-760 | Boundary-aware melody engine | guard | research-only | 1 | R-IDEA-7412:res1 |
| R8-936 | MG-761 | Stop rules and anytime-quality curve | guard | research-only | 3 | R-IDEA-30343, R-IDEA-40821, R-IDEA-41024 |
| R8-937 | MG-762 | Decision log and promotion guard | create | research-only | 2 | R-IDEA-31935, R-IDEA-7486:res1 |
| R8-938 | MG-763 | Fault locator and failure taxonomy | create | research-only | 2 | R-IDEA-30312, R-IDEA-7758 |
| R8-939 | MG-763 | Fault locator and failure taxonomy | present | research-only | 1 | R-IDEA-40823 |
| R8-940 | MG-764 | Diversity-preserving candidate selection | guard | research-only | 1 | R-IDEA-30533 |
| R8-941 | MG-764 | Diversity-preserving candidate selection | interact | research-only | 1 | R-IDEA-40924 |
| R8-942 | MG-764 | Diversity-preserving candidate selection | persist | research-only | 1 | R-IDEA-7548:res1 |
| R8-943 | MG-766 | Boundary-aware transition engine | create | research-only | 1 | R-IDEA-30707 |
| R8-944 | MG-767 | Studio CLI for autonomous runs | create | research-only | 1 | R-IDEA-7373:res2 |
| R8-945 | MG-768 | Autonomous album production loop | guard | research-only | 1 | R-IDEA-32013 |
| R8-946 | MG-828 | Start-screen connection: explain local detection, cancel restores the offer | interact | research-only | 1 | R-IDEA-40254 |
| R8-947 | MG-830 | MIDI fidelity: markers, key changes and one export report for every MIDI path | create | research-only | 8 | R-IDEA-30762, R-IDEA-30910, R-IDEA-6169, R-IDEA-7331:res1, R-IDEA-7332:res1, R-IDEA-7399:res1 ... |
| R8-948 | MG-832 | Provider cancel and timeouts: one cancel stops one request, paid answers are kept | present | research-only | 1 | R-IDEA-7539:res1 |
| R8-949 | MG-833 | Spend safety: limits, cost panel and request journal on every AI path | present | research-only | 1 | R-IDEA-30952 |
| R8-950 | MG-834 | Drafts and provenance: promote merges, approvals name their author, compose rounds run | create | research-only | 1 | R-IDEA-41356:res1 |
| R8-951 | MG-834 | Drafts and provenance: promote merges, approvals name their author, compose rounds run | measure | research-only | 1 | R-IDEA-7398:res2 |
| R8-952 | MG-834 | Drafts and provenance: promote merges, approvals name their author, compose rounds run | persist | research-only | 2 | R-IDEA-7479:res2, R-IDEA-7563:res1 |
| R8-953 | MG-836 | mg_repo_check skeleton, portable helper layer and the first three checks | guard | research-only | 1 | R-IDEA-31968 |
| R8-954 | MG-836 | mg_repo_check skeleton, portable helper layer and the first three checks | persist | research-only | 2 | R-IDEA-32060, R-IDEA-6002 |
| R8-955 | MG-837 | mg_ledger library, validate and the byte-for-byte differential harness | persist | research-only | 2 | R-IDEA-32061, R-IDEA-6003 |
| R8-956 | MG-837 | mg_ledger library, validate and the byte-for-byte differential harness | guard | research-only | 1 | R-IDEA-40255 |
| R8-957 | MG-838 | mg_ledger record, set, extend, wording and lint | measure | research-only | 1 | R-IDEA-31326 |
| R8-958 | MG-838 | mg_ledger record, set, extend, wording and lint | persist | research-only | 1 | R-IDEA-6001 |
| R8-959 | MG-840 | mg_ledger bind, premerge, generated files, round bootstrap and the cutover | interact | research-only | 1 | R-IDEA-3232 |
| R8-960 | MG-841 | Gate workflow preset, job limits and the gate manifest in CMake | guard | research-only | 2 | R-IDEA-31969, R-IDEA-40256 |
| R8-961 | MG-841 | Gate workflow preset, job limits and the gate manifest in CMake | create | research-only | 2 | R-IDEA-32062, R-IDEA-6157 |
| R8-962 | MG-843 | Independent oracles in C++, part 1: metric families and the independence rule | measure | research-only | 1 | R-IDEA-30142 |
| R8-963 | MG-843 | Independent oracles in C++, part 1: metric families and the independence rule | create | research-only | 1 | R-IDEA-31970 |
| R8-964 | MG-843 | Independent oracles in C++, part 1: metric families and the independence rule | persist | research-only | 3 | R-IDEA-32063, R-IDEA-6007, R-IDEA-7545 |
| R8-965 | MG-843 | Independent oracles in C++, part 1: metric families and the independence rule | guard | research-only | 1 | R-IDEA-40257 |
| R8-966 | MG-844 | Checks batch: UX inventory and capability | persist | research-only | 1 | R-IDEA-31971 |
| R8-967 | MG-848 | Checks batch: governance core (architecture, Qt-free core, privacy, threat model) | guard | research-only | 1 | R-IDEA-40258 |
| R8-968 | MG-848 | Checks batch: governance core (architecture, Qt-free core, privacy, threat model) | create | research-only | 1 | R-IDEA-6153 |
| R8-969 | MG-856 | Release tools: Qt attribution at install, package check, SBOM and distribution | other | research-only | 1 | R-IDEA-31972 |
| R8-970 | MG-856 | Release tools: Qt attribution at install, package check, SBOM and distribution | create | research-only | 2 | R-IDEA-32065, R-IDEA-6009 |
| R8-971 | MG-861 | Independent oracles in C++, part 2: SMF reader, tempo map, visual feed and bundle | measure | research-only | 1 | R-IDEA-31322 |
| R8-972 | MG-864 | Performance, timing and campaign runners as CMake scripts | other | research-only | 1 | R-IDEA-40260 |
| R8-973 | MG-864 | Performance, timing and campaign runners as CMake scripts | guard | research-only | 1 | R-IDEA-6010 |
| R8-974 | MG-864 | Performance, timing and campaign runners as CMake scripts | present | research-only | 1 | R-IDEA-6162:res1 |
| R8-975 | MG-865 | DAW import runners and owner device checks as CMake scripts | create | research-only | 1 | R-IDEA-31309 |
| R8-976 | MG-865 | DAW import runners and owner device checks as CMake scripts | interact | research-only | 1 | R-IDEA-6309:res1 |
| R8-977 | MG-865 | DAW import runners and owner device checks as CMake scripts | guard | research-only | 1 | R-IDEA-6622 |
| R8-978 | MG-865 | DAW import runners and owner device checks as CMake scripts | persist | research-only | 1 | R-IDEA-6626:res1 |
| R8-979 | MG-866 | Round 6 Python test folders to CTest: claims docs, hardening, holdout seal, fixture manifest, style bands | interact | research-only | 1 | R-IDEA-31974 |
| R8-980 | MG-866 | Round 6 Python test folders to CTest: claims docs, hardening, holdout seal, fixture manifest, style bands | persist | research-only | 2 | R-IDEA-32068, R-IDEA-6008 |
| R8-981 | MG-867 | Retire the round 3-5 migration audits and the R1/R2 frozen-history checks | persist | research-only | 1 | R-IDEA-40262 |
| R8-982 | MG-869 | Close: no Python or PowerShell tooling outside the allowed places, docs switched, wrappers removed | persist | research-only | 1 | R-IDEA-31321 |
| R8-983 | MG-869 | Close: no Python or PowerShell tooling outside the allowed places, docs switched, wrappers removed | guard | research-only | 3 | R-IDEA-40263, R-IDEA-4107, R-IDEA-6156 |
| R8-984 | MG-871 | Multi-key Claude credential store and announced key rollover | create | research-only | 3 | R-IDEA-42935:res1, R-IDEA-7268, R-IDEA-7273:res1 |
| R8-985 | MG-879 | Warnings for implausible SMF values on import (RP-178 F3-09) | persist | research-only | 1 | R-IDEA-23002 |
| R8-986 | MG-886 | Offline prose tempo parser reads "beats per minute" and never defaults silently (MG-716 finding) | persist | research-only | 1 | R-IDEA-5326 |
| R8-987 | MG-894 | Section `ENERGY a TO b` ramps note velocities as the MGL grammar says (MG-653 defect) | create | research-only | 1 | R-IDEA-41304 |
| R8-988 | MG-895 | `studio analyze` reports the MG-086 composite scores (E59 primary) | present | research-only | 1 | R-IDEA-7193 |
| R8-989 | MG-898 | Experiment statistics base: portable exp, erfc and lgamma, shortest round-trip floats and the Python Mersenne Twister draw | persist | research-only | 1 | R-IDEA-12044 |
| R8-990 | MG-900 | `studio stats proportion`: Wilson, Clopper-Pearson, exact binomial, rule of three, McNemar, Fisher and Newcombe | persist | research-only | 1 | R-IDEA-7156 |
| R8-991 | MG-901 | `studio stats association`: Spearman, Kendall, ICC(1), AUC, Cliff's delta, kappa, cluster mean t, matrices and effective number | guard | research-only | 1 | R-IDEA-7194:res1 |
| R8-992 | MG-902 | `studio stats adjust` and `studio stats bootstrap`: Holm and BH families, percentile, cluster and BCa bootstrap | present | research-only | 1 | R-IDEA-7202:res1 |
| R8-993 | MG-907 | `mg_evidence equiv`: the Track C old-vs-new runner and comparator with the reproduction-rules tolerances | persist | research-only | 1 | R-IDEA-0022 |
| R8-994 | MG-914 | `mg_evidence freeze check/write`: the freeze.py entry parser, add-only frozen.json and multiplicity registry | other | research-only | 1 | R-IDEA-7096 |
| R8-995 | MG-916 | `mg_evidence build freeze/check`: the MG-769 preconditions, freeze build and record, and the catalog page target | persist | research-only | 2 | R-IDEA-7280:res1, R-IDEA-7280:res2 |
| R8-996 | MG-917 | `studio smf dump`, `studio smf diff` and `studio smf write` | create | research-only | 2 | R-IDEA-13008, R-IDEA-41640:res1 |
| R8-997 | MG-917 | `studio smf dump`, `studio smf diff` and `studio smf write` | measure | research-only | 1 | R-IDEA-41640:res2 |
| R8-998 | MG-924 | `studio theory fixtures generate`: the MG-725 version 1 passages from C++ | interact | research-only | 1 | R-IDEA-32273 |
| R8-999 | MG-935 | Migrate E43 known-groups and graded sensitivity to the CLI with its equivalence proof | persist | research-only | 1 | R-IDEA-7196 |
| R8-1000 | MG-938 | Migrate E03 parameter adherence and E64 metric null control and perturbations to the CLI with their equivalence proofs | guard | research-only | 1 | R-IDEA-7192 |
| R8-1001 | MG-943 | Migrate E50 diagnostic fix effectiveness and E04 detector calibration to the CLI with their equivalence proofs | guard | research-only | 1 | R-IDEA-7171 |
| R8-1002 | MG-947 | Migrate E13 telemetry census and E60 stale-base refusal census and E14 mocked provider fault grid to the CLI with their equivalence proofs | other | research-only | 1 | R-IDEA-0055 |
| R8-1003 | MG-950 | `mg_evidence run-all`: the evidence.py run-all driver with its stage journal and --resume | persist | research-only | 1 | R-IDEA-41335:res2 |
| R8-1004 | MG-950 | `mg_evidence run-all`: the evidence.py run-all driver with its stage journal and --resume | create | research-only | 1 | R-IDEA-42410:res1 |
| R8-1005 | MG-950 | `mg_evidence run-all`: the evidence.py run-all driver with its stage journal and --resume | guard | engineering-only | 1 | lead:run-all-no-new-cli-run |
| R8-1006 | MG-951 | `mg_evidence run --entry`: the run_experiment.py Context, run folder, checks and song keeping | persist | research-only | 1 | R-IDEA-7158 |
| R8-1007 | MG-952 | `mg_evidence run` rendering: result.md, the wording guard, the deviation report and the manifest | present | research-only | 1 | R-IDEA-7151 |
| R8-1008 | MG-954 | `mg_evidence reproduce`: re-run everything on a build and compare | create | research-only | 1 | R-IDEA-13003 |
| R8-1009 | MG-956 | `mg_evidence op plan/run/studio/status`: the operator argv template table and secret-argument refusal | guard | research-only | 1 | R-IDEA-41335:res1 |
| R8-1010 | MG-956 | `mg_evidence op plan/run/studio/status`: the operator argv template table and secret-argument refusal | interact | research-only | 1 | R-IDEA-42335:res1 |
| R8-1011 | MG-956 | `mg_evidence op plan/run/studio/status`: the operator argv template table and secret-argument refusal | present | research-only | 1 | R-IDEA-42359:res1 |
| R8-1012 | MG-956 | `mg_evidence op plan/run/studio/status`: the operator argv template table and secret-argument refusal | persist | research-only | 2 | R-IDEA-42363:res1, R-IDEA-42363:res2 |
| R8-1013 | MG-962 | Track C equivalence report and the experiments-path-map rows, committed before any removal | persist | research-only | 1 | R-IDEA-7153 |
| R8-1014 | MG-962 | Track C equivalence report and the experiments-path-map rows, committed before any removal | other | research-only | 1 | R-IDEA-7293 |
| R8-1015 | MG-963 | run_experiment.py and studio.py become thin wrappers over `mg_evidence run` and `mg_evidence op` | present | research-only | 1 | R-IDEA-7587:res1 |
| R8-1016 | MG-965 | Remove the duplicated experiment Python, take stats.py off the run path and add the script-size check | measure | research-only | 1 | R-IDEA-0032 |
| R8-1017 | MG-965 | Remove the duplicated experiment Python, take stats.py off the run path and add the script-size check | create | research-only | 2 | R-IDEA-0043, R-IDEA-32263 |
| R8-1018 | MG-965 | Remove the duplicated experiment Python, take stats.py off the run path and add the script-size check | other | research-only | 1 | R-IDEA-32297:res3 |
| R8-1019 | MG-974 | Convert the corpus, MGL taxonomy and holdout harnesses | interact | research-only | 1 | R-IDEA-7167 |
| R8-1020 | MG-975 | Runner failure stand-ins, recorded-input no-peek checks and the fixture regeneration test | create | research-only | 1 | R-IDEA-7154 |
| R8-1021 | MG-975 | Runner failure stand-ins, recorded-input no-peek checks and the fixture regeneration test | persist | research-only | 1 | R-IDEA-7169 |
| R8-1022 | MG-976 | Convert the in-process entry tests e02, e06, e17, e29, e59 and e43 to fixture-fed CTest tests | other | research-only | 1 | R-IDEA-0016 |
| R8-1023 | MG-976 | Convert the in-process entry tests e02, e06, e17, e29, e59 and e43 to fixture-fed CTest tests | interact | research-only | 1 | R-IDEA-0035 |
| R8-1024 | MG-976 | Convert the in-process entry tests e02, e06, e17, e29, e59 and e43 to fixture-fed CTest tests | persist | research-only | 2 | R-IDEA-7157, R-IDEA-7165 |
| R8-1025 | MG-976 | Convert the in-process entry tests e02, e06, e17, e29, e59 and e43 to fixture-fed CTest tests | guard | research-only | 1 | R-IDEA-7164 |
| R8-1026 | MG-985 | mg_core builds warning-clean with GCC and Clang (generators, analysis, evolution, composer) and cross-platform note identity | create | research-only | 1 | R-IDEA-31217 |
| R8-1027 | MG-992 | Portable tests: core, cli, research, governance, repo_check and ledger tests | present | research-only | 1 | R-IDEA-13015 |
| R8-1028 | MG-1000 | F01-a MG-769 pass record check and owner authority matrix | persist | research-only | 4 | R-IDEA-6041, R-IDEA-6042, R-IDEA-6043, R-IDEA-6089 |
| R8-1029 | MG-1000 | F01-a MG-769 pass record check and owner authority matrix | create | research-only | 1 | R-IDEA-6088 |
| R8-1030 | MG-1005 | F05-a `mg_repo_check test-census` from the ctest json-v1 reader | persist | research-only | 5 | R-IDEA-6044, R-IDEA-6052, R-IDEA-6053, R-IDEA-6058, R-IDEA-6060 |
| R8-1031 | MG-1110 | FB-076 Brief overlap-audit tool (`mg_evidence`, counts only) | guard | research-only | 1 | R-IDEA-11653 |
| R8-1032 | MG-1110 | FB-076 Brief overlap-audit tool (`mg_evidence`, counts only) | measure | research-only | 1 | R-IDEA-8044 |
## Research C features deduplicated against the capability features

| research cap | title | units | CAP ids |
|---|---|---|---|
| CA-001 | extends PG-27: onset-alignment coordination metric | 1 | CAP-1022 |
| CA-002 | extends PG-40: bounded recurrence and degenerate-loop flag | 1 | CAP-0927 |
| CA-003 | extends PG-24: per-track chord_tone_ratio | 1 | CAP-0965 |
| CA-004 | extends PG-26: long-range structure measure | 2 | CAP-0934 |
| CA-005 | extends PG-17: similarity screen in CLI, MCP and GUI | 1 | CAP-0651 |
| CA-006 | extends PG-40: repetition per role | 1 | CAP-0928 |
| CA-007 | extends PG-19: event-run copy-overlap screen | 2 | CAP-1111 |
| CA-008 | Key estimation and key checks | 8 | CAP-0960, CAP-0970, CAP-0975, CAP-0980, CAP-0981, CAP-0984, R8-485 |
| CA-009 | Cadence and phrase-end diagnostics | 7 | CAP-0923, CAP-0962, CAP-1070, CAP-1234, CAP-1235 |
| CA-010 | Chord-fit metrics | 7 | CAP-0787, CAP-0965, CAP-0966, CAP-0974, CAP-1069 |
| CA-011 | Metric catalog assumption and scope flags | 8 | CAP-0738, CAP-0782, CAP-0859, CAP-1027, CAP-1028, CAP-1032, CAP-1231, R8-549 |
| CA-012 | Metric confidence and uncertainty reporting | 5 | CAP-1036, CAP-1040, CAP-1041, CAP-1042 |
| CA-013 | Analyzer reads the real notes | 9 | CAP-0987, CAP-1034, CAP-1037, CAP-1089, CAP-1092, CAP-1208, CAP-1223, CAP-1238 |
| CA-014 | New descriptors in the metric registry | 6 | CAP-0802, CAP-1022, CAP-1025, CAP-1050, CAP-1157 |
| CA-015 | Motif recurrence reports | 7 | CAP-0801, CAP-0803, CAP-1091, CAP-1095, CAP-1097, CAP-1098 |
| CA-016 | Form audit and realised section tension | 4 | CAP-0763, CAP-0918, CAP-1248 |
| CA-017 | Per-engine hard and soft rule reports | 4 | CAP-0257, CAP-0944, CAP-0953, CAP-0956 |
| CA-018 | Brief adherence checks on plan and song | 6 | CAP-0823, CAP-0826, CAP-0829, CAP-0919 |
| CA-019 | Brief adherence by constraint load | 5 | CAP-0729, CAP-0732, CAP-0825 |
| CA-020 | Metric bands from the musician's own corpus | 2 | CAP-0254, CAP-0297 |
| CA-021 | Calibrated genre and style bands | 6 | CAP-0733, CAP-0783, CAP-0784, CAP-0827, CAP-1012, CAP-1096 |
| CA-022 | Part collision and masking warnings | 3 | CAP-1057 |
| CA-023 | Pareto ranking correctness and stability | 6 | CAP-0840, CAP-0842, CAP-1008, CAP-1009, CAP-1010 |
| CA-024 | Search pool, diversity and tension-curve ranking | 6 | CAP-0839, CAP-0841, CAP-0946, CAP-0957 |
| CA-025 | Critique loop acceptance and stop gates | 10 | CAP-0852, CAP-0857, CAP-0858, CAP-1165, CAP-1173, CAP-1191, CAP-1195 |
| CA-026 | Critic findings grounded in facts and brief | 7 | CAP-0853, CAP-0854, CAP-0856, CAP-0892, CAP-0941, CAP-1050 |
| CA-027 | Located note repair and whole-song recheck | 4 | CAP-0954, CAP-1051, CAP-1164, CAP-1186 |
| CA-028 | Edit continuity and locality metrics | 6 | CAP-0767, CAP-0768, CAP-0819, CAP-1183 |
| CA-029 | Multi-role chain verification | 10 | CAP-0560, CAP-0764, CAP-0793, CAP-1219, CAP-1230, MG-1055 |
| CA-030 | Validity versus content: abstention and degeneracy | 5 | CAP-0886, CAP-1035, CAP-1050, CAP-1076, CAP-1216 |
| CA-031 | Provider-backed critic and repair safeguards | 5 | CAP-0852, CAP-1218 |
| CA-032 | Blind listening sheet import into ranking | 1 | CAP-0184 |
| CA-033 | Metric oracle documentation and doc-code agreement | 3 | CAP-0757, CAP-0785, CAP-1024 |
| CA-034 | Analysis profile, scope and entry-point parity | 6 | CAP-0310, CAP-0469, CAP-0777, CAP-1035 |
| CB-001 | extends PG-05: third-party reader reparse arm | 2 | CAP-0761, CAP-0762 |
| CB-002 | Statistics methods and oracle coverage | 6 | CAP-0775, CAP-0776, CAP-0992, CAP-1000 |
| CB-003 | Study readiness and method-precondition checks before seal | 8 | CAP-0586, CAP-0731, CAP-0799, CAP-0818, CAP-0897, CAP-0998, CAP-1059 |
| CB-004 | Bench arm and seed design guards | 8 | CAP-0652, CAP-0655, CAP-0739, CAP-0742, CAP-0847, CAP-0883, CAP-1006 |
| CB-005 | Study route and tool-loop semantics | 10 | CAP-0077, CAP-0774, CAP-0821, CAP-0867, CAP-1015, CAP-1133, CAP-1172 |
| CB-006 | Provider call records, fallback and outage handling | 7 | CAP-0050, CAP-0052, CAP-0061, CAP-0119, CAP-0547, CAP-0582, CAP-0746 |
| CB-007 | Paid arm registration, preflight and spend refusals | 6 | CAP-0073, CAP-0079, CAP-0080, CAP-0553, CAP-0653 |
| CB-008 | Uncertain and interrupted cell reruns | 6 | CAP-0548, CAP-0553, CAP-0578, CAP-0654, CAP-0702, CAP-0703 |
| CB-009 | Bench cells.jsonl record fields | 8 | CAP-0063, CAP-0554, CAP-0698, CAP-0742, CAP-0751, CAP-0870 |
| CB-010 | mg_evidence ports: songs, cells and paired analysis | 10 | CAP-0569, CAP-0620, CAP-0748, CAP-0882, CAP-0999, CAP-1055 |
| CB-011 | mg_evidence command hygiene and runner modes | 9 | CAP-0571, CAP-0614, CAP-0749, CAP-0765, CAP-0879, CAP-0880, CAP-0881 |
| CB-012 | Analysis step time bounds under load | 7 | CAP-0570, CAP-0572, CAP-0626, CAP-0627, CAP-0628, CAP-0888 |
| CB-013 | Analysis error reporting and robust inputs | 7 | CAP-0888, CAP-0990, CAP-0995, CAP-1036, CAP-1052 |
| CB-014 | Batch and run report arithmetic and rounding | 8 | CAP-0869, CAP-0874, CAP-0883, CAP-0885, CAP-0935, CAP-0936 |
| CB-015 | Benchmark harness parity with product repair settings | 6 | CAP-0805, CAP-0806, CAP-0863, CAP-1116, CAP-1169 |
| CB-016 | Run output keeping: songs, attempts and manifests | 10 | CAP-0564, CAP-0565, CAP-0580, CAP-0615, CAP-0745, CAP-0747, CAP-0868, CAP-0890 |
| CB-017 | Runs start from frozen build and verified binaries | 7 | CAP-0559, CAP-0561, CAP-0585, CAP-0677, CAP-0679 |
| CB-018 | Quiet-window scheduling and pause gate | 4 | CAP-0556, CAP-0573, CAP-0577 |
| CB-019 | Run driver logs, liveness and outcomes | 7 | CAP-0574, CAP-0575, CAP-0607, CAP-0873, CAP-0886, CAP-0889 |
| CB-020 | Reference leakage screening | 5 | CAP-0127, CAP-0750, CAP-0994, CAP-1013, CAP-1114 |
| CB-021 | No-peek isolation of outcomes and registered inputs | 8 | CAP-0605, CAP-0609, CAP-0610, CAP-0692, CAP-0701, CAP-1224 |
| CB-022 | Discovery lab shortlist and warnings | 5 | CAP-0837, CAP-0838, CAP-0872 |
| CB-023 | Lab promotion review records | 3 | CAP-0616, CAP-0617, CAP-0671 |
| CB-024 | Reproduction and determinism arms | 7 | CAP-0557, CAP-0689, CAP-0769, CAP-0770, CAP-0813 |
| CB-025 | Regenerated corpus selection and reruns | 5 | CAP-0555, CAP-0583, CAP-0630, CAP-0743 |
| CB-026 | Equivalence compare and tolerance keys | 6 | CAP-0778, CAP-0811, CAP-0812, CAP-1002 |
| CB-027 | Experiment design extensions | 3 | CAP-0730, CAP-0744, CAP-1017 |
| CB-028 | Published result schema, manifests and error taxonomy | 3 | CAP-0740, CAP-0797, CAP-0863 |
| CC-001 | extends PG-10: album palette signature and cross-track motif links check | 1 | CAP-0165 |
| CC-002 | extends PG-47: untouched cells keep their notes after a local edit (merged CE-035, CE-037: same locality ask) | 7 | CAP-1071, CAP-1232, R8-511 |
| CC-003 | extends PG-34: warn when a track register cannot host its engine | 3 | CAP-1134 |
| CC-004 | extends PG-38: pitched engines are seed-sensitive or reported insensitive | 2 | CAP-0194 |
| CC-005 | MGL plan header fields: style, genre, declared constraints and compact form | 6 | CAP-0265, CAP-0370, CAP-0828, CAP-0921, CAP-1086 |
| CC-006 | Offline brief parsing: preset mapping, fallback, readings, blends and duration | 8 | CAP-0154, CAP-0156, CAP-0266, CAP-0376, CAP-1132 |
| CC-007 | Planner prompt: tempo, key and metre only as the person set them | 4 | CAP-0022, CAP-1079, CAP-1127, CAP-1275 |
| CC-008 | MGL compile and validate diagnostics for no-op, unrealised and malformed input | 7 | CAP-0329, CAP-0330, CAP-0333, CAP-1071, CAP-1072, CAP-1125 |
| CC-009 | MGL voicing, follow and section overrides realised in notes | 5 | CAP-0321, CAP-0964, CAP-1075 |
| CC-010 | Section energy realised as density, register and texture | 6 | CAP-0256, CAP-0920, CAP-0925, R8-129 |
| CC-011 | Bar-level and infill controls: attributes, density, repetition and mood | 4 | CAP-0245, CAP-0372, CAP-0446, CAP-0448 |
| CC-012 | Section transitions: devices, window length and on/off switch | 6 | CAP-0290, CAP-0483, CAP-1131, CAP-1188, CAP-1236, CAP-1237 |
| CC-013 | Expression, automation and humanised timing | 7 | CAP-0248, CAP-0258, CAP-0922, CAP-1146, CAP-1207 |
| CC-014 | Orchestration and register diagnostics | 6 | CAP-0271, CAP-0316, CAP-0968, CAP-0982, CAP-1083, CAP-1084 |
| CC-015 | Role and instrument pitch ranges: one source and instrument-aware gate | 3 | CAP-0319, CAP-1054, CAP-1062 |
| CC-016 | Deterministic lock-safe repair of hard violations | 6 | CAP-0955, CAP-1121, CAP-1166, CAP-1167, CAP-1170 |
| CC-017 | Failure and realisation reports | 3 | CAP-0206, CAP-0830, CAP-1120 |
| CC-018 | In-app repair turns carry full diagnostics | 8 | CAP-0425, CAP-0876, CAP-1168, CAP-1171, CAP-1174, CAP-1176, R8-534 |
| CC-019 | AI song spec and album bible guards and prompt kit | 4 | CAP-0831, CAP-1122, CAP-1128, R8-478 |
| CC-020 | Rerun a failed multi-step run from the suspicious step | 1 | CAP-0886 |
| CC-021 | Window failure and stop behaviour in result.json | 4 | CAP-0861, CAP-0862, CAP-0863 |
| CC-022 | Theme reuse across sections | 5 | CAP-0248, CAP-0261, CAP-0337, CAP-0924 |
| CC-023 | Theme tagging and form return | 3 | CAP-0929, CAP-1074, CAP-1094 |
| CC-024 | Motif transforms: diatonic, re-metered, pickup, metre- and key-aware mutation | 7 | CAP-0205, CAP-0241, CAP-0242, CAP-0334, CAP-0338, R8-204 |
| CC-025 | Melody-chord fit, meter-aware beats and cadence checks | 7 | CAP-0261, CAP-0447, CAP-0482, CAP-0948, CAP-0961, CAP-0972, CAP-0985 |
| CC-026 | Engine note hygiene and seed-driven pitch choice | 3 | CAP-0260, CAP-0943, CAP-0952 |
| CC-027 | Accompaniment from existing parts: harmonize and conditioned drums | 3 | CAP-0269, CAP-0942 |
| CC-028 | Song-level transformations: clips to song, restyle, lyrics | 3 | CAP-0183, CAP-0263, CAP-0437 |
| CC-029 | Tuning tables and microtonal realisation | 3 | CAP-0422, CAP-0900 |
| CC-030 | Techno drum strategy hi-hat fix | 2 | CAP-0285, CAP-0289 |
| CC-031 | Strategy catalog and genre recipe quality | 6 | CAP-0158, CAP-0160, CAP-0161, CAP-0287, CAP-0833, CAP-1011 |
| CC-032 | Form templates: final-chorus key change and fuller sonata form | 2 | CAP-0250, CAP-0300 |
| CC-033 | Plan-to-realisation consistency: engines, instruments, roles and defaults | 5 | CAP-0926, CAP-0931, CAP-0951, CAP-1124, CAP-1221 |
| CC-034 | Research register and citation integrity checks | 5 | CAP-0791, CAP-0792, CAP-0810, CAP-0814, CAP-0815 |
| CC-035 | Evidence counting and validation report correctness | 7 | CAP-0756, CAP-0790, CAP-0800, CAP-0817, CAP-1014, CAP-1088 |
| CC-036 | Billed scholarly API calls survive console encoding errors | 1 | RP-254 |
| CC-037 | rejected by the owner: owner chose FC-039 (record only, not a feature) | 1 | CAP-1129 |
| CD-001 | Export songs as format-0 and production MIDI | 2 | CAP-0218, CAP-0233 |
| CD-002 | Export songs as LilyPond and ABC | 1 | CAP-0220 |
| CD-003 | Open songs in a DAW via project file or plug-in | 2 | CAP-0202 |
| CD-004 | Re-import externally edited MIDI as a candidate or revision | 2 | CAP-0435, CAP-0441 |
| CD-005 | Export options: missing output folder and muted tracks | 2 | CAP-0215, CAP-0221 |
| CD-006 | Carry plan fields through SMF export and re-import | 5 | CAP-0223, CAP-0226, CAP-0910 |
| CD-007 | Keep every note through MIDI export | 4 | CAP-0904, CAP-0947, R8-121 |
| CD-008 | Per-file export-loss report | 4 | CAP-0225, CAP-0234, CAP-0235, CAP-0236 |
| CD-009 | Check MusicXML export structure before writing | 2 | CAP-0239, CAP-0914 |
| CD-010 | Lenient MIDI import of malformed and format-0 files | 2 | CAP-0279, CAP-0280 |
| CD-011 | Import MIDI structure: sections, chord map and track map | 2 | CAP-0279, CAP-0989 |
| CD-012 | Transcribe performance MIDI into a clean score | 1 | CAP-0366 |
| CD-013 | Import MusicXML into a song | 3 | CAP-0279, CAP-0437 |
| CD-014 | Import ABC and JSON note lists | 1 | CAP-0279 |
| CD-015 | DAW export guidance and checklist | 3 | CAP-0200, CAP-0201, CAP-0911 |
| CD-016 | Library-specific keyswitch articulation profiles | 1 | CAP-0272 |
| CD-017 | Guided export assistant from the CLI | 2 | CAP-0213, CAP-0588 |
| CD-018 | Offline audio preview with the user's FluidSynth | 1 | CAP-0398 |
| CD-019 | Fractal animation driven by the song | 1 | CAP-0414 |
| CD-020 | VisualCore adapter from score features | 2 | CAP-0423 |
| CD-021 | Qualified-file check of exported songs | 1 | CAP-0997 |
| CD-022 | Classify round-trip losses by synchronization | 1 | CAP-0860 |
| CD-023 | Record note-level authorship | 7 | CAP-0339, CAP-1106, MG-1044 |
| CD-024 | Tamper-evident revision history | 7 | CAP-1100, CAP-1184, CAP-1193, CAP-1197, CAP-1198 |
| CD-025 | Inspect and export provenance | 3 | CAP-0342, CAP-0691, CAP-0804 |
| CD-026 | Reference and licence declarations | 3 | CAP-0440, CAP-0672, CAP-1101 |
| CD-027 | Rename originality screening to reference-overlap screening | 3 | CAP-0637, CAP-1110, CAP-1115 |
| CD-028 | Screen melodies for near-copies and memorised themes | 5 | CAP-1111, CAP-1113 |
| CD-029 | Scan plans for listed artist and song names | 1 | CAP-1130 |
| CD-030 | Pin and verify the served Claude model | 3 | CAP-1102, CAP-1105, MG-1155 |
| CD-031 | Check run calls against frozen config and registration | 4 | CAP-0580, CAP-0649, CAP-0650 |
| CD-032 | Count provider failure after a valid plan separately | 1 | CAP-0868 |
| CD-033 | Run outcome classes and per-cell summary | 3 | CAP-0097, CAP-0884, CAP-0949 |
| CD-034 | Refuse synthetic and copied rows as real evidence | 6 | CAP-0870, CAP-0871, CAP-0885 |
| CD-035 | Paid block end check | 2 | CAP-0075, CAP-0564 |
| CD-036 | Song index, backup and integrity check | 3 | CAP-0282, CAP-0669, CAP-0877 |
| CD-037 | Back up evidence without secrets or large files | 1 | CAP-0667 |
| CD-038 | Split and route oversized evidence bundles | 5 | CAP-0576, CAP-0875 |
| CD-039 | Sign evidence bundles with the owner key | 2 | CAP-0558 |
| CD-040 | Hash manifests for study files and corpora | 4 | CAP-0568, CAP-0743, CAP-0865, CAP-0898 |
| CD-041 | Record build and command in lab output | 2 | CAP-1003 |
| CD-042 | Cite gate runs and governed report hashes in the ledger | 2 | CAP-0958, CAP-1068 |
| CD-043 | Declare repeatability per artifact | 2 | CAP-0864, CAP-1178 |
| CD-044 | Independent checkers of engine output | 2 | CAP-0959, CAP-1104 |
| CD-045 | Holdout-safe repository search helper | 1 | CAP-0723 |
| CD-046 | extends PG-01: AI-involvement, provenance and licence marks in exports | 14 | CAP-0216, CAP-0901, CAP-0902, R8-466 |
| CD-047 | extends PG-05: export losses checked by independent readers | 6 | CAP-0236, CAP-0758, CAP-0912 |
| CD-048 | extends PG-04: local and provider model configuration records | 7 | CAP-0060, CAP-0566, CAP-0878, R8-048 |
| CD-049 | extends PG-42: dynamics in MusicXML export | 1 | CAP-0905 |
| CD-050 | extends PG-43/PG-44: tempo, key and chord details in MusicXML | 2 | CAP-0905 |
| CD-051 | extends PG-31: keep rejected plan text and repair diagnostics | 1 | CAP-0916 |
| CD-052 | extends PG-12: model and app version per revision | 2 | R8-521 |
| CE-001 | Metre, duration and tempo options for generate | 8 | CAP-0023, CAP-0259, CAP-0375, CAP-0530, CAP-0599, CAP-1119 |
| CE-002 | Offline brief reading for genre, tempo and title | 6 | CAP-0155, CAP-0178, CAP-0377, CAP-0378, CAP-0663 |
| CE-003 | Plan fidelity diagnostics against brief and spec | 5 | CAP-0332, CAP-0829, CAP-0933, CAP-1213 |
| CE-004 | MGL language extensions: genre, expression and typed parameters | 4 | CAP-0159, CAP-0327, CAP-1211 |
| CE-005 | Plan selection, repair and failure records | 6 | CAP-0177, CAP-0374, CAP-0868, CAP-1165, CAP-1168 |
| CE-006 | Role tool loop: subsets, options and verifier gating | 7 | CAP-0453, CAP-0460, CAP-0461, CAP-1085, CAP-1227, CAP-1228, CAP-1229 |
| CE-007 | Headless candidate, variation and undo actions | 4 | CAP-0533, CAP-0534, CAP-0541, CAP-0843 |
| CE-008 | CLI-GUI parity for export, render and song creation | 6 | CAP-0587, CAP-0684, CAP-0690, CAP-0726, CAP-1177, CAP-1196 |
| CE-009 | MCP server discovery and lifecycle robustness | 5 | CAP-0996, CAP-1016, CAP-1018, CAP-1026 |
| CE-010 | CLI option and error handling | 4 | CAP-0189, CAP-0511, CAP-0531, CAP-0537 |
| CE-011 | Promote and merge draft branches from CLI and MCP | 2 | CAP-0432, CAP-0619 |
| CE-012 | Album creation from the CLI | 2 | CAP-0162, CAP-0532 |
| CE-013 | Real providers from the studio CLI | 7 | CAP-0045, CAP-0047, CAP-0062, CAP-0196, CAP-0807 |
| CE-014 | Budgeted Claude runs and campaigns from the CLI | 2 | CAP-0051, CAP-0153 |
| CE-015 | Backup, restore and older-project opening | 6 | CAP-0188, CAP-0440, CAP-0666, CAP-0668 |
| CE-016 | Portable archive transfer between machines | 13 | CAP-0381, CAP-0665, CAP-0693, CAP-0809, CAP-1135 |
| CE-017 | Workspace durability under crash and power faults | 4 | CAP-0694, CAP-1199, CAP-1240 |
| CE-018 | Workspace concurrency, revisions and task completion | 4 | CAP-0440, CAP-0694, CAP-1199, CAP-1220 |
| CE-019 | Reference-addressed track and note edits | 4 | CAP-1123, CAP-1189, CAP-1192, CAP-1200 |
| CE-020 | Edit scope enforcement and preservation reporting | 8 | CAP-0132, CAP-0427, CAP-1192, R8-538 |
| CE-021 | Whole-song checks after merges | 3 | CAP-1019, CAP-1020 |
| CE-022 | Fuzzing plans and proposals against validator and locks | 3 | CAP-0102, CAP-0608, CAP-0993 |
| CE-023 | Cell edit locality tests | 5 | CAP-1154, MG-1102 |
| CE-024 | Generation failure explanations | 3 | CAP-0311, CAP-0506 |
| CE-025 | Ranking transparency and steering | 4 | CAP-0182, CAP-0286, CAP-0310, CAP-0522 |
| CE-026 | Version history and draft comparison in the studio | 2 | CAP-0439, CAP-0510 |
| CE-027 | Edit scope and snap controls | 3 | CAP-0193, CAP-0356, CAP-0467 |
| CE-028 | Review before AI changes apply | 2 | CAP-0349, CAP-0373 |
| CE-029 | Album and autonomous loop screens | 2 | CAP-0162, CAP-0455 |
| CE-030 | Live accompaniment from MIDI input | 1 | CAP-0262 |
| CE-031 | Soundfonts from non-ASCII paths | 1 | CAP-0400 |
| CE-032 | iOS app over mg_core | 1 | CAP-0407 |
| CE-033 | Role routing table editing in the studio | 1 | R8-004 |
| CE-034 | extends PG-30: grammar-constrained MGL plan generation | 2 | CAP-0113 |
| CE-036 | extends PG-02: locks on every mutation entry point | 1 | CAP-1253 |
| CE-038 | extends PG-15: three-way rebase of stale disjoint proposals | 1 | CAP-1201 |
| CE-039 | extends PG-16: branch merge under interleaved editing | 1 | CAP-0781 |
| CF-001 | Spend ledger: billed vs booked reconciliation | 7 | CAP-0065, CAP-0066, CAP-0067, CAP-0071, CAP-0074 |
| CF-002 | Paid driver: refusal handling, resume and key switching | 9 | CAP-0057, CAP-0072, CAP-0073, CAP-0097, CAP-0098, CAP-0128 |
| CF-003 | Prompt caching and batch route for long stages | 3 | CAP-0046, CAP-0069, CAP-0110 |
| CF-004 | Cost records and per-song cost reports | 7 | CAP-0069, CAP-0070, CAP-0130, CAP-0131, CAP-0138 |
| CF-005 | Dry-run spend pricing | 4 | CAP-0044, CAP-0082, CAP-0100 |
| CF-006 | Preflight token estimate and reservation guards | 4 | CAP-0033, CAP-0134, CAP-0135, R8-050 |
| CF-007 | Per-role output limits | 5 | CAP-0032, CAP-0133, CAP-0136 |
| CF-008 | Token-cap enforcement in role loops | 5 | CAP-0093, CAP-0121, CAP-0123, CAP-0137 |
| CF-009 | Budget screen: billed vs booked | 1 | CAP-0034 |
| CF-010 | Study-driven generation defaults | 3 | CAP-0139 |
| CF-011 | Provider request limits and truncation reporting | 5 | CAP-0014, CAP-0083, CAP-0086, CAP-0104 |
| CF-012 | Provider call timing records | 3 | CAP-0058, CAP-0115, CAP-0116 |
| CF-013 | Offline egress proof | 6 | CAP-0053, CAP-0078, CAP-0084, CAP-0089, CAP-0092 |
| CF-014 | Host allowlist and redirect refusal | 3 | CAP-0090, CAP-0094, CAP-0095 |
| CF-015 | Outbound payload minimisation and local-first routing | 4 | CAP-0064, CAP-0085, CAP-0091, CAP-0125 |
| CF-016 | extends PG-58: payload audit against declared policy | 1 | CAP-0124 |
| CF-017 | extends PG-30: grammar-constrained local MGL decoding | 2 | CAP-0105 |
| CF-018 | Uncertain provider call resend policy | 4 | CAP-0117, CAP-0118, R8-044 |
| CF-019 | Provider failure and refusal classification | 4 | CAP-0096, CAP-0108, CAP-0122 |
| CF-020 | Driver outage decision and rate pacing | 6 | CAP-0099, CAP-0114 |
| CF-021 | Request scheduler rate-limit pacing | 1 | CAP-0114 |
| CF-022 | Consent offers after local failure or outage | 2 | CAP-0012, CAP-0042 |
| CF-023 | Send consent: rights and neutral design | 4 | CAP-0010, CAP-0016, CAP-0048 |
| CF-024 | API key ring in GUI and connect | 2 | CAP-0003, CAP-0007 |
| CF-025 | Provider capability probe and model labels | 3 | CAP-0086, CAP-0101 |
| CF-026 | Secret sweep and record anonymisation | 4 | CAP-0049, CAP-0054, CAP-0673 |
| CF-027 | Threat model mitigations t01 and t20 | 1 | R8-042 |
| CF-028 | Analyser facts as estimates in prompts | 1 | CAP-0103 |
| CF-029 | Line-ending rules for hashed files | 6 | CAP-1151, CAP-1152 |
| CF-030 | Cross-build reproduction checks in CI | 6 | CAP-0606, CAP-0741, CAP-1150, MG-772 |
| CF-031 | Deterministic exports without dates | 1 | CAP-1141 |
| CF-032 | Extension isolation and manifests on macOS and Linux | 2 | CAP-0710, CAP-1251 |
| CF-033 | Product port to Linux and macOS | 1 | CAP-0596 |
| CF-034 | Build job limits and shared compiler cache | 3 | CAP-0545, CAP-0632, CAP-0683 |
| CF-035 | Architecture dependency rules | 3 | CAP-0695, CAP-1149, CAP-1153 |
| CF-036 | Windows installer and licence register | 2 | CAP-0408, CAP-0629 |
| CF-037 | Gate and evidence records | 3 | CAP-0597, CAP-0633, CAP-1001 |
| CF-038 | Songwriter guide best-MIDI tips | 5 | CAP-0528, CAP-0529, CAP-0822 |
| CF-039 | User docs scope and omission statements | 4 | CAP-0526, CAP-0711, CAP-0834, CAP-0903 |
| CF-040 | User docs feature behaviour notes | 6 | CAP-0546, CAP-0600, CAP-0644, CAP-1077, R8-414, R8-418 |
| CF-041 | Stale doc statements and link checks | 5 | CAP-0642, CAP-0719, CAP-1256, R8-413, R8-416 |
| CF-042 | Claim wording in code and model reference | 6 | CAP-0641, R8-547, R8-548, R8-556 |
| CF-043 | Repository front matter and platform statements | 8 | CAP-0713, CAP-0715, CAP-0721, CAP-0724 |
| CF-044 | ADR numbering and status | 4 | CAP-0695, CAP-0697, CAP-0712 |
| CF-045 | Research ledger v2 and checker | 5 | CAP-0794, CAP-0795, CAP-0796, CAP-1067 |
| CF-046 | mg_ledger command checks | 3 | CAP-0625, CAP-0634, CAP-1082 |
| CF-047 | Governance record consistency checks | 6 | CAP-0598, CAP-0759, CAP-1143, CAP-1254, R8-553 |
| CF-048 | Manuscript and plan generator checks | 5 | CAP-0662, CAP-0664, CAP-0814, CAP-0816, CAP-1063 |
| CF-049 | Runbook rule cards and doc headers | 4 | CAP-0714, CAP-0717, CAP-0725 |
| CF-050 | End-user flow test coverage | 1 | CAP-1255 |
| CF-051 | Versioned documentation library (parked until next release candidate) | 1 | CAP-0670 |
