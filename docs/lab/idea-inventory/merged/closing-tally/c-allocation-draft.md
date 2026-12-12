# Option C allocation draft (engineering review lane, 2026-12-12)

DRAFT backlog entries only: nothing here is written to `.autonomy/ledger.json` or `docs/lab/paper/ledger.json`. Allocation waits for the owner to extend the 22:07 allocate-as-backlog approval to the C features (steer.md 11.7.128). Grouping rule (Codex 11.7.127): one capability = one action family on one artifact for one actor; never by shared words alone. Membership changes are in capability-regroup.tsv. Each AC row names a planted failure and a test name; planted failures marked "planted:" are generated placeholders to be sharpened in Spec Kit specify.

Columns of c-allocation-draft.tsv: draft_id, name, actor, artifact, class, phase, ac_no, ac_action, ac_acceptance, planted_failure, test, unit_ids, source, nearest_mgs.

## Capability features (CAP)

All entries: phase Backlog (draft, owner approval pending). AC rows, planted failures, tests and unit ids are in the .tsv.

| draft id | name | actor | artifact | class | source | AC rows | nearest MGs |
|---|---|---|---|---|---|---|---|
| CAP-0001 | [privacy/provider/consent/spend] A/B player, musician: interact | musician | A/B player | privacy-provider-consent-spend | eng | 1 | MG-1140, MG-1045, MG-269, MG-284, MG-526 |
| CAP-0002 | [privacy/provider/consent/spend] MGL plan and diagnostics, musician: interact | musician | MGL plan and diagnostics | privacy-provider-consent-spend | research | 1 | MG-588 |
| CAP-0003 | [privacy/provider/consent/spend] consent store and dialog, musician: interact | musician | consent store and dialog | privacy-provider-consent-spend | eng | 1 | MG-486, MG-179, MG-576, MG-495, MG-1154 |
| CAP-0004 | [privacy/provider/consent/spend] consent store and dialog, musician: persist | musician | consent store and dialog | privacy-provider-consent-spend | research | 2 | MG-486, MG-179, MG-576, MG-495, MG-1154 |
| CAP-0005 | [privacy/provider/consent/spend] consent store and dialog, musician: present | musician | consent store and dialog | privacy-provider-consent-spend | joint | 2 | MG-677, MG-062, MG-179, MG-576, MG-590 |
| CAP-0006 | [privacy/provider/consent/spend] evaluation: form and tension, musician: guard | musician | evaluation: form and tension | privacy-provider-consent-spend | research | 1 | MG-588 |
| CAP-0007 | [privacy/provider/consent/spend] experiment runner (mg_evidence), musician: present | musician | experiment runner (mg_evidence) | privacy-provider-consent-spend | research | 1 | MG-595, MG-1133, MG-1134 |
| CAP-0008 | [privacy/provider/consent/spend] exported MIDI or package, musician: create | musician | exported MIDI or package | privacy-provider-consent-spend | eng | 1 | MG-202, MG-432 |
| CAP-0009 | [privacy/provider/consent/spend] performance bench, musician: persist | musician | performance bench | privacy-provider-consent-spend | eng | 1 | MG-329, MG-293 |
| CAP-0010 | [privacy/provider/consent/spend] piano roll, musician: interact | musician | piano roll | privacy-provider-consent-spend | eng | 3 | MG-544, MG-429 |
| CAP-0011 | [privacy/provider/consent/spend] proposal review, musician: create | musician | proposal review | privacy-provider-consent-spend | eng | 1 | MG-473, MG-747, MG-688, MG-376 |
| CAP-0012 | [privacy/provider/consent/spend] proposal review, musician: measure | musician | proposal review | privacy-provider-consent-spend | eng | 1 | - |
| CAP-0013 | [privacy/provider/consent/spend] proposal review, musician: present | musician | proposal review | privacy-provider-consent-spend | eng | 1 | MG-1061, MG-1059 |
| CAP-0014 | [privacy/provider/consent/spend] provider keys and connection, musician: guard | musician | provider keys and connection | privacy-provider-consent-spend | eng | 3 | MG-062, MG-1076, MG-872, MG-598, MG-871 |
| CAP-0015 | [privacy/provider/consent/spend] provider keys and connection, musician: interact | musician | provider keys and connection | privacy-provider-consent-spend | joint | 5 | MG-590, MG-488, MG-485 |
| CAP-0016 | [privacy/provider/consent/spend] provider keys and connection, musician: persist | musician | provider keys and connection | privacy-provider-consent-spend | eng | 1 | MG-590, MG-488, MG-485 |
| CAP-0017 | [privacy/provider/consent/spend] provider keys and connection, musician: present | musician | provider keys and connection | privacy-provider-consent-spend | eng | 3 | MG-586, MG-171, MG-990 |
| CAP-0018 | [privacy/provider/consent/spend] provider request (send preview, payload, egress), musician: create | musician | provider request (send preview, payload, egress) | privacy-provider-consent-spend | eng | 1 | MG-1080, MG-487, MG-453, MG-216, MG-388 |
| CAP-0019 | [privacy/provider/consent/spend] provider request (send preview, payload, egress), musician: interact | musician | provider request (send preview, payload, egress) | privacy-provider-consent-spend | joint | 3 | MG-1080, MG-487, MG-453, MG-216, MG-388 |
| CAP-0020 | [privacy/provider/consent/spend] provider request (send preview, payload, egress), musician: present | musician | provider request (send preview, payload, egress) | privacy-provider-consent-spend | eng | 2 | MG-1080, MG-487, MG-453, MG-216, MG-388 |
| CAP-0021 | [privacy/provider/consent/spend] role orchestration, musician: present | musician | role orchestration | privacy-provider-consent-spend | eng | 2 | MG-341, MG-468 |
| CAP-0022 | [privacy/provider/consent/spend] song workspace, musician: create | musician | song workspace | privacy-provider-consent-spend | eng | 1 | MG-490 |
| CAP-0023 | [privacy/provider/consent/spend] song workspace, musician: guard | musician | song workspace | privacy-provider-consent-spend | eng | 1 | MG-346, MG-330, MG-341 |
| CAP-0024 | [privacy/provider/consent/spend] song workspace, musician: persist | musician | song workspace | privacy-provider-consent-spend | eng | 1 | - |
| CAP-0025 | [privacy/provider/consent/spend] song workspace, musician: present | musician | song workspace | privacy-provider-consent-spend | eng | 2 | MG-341, MG-595 |
| CAP-0026 | [privacy/provider/consent/spend] spend ledger, musician: create | musician | spend ledger | privacy-provider-consent-spend | research | 2 | MG-463, MG-1128, MG-1134, MG-468, MG-509 |
| CAP-0027 | [privacy/provider/consent/spend] spend ledger, musician: interact | musician | spend ledger | privacy-provider-consent-spend | research | 1 | MG-463, MG-1128, MG-1134, MG-468, MG-509 |
| CAP-0028 | [privacy/provider/consent/spend] spend ledger, musician: present | musician | spend ledger | privacy-provider-consent-spend | research | 1 | MG-463, MG-1128, MG-1134, MG-468, MG-509 |
| CAP-0029 | [privacy/provider/consent/spend] studio window, musician: guard | musician | studio window | privacy-provider-consent-spend | eng | 1 | MG-550, MG-404 |
| CAP-0030 | [privacy/provider/consent/spend] studio window, musician: persist | musician | studio window | privacy-provider-consent-spend | eng | 1 | MG-587, MG-471 |
| CAP-0031 | [privacy/provider/consent/spend] studio window, musician: present (part 1 of 2) | musician | studio window | privacy-provider-consent-spend | eng | 5 | MG-587, MG-471 |
| CAP-0032 | [privacy/provider/consent/spend] studio window, musician: present (part 2 of 2) | musician | studio window | privacy-provider-consent-spend | joint | 4 | MG-590, MG-696, MG-450, MG-588 |
| CAP-0033 | [privacy/provider/consent/spend] brief adherence report, operator: measure | operator | brief adherence report | privacy-provider-consent-spend | research | 1 | - |
| CAP-0034 | [privacy/provider/consent/spend] consent store and dialog, operator: guard | operator | consent store and dialog | privacy-provider-consent-spend | research | 1 | - |
| CAP-0035 | [privacy/provider/consent/spend] evaluation: harmony, operator: create | operator | evaluation: harmony | privacy-provider-consent-spend | research | 1 | - |
| CAP-0036 | [privacy/provider/consent/spend] experiment runner (mg_evidence), operator: create | operator | experiment runner (mg_evidence) | privacy-provider-consent-spend | research | 1 | MG-1140, MG-404 |
| CAP-0037 | [privacy/provider/consent/spend] experiment runner (mg_evidence), operator: interact | operator | experiment runner (mg_evidence) | privacy-provider-consent-spend | research | 1 | MG-341, MG-657, MG-1155, MG-1133, MG-101 |
| CAP-0038 | [privacy/provider/consent/spend] experiment runner (mg_evidence), operator: measure | operator | experiment runner (mg_evidence) | privacy-provider-consent-spend | research | 1 | MG-071, MG-180, MG-833, MG-588, MG-1133 |
| CAP-0039 | [privacy/provider/consent/spend] experiment runner (mg_evidence), operator: persist | operator | experiment runner (mg_evidence) | privacy-provider-consent-spend | research | 2 | MG-071, MG-180, MG-833, MG-588, MG-1133 |
| CAP-0040 | [privacy/provider/consent/spend] experiment runner (mg_evidence), operator: present | operator | experiment runner (mg_evidence) | privacy-provider-consent-spend | eng | 1 | MG-011 |
| CAP-0041 | [privacy/provider/consent/spend] performance bench, operator: guard | operator | performance bench | privacy-provider-consent-spend | eng | 1 | MG-551, MG-316 |
| CAP-0042 | [privacy/provider/consent/spend] privacy verification report (operator), operator: measure | operator | privacy verification report (operator) | privacy-provider-consent-spend | research | 1 | - |
| CAP-0043 | [privacy/provider/consent/spend] provider keys and connection, operator: create | operator | provider keys and connection | privacy-provider-consent-spend | research | 4 | MG-255 |
| CAP-0044 | [privacy/provider/consent/spend] provider keys and connection, operator: persist | operator | provider keys and connection | privacy-provider-consent-spend | research | 4 | MG-255 |
| CAP-0045 | [privacy/provider/consent/spend] provider request (send preview, payload, egress), operator: create | operator | provider request (send preview, payload, egress) | privacy-provider-consent-spend | joint | 2 | MG-490, MG-1179, MG-487 |
| CAP-0046 | [privacy/provider/consent/spend] provider request (send preview, payload, egress), operator: persist | operator | provider request (send preview, payload, egress) | privacy-provider-consent-spend | research | 4 | MG-490, MG-1179, MG-487 |
| CAP-0047 | [privacy/provider/consent/spend] song workspace, operator: create | operator | song workspace | privacy-provider-consent-spend | research | 1 | - |
| CAP-0048 | [privacy/provider/consent/spend] spend ledger, operator: create | operator | spend ledger | privacy-provider-consent-spend | research | 1 | MG-677 |
| CAP-0049 | [privacy/provider/consent/spend] spend ledger, operator: guard | operator | spend ledger | privacy-provider-consent-spend | research | 2 | - |
| CAP-0050 | [privacy/provider/consent/spend] spend ledger, operator: interact | operator | spend ledger | privacy-provider-consent-spend | research | 4 | - |
| CAP-0051 | [privacy/provider/consent/spend] spend ledger, operator: persist | operator | spend ledger | privacy-provider-consent-spend | research | 8 | - |
| CAP-0052 | [privacy/provider/consent/spend] spend ledger, operator: present | operator | spend ledger | privacy-provider-consent-spend | joint | 5 | MG-677 |
| CAP-0053 | [privacy/provider/consent/spend] user documentation, operator: guard | operator | user documentation | privacy-provider-consent-spend | eng | 1 | MG-637, MG-342, MG-609 |
| CAP-0054 | [privacy/provider/consent/spend] evaluation: metric catalog and calibration, researcher: guard | researcher | evaluation: metric catalog and calibration | privacy-provider-consent-spend | research | 1 | MG-402, MG-1076, MG-012, MG-818, MG-203 |
| CAP-0055 | [privacy/provider/consent/spend] experiment runner (mg_evidence), researcher: create | researcher | experiment runner (mg_evidence) | privacy-provider-consent-spend | research | 3 | MG-287, MG-646, MG-434, MG-295, MG-440 |
| CAP-0056 | [privacy/provider/consent/spend] provider keys and connection, researcher: create | researcher | provider keys and connection | privacy-provider-consent-spend | research | 2 | - |
| CAP-0057 | [privacy/provider/consent/spend] provider request (send preview, payload, egress), researcher: persist | researcher | provider request (send preview, payload, egress) | privacy-provider-consent-spend | research | 1 | - |
| CAP-0058 | [privacy/provider/consent/spend] provider request (send preview, payload, egress), researcher: present | researcher | provider request (send preview, payload, egress) | privacy-provider-consent-spend | eng | 1 | - |
| CAP-0059 | [privacy/provider/consent/spend] MGL plan and diagnostics, system: create | system | MGL plan and diagnostics | privacy-provider-consent-spend | research | 2 | - |
| CAP-0060 | [privacy/provider/consent/spend] MGL plan and diagnostics, system: guard | system | MGL plan and diagnostics | privacy-provider-consent-spend | research | 5 | - |
| CAP-0061 | [privacy/provider/consent/spend] audio render and preview, system: persist | system | audio render and preview | privacy-provider-consent-spend | eng | 1 | - |
| CAP-0062 | [privacy/provider/consent/spend] brief adherence report, system: measure | system | brief adherence report | privacy-provider-consent-spend | research | 1 | MG-488, MG-660, MG-1080 |
| CAP-0063 | [privacy/provider/consent/spend] critique report, system: persist | system | critique report | privacy-provider-consent-spend | eng | 1 | - |
| CAP-0064 | [privacy/provider/consent/spend] experiment runner (mg_evidence), system: guard | system | experiment runner (mg_evidence) | privacy-provider-consent-spend | research | 1 | - |
| CAP-0065 | [privacy/provider/consent/spend] experiment runner (mg_evidence), system: interact | system | experiment runner (mg_evidence) | privacy-provider-consent-spend | research | 2 | MG-462, MG-1155, MG-1128 |
| CAP-0066 | [privacy/provider/consent/spend] experiment runner (mg_evidence), system: measure | system | experiment runner (mg_evidence) | privacy-provider-consent-spend | research | 1 | MG-462, MG-1155, MG-1128 |
| CAP-0067 | [privacy/provider/consent/spend] experiment runner (mg_evidence), system: persist | system | experiment runner (mg_evidence) | privacy-provider-consent-spend | research | 6 | MG-1079 |
| CAP-0068 | [privacy/provider/consent/spend] experiment runner (mg_evidence), system: present | system | experiment runner (mg_evidence) | privacy-provider-consent-spend | research | 2 | MG-1109, MG-589, MG-956 |
| CAP-0069 | [privacy/provider/consent/spend] lab tool (studio lab), system: guard | system | lab tool (studio lab) | privacy-provider-consent-spend | research | 1 | - |
| CAP-0070 | [privacy/provider/consent/spend] performance bench, system: interact | system | performance bench | privacy-provider-consent-spend | research | 1 | MG-484, MG-590 |
| CAP-0071 | [privacy/provider/consent/spend] performance bench, system: persist | system | performance bench | privacy-provider-consent-spend | research | 1 | MG-106 |
| CAP-0072 | [privacy/provider/consent/spend] piano roll, system: guard | system | piano roll | privacy-provider-consent-spend | research | 1 | - |
| CAP-0073 | [privacy/provider/consent/spend] provider keys and connection, system: create | system | provider keys and connection | privacy-provider-consent-spend | research | 1 | MG-106, MG-590 |
| CAP-0074 | [privacy/provider/consent/spend] provider keys and connection, system: guard | system | provider keys and connection | privacy-provider-consent-spend | research | 2 | - |
| CAP-0075 | [privacy/provider/consent/spend] provider keys and connection, system: measure | system | provider keys and connection | privacy-provider-consent-spend | research | 3 | - |
| CAP-0076 | [privacy/provider/consent/spend] provider keys and connection, system: present | system | provider keys and connection | privacy-provider-consent-spend | eng | 2 | - |
| CAP-0077 | [privacy/provider/consent/spend] provider request (send preview, payload, egress), system: create | system | provider request (send preview, payload, egress) | privacy-provider-consent-spend | research | 2 | - |
| CAP-0078 | [privacy/provider/consent/spend] provider request (send preview, payload, egress), system: guard | system | provider request (send preview, payload, egress) | privacy-provider-consent-spend | joint | 6 | MG-139, MG-660, MG-341 |
| CAP-0079 | [privacy/provider/consent/spend] provider request (send preview, payload, egress), system: interact | system | provider request (send preview, payload, egress) | privacy-provider-consent-spend | joint | 3 | - |
| CAP-0080 | [privacy/provider/consent/spend] provider request (send preview, payload, egress), system: measure | system | provider request (send preview, payload, egress) | privacy-provider-consent-spend | research | 3 | MG-139, MG-660, MG-341 |
| CAP-0081 | [privacy/provider/consent/spend] provider request (send preview, payload, egress), system: persist | system | provider request (send preview, payload, egress) | privacy-provider-consent-spend | joint | 5 | - |
| CAP-0082 | [privacy/provider/consent/spend] provider request (send preview, payload, egress), system: present | system | provider request (send preview, payload, egress) | privacy-provider-consent-spend | research | 1 | MG-139, MG-660, MG-341 |
| CAP-0083 | [privacy/provider/consent/spend] role orchestration, system: create | system | role orchestration | privacy-provider-consent-spend | research | 1 | MG-106 |
| CAP-0084 | [privacy/provider/consent/spend] role orchestration, system: guard | system | role orchestration | privacy-provider-consent-spend | research | 1 | - |
| CAP-0085 | [privacy/provider/consent/spend] role orchestration, system: present | system | role orchestration | privacy-provider-consent-spend | research | 1 | - |
| CAP-0086 | [privacy/provider/consent/spend] song workspace, system: measure | system | song workspace | privacy-provider-consent-spend | eng | 1 | MG-106 |
| CAP-0087 | [privacy/provider/consent/spend] song workspace, system: persist | system | song workspace | privacy-provider-consent-spend | research | 1 | - |
| CAP-0088 | [privacy/provider/consent/spend] spend ledger, system: create | system | spend ledger | privacy-provider-consent-spend | research | 3 | - |
| CAP-0089 | [privacy/provider/consent/spend] spend ledger, system: guard | system | spend ledger | privacy-provider-consent-spend | research | 3 | - |
| CAP-0090 | [privacy/provider/consent/spend] spend ledger, system: measure | system | spend ledger | privacy-provider-consent-spend | research | 1 | - |
| CAP-0091 | [privacy/provider/consent/spend] spend ledger, system: persist | system | spend ledger | privacy-provider-consent-spend | eng | 1 | - |
| CAP-0092 | [privacy/provider/consent/spend] spend ledger, system: present | system | spend ledger | privacy-provider-consent-spend | research | 2 | - |
| CAP-0093 | [privacy/provider/consent/spend] studio song CLI, system: present | system | studio song CLI | privacy-provider-consent-spend | research | 1 | MG-462, MG-1155, MG-1128 |
| CAP-0094 | [privacy/provider/consent/spend] studio window, system: interact | system | studio window | privacy-provider-consent-spend | research | 2 | - |
| CAP-0095 | A/B player, musician: create | musician | A/B player | product | eng | 1 | MG-1140, MG-092 |
| CAP-0096 | A/B player, musician: interact | musician | A/B player | product | eng | 3 | MG-1140, MG-1045, MG-269, MG-284, MG-526 |
| CAP-0097 | A/B player, musician: measure | musician | A/B player | product | eng | 3 | MG-1072, MG-1060, MG-1088, MG-207, MG-220 |
| CAP-0098 | A/B player, musician: persist | musician | A/B player | product | eng | 1 | MG-1072, MG-1060, MG-1088, MG-207, MG-220 |
| CAP-0099 | A/B player, musician: present | musician | A/B player | product | eng | 2 | MG-749, MG-284, MG-629, MG-640, MG-625 |
| CAP-0100 | DAW checklist, musician: guard | musician | DAW checklist | product | research | 1 | MG-104, MG-295, MG-1090, MG-1156, MG-142 |
| CAP-0101 | DAW checklist, musician: present | musician | DAW checklist | product | research | 1 | MG-104, MG-295, MG-1090, MG-1156, MG-142 |
| CAP-0102 | DAW round trip, musician: create | musician | DAW round trip | product | research | 3 | MG-1038, MG-665, MG-1158, MG-129, MG-498 |
| CAP-0103 | MGL expression controls, musician: create | musician | MGL expression controls | product | research | 1 | MG-881, MG-396, MG-665, MG-806, MG-735 |
| CAP-0104 | MGL migration, musician: persist | musician | MGL migration | product | joint | 1 | MG-835, MG-548, MG-386, MG-379 |
| CAP-0105 | MGL plan and diagnostics, musician: create (part 1 of 2) | musician | MGL plan and diagnostics | product | joint | 5 | MG-361, MG-265 |
| CAP-0106 | MGL plan and diagnostics, musician: create (part 2 of 2) | musician | MGL plan and diagnostics | product | research | 6 | MG-361, MG-265 |
| CAP-0107 | MGL plan and diagnostics, musician: guard | musician | MGL plan and diagnostics | product | joint | 7 | MG-162, MG-811, MG-286, MG-148 |
| CAP-0108 | MGL plan and diagnostics, musician: interact | musician | MGL plan and diagnostics | product | joint | 3 | MG-361, MG-265 |
| CAP-0109 | MGL plan and diagnostics, musician: measure | musician | MGL plan and diagnostics | product | joint | 7 | MG-211, MG-559, MG-027, MG-084, MG-716 |
| CAP-0110 | MGL plan and diagnostics, musician: persist | musician | MGL plan and diagnostics | product | joint | 5 | MG-503, MG-039, MG-042, MG-227, MG-080 |
| CAP-0111 | MGL plan and diagnostics, musician: present (part 1 of 2) | musician | MGL plan and diagnostics | product | joint | 7 | MG-253, MG-394, MG-224, MG-735, MG-249 |
| CAP-0112 | MGL plan and diagnostics, musician: present (part 2 of 2) | musician | MGL plan and diagnostics | product | joint | 8 | MG-1054, MG-799, MG-806, MG-513, MG-328 |
| CAP-0113 | album, musician: create | musician | album | product | joint | 8 | MG-695, MG-768, MG-049, MG-703, MG-792 |
| CAP-0114 | album, musician: guard | musician | album | product | research | 1 | MG-695, MG-768, MG-049, MG-703, MG-792 |
| CAP-0115 | album, musician: interact | musician | album | product | joint | 4 | MG-759, MG-756, MG-785, MG-807, MG-760 |
| CAP-0116 | album, musician: measure | musician | album | product | joint | 5 | MG-063, MG-106, MG-712, MG-759, MG-768 |
| CAP-0117 | album, musician: present (part 1 of 2) | musician | album | product | joint | 7 | MG-987, MG-1061, MG-1059, MG-365, MG-673 |
| CAP-0118 | album, musician: present (part 2 of 2) | musician | album | product | eng | 4 | MG-759, MG-756, MG-785, MG-807, MG-760 |
| CAP-0119 | audio render and preview, musician: create | musician | audio render and preview | product | joint | 5 | MG-537, MG-353, MG-347 |
| CAP-0120 | audio render and preview, musician: interact (part 1 of 2) | musician | audio render and preview | product | joint | 5 | MG-537, MG-353, MG-347 |
| CAP-0121 | audio render and preview, musician: interact (part 2 of 2) | musician | audio render and preview | product | joint | 6 | MG-269, MG-526 |
| CAP-0122 | audio render and preview, musician: measure | musician | audio render and preview | product | joint | 4 | MG-526, MG-099, MG-429, MG-296, MG-502 |
| CAP-0123 | audio render and preview, musician: persist | musician | audio render and preview | product | eng | 3 | MG-537, MG-353, MG-347 |
| CAP-0124 | audio render and preview, musician: present | musician | audio render and preview | product | eng | 8 | MG-537, MG-353, MG-347 |
| CAP-0125 | auto refine loop, musician: measure | musician | auto refine loop | product | eng | 1 | MG-245, MG-441, MG-646, MG-623, MG-673 |
| CAP-0126 | auto refine loop, musician: present | musician | auto refine loop | product | research | 1 | MG-245, MG-441, MG-646, MG-623, MG-673 |
| CAP-0127 | brief adherence report, musician: create | musician | brief adherence report | product | research | 2 | MG-211, MG-559, MG-027, MG-084, MG-716 |
| CAP-0128 | brief adherence report, musician: interact | musician | brief adherence report | product | eng | 1 | MG-817, MG-674, MG-084, MG-064, MG-885 |
| CAP-0129 | brief adherence report, musician: persist | musician | brief adherence report | product | research | 1 | MG-817, MG-674, MG-084, MG-064, MG-885 |
| CAP-0130 | brief adherence report, musician: present | musician | brief adherence report | product | joint | 8 | MG-211, MG-559, MG-027, MG-084, MG-716 |
| CAP-0131 | build, gate and release, musician: create | musician | build, gate and release | product | research | 3 | - |
| CAP-0132 | build, gate and release, musician: measure | musician | build, gate and release | product | research | 1 | MG-1149, MG-509, MG-234, MG-159, MG-815 |
| CAP-0133 | candidate chooser, musician: create | musician | candidate chooser | product | joint | 8 | MG-367, MG-496, MG-1101, MG-599 |
| CAP-0134 | candidate chooser, musician: guard | musician | candidate chooser | product | eng | 1 | MG-506, MG-1090, MG-1069 |
| CAP-0135 | candidate chooser, musician: interact | musician | candidate chooser | product | eng | 4 | MG-440, MG-500, MG-114, MG-1073, MG-093 |
| CAP-0136 | candidate chooser, musician: persist | musician | candidate chooser | product | eng | 5 | MG-503, MG-039, MG-042, MG-227, MG-080 |
| CAP-0137 | candidate chooser, musician: present | musician | candidate chooser | product | eng | 5 | MG-088, MG-474, MG-646, MG-746, MG-274 |
| CAP-0138 | critique report, musician: create | musician | critique report | product | joint | 2 | MG-723, MG-725, MG-742, MG-444, MG-216 |
| CAP-0139 | critique report, musician: interact | musician | critique report | product | eng | 2 | MG-723, MG-457, MG-744, MG-067, MG-219 |
| CAP-0140 | critique report, musician: measure | musician | critique report | product | eng | 1 | MG-070, MG-203, MG-761, MG-1134, MG-260 |
| CAP-0141 | critique report, musician: present | musician | critique report | product | eng | 5 | MG-723, MG-725, MG-742, MG-444, MG-216 |
| CAP-0142 | evaluation: form and tension, musician: create | musician | evaluation: form and tension | product | research | 3 | MG-047, MG-064, MG-213, MG-263, MG-733 |
| CAP-0143 | evaluation: form and tension, musician: interact | musician | evaluation: form and tension | product | research | 1 | MG-746, MG-266, MG-152, MG-396, MG-716 |
| CAP-0144 | evaluation: form and tension, musician: measure | musician | evaluation: form and tension | product | eng | 1 | MG-889, MG-798, MG-255, MG-307, MG-267 |
| CAP-0145 | evaluation: form and tension, musician: present | musician | evaluation: form and tension | product | eng | 5 | MG-894, MG-653, MG-680, MG-768, MG-746 |
| CAP-0146 | evaluation: harmony, musician: create | musician | evaluation: harmony | product | research | 1 | MG-065, MG-635, MG-757, MG-1049, MG-078 |
| CAP-0147 | evaluation: harmony, musician: interact | musician | evaluation: harmony | product | joint | 2 | MG-1054, MG-260, MG-188, MG-111, MG-439 |
| CAP-0148 | evaluation: harmony, musician: measure | musician | evaluation: harmony | product | eng | 1 | MG-1054, MG-260, MG-188, MG-111, MG-439 |
| CAP-0149 | evaluation: harmony, musician: present | musician | evaluation: harmony | product | eng | 5 | MG-620, MG-742, MG-208, MG-437, MG-260 |
| CAP-0150 | evaluation: melody and motif, musician: create | musician | evaluation: melody and motif | product | joint | 8 | MG-499, MG-210, MG-028, MG-076 |
| CAP-0151 | evaluation: melody and motif, musician: interact | musician | evaluation: melody and motif | product | research | 5 | MG-030, MG-498, MG-1062, MG-630, MG-1057 |
| CAP-0152 | evaluation: melody and motif, musician: measure | musician | evaluation: melody and motif | product | eng | 1 | MG-213, MG-818, MG-028, MG-307, MG-037 |
| CAP-0153 | evaluation: melody and motif, musician: persist | musician | evaluation: melody and motif | product | research | 3 | MG-272, MG-324, MG-092, MG-205 |
| CAP-0154 | evaluation: melody and motif, musician: present | musician | evaluation: melody and motif | product | eng | 7 | MG-646, MG-733, MG-073, MG-049, MG-440 |
| CAP-0155 | evaluation: metric catalog and calibration, musician: create | musician | evaluation: metric catalog and calibration | product | joint | 4 | MG-646, MG-287, MG-462, MG-666, MG-634 |
| CAP-0156 | evaluation: metric catalog and calibration, musician: guard | musician | evaluation: metric catalog and calibration | product | research | 1 | MG-213, MG-818, MG-028, MG-307, MG-037 |
| CAP-0157 | evaluation: metric catalog and calibration, musician: interact | musician | evaluation: metric catalog and calibration | product | eng | 2 | MG-213, MG-818, MG-028, MG-307, MG-037 |
| CAP-0158 | evaluation: metric catalog and calibration, musician: measure | musician | evaluation: metric catalog and calibration | product | research | 3 | MG-1063 |
| CAP-0159 | evaluation: metric catalog and calibration, musician: present (part 1 of 2) | musician | evaluation: metric catalog and calibration | product | eng | 6 | MG-646, MG-287, MG-462, MG-666, MG-634 |
| CAP-0160 | evaluation: metric catalog and calibration, musician: present (part 2 of 2) | musician | evaluation: metric catalog and calibration | product | eng | 5 | MG-272, MG-1061, MG-017, MG-753 |
| CAP-0161 | evaluation: rhythm, musician: create | musician | evaluation: rhythm | product | joint | 3 | MG-220, MG-217, MG-834, MG-830, MG-815 |
| CAP-0162 | evaluation: rhythm, musician: interact | musician | evaluation: rhythm | product | joint | 4 | MG-785, MG-746, MG-190 |
| CAP-0163 | evaluation: rhythm, musician: measure | musician | evaluation: rhythm | product | joint | 6 | MG-876, MG-629, MG-426, MG-233 |
| CAP-0164 | evaluation: rhythm, musician: persist | musician | evaluation: rhythm | product | eng | 1 | MG-876, MG-629, MG-426, MG-233 |
| CAP-0165 | evaluation: rhythm, musician: present | musician | evaluation: rhythm | product | eng | 1 | MG-080 |
| CAP-0166 | evaluation: voice leading, musician: present | musician | evaluation: voice leading | product | eng | 1 | MG-753, MG-1049, MG-661, MG-480, MG-261 |
| CAP-0167 | evidence checks (mg_evidence), musician: guard | musician | evidence checks (mg_evidence) | product | research | 1 | - |
| CAP-0168 | experiment runner (mg_evidence), musician: create | musician | experiment runner (mg_evidence) | product | research | 2 | MG-523, MG-098, MG-294, MG-128, MG-295 |
| CAP-0169 | experiment runner (mg_evidence), musician: measure | musician | experiment runner (mg_evidence) | product | eng | 3 | MG-756, MG-905, MG-714, MG-721, MG-455 |
| CAP-0170 | experiment runner (mg_evidence), musician: persist | musician | experiment runner (mg_evidence) | product | joint | 2 | MG-523, MG-098, MG-294, MG-128, MG-295 |
| CAP-0171 | experiment runner (mg_evidence), musician: present | musician | experiment runner (mg_evidence) | product | joint | 4 | MG-733, MG-774, MG-599, MG-1136, MG-258 |
| CAP-0172 | exported MIDI or package, musician: create (part 1 of 2) | musician | exported MIDI or package | product | joint | 5 | MG-766 |
| CAP-0173 | exported MIDI or package, musician: create (part 2 of 2) | musician | exported MIDI or package | product | joint | 8 | MG-648, MG-620, MG-103, MG-1041, MG-351 |
| CAP-0174 | exported MIDI or package, musician: guard | musician | exported MIDI or package | product | joint | 3 | MG-637, MG-691, MG-648 |
| CAP-0175 | exported MIDI or package, musician: interact | musician | exported MIDI or package | product | joint | 5 | MG-766 |
| CAP-0176 | exported MIDI or package, musician: measure | musician | exported MIDI or package | product | eng | 3 | MG-102, MG-101, MG-670 |
| CAP-0177 | exported MIDI or package, musician: persist | musician | exported MIDI or package | product | joint | 7 | MG-766 |
| CAP-0178 | exported MIDI or package, musician: present (part 1 of 2) | musician | exported MIDI or package | product | joint | 7 | MG-637, MG-691, MG-648 |
| CAP-0179 | exported MIDI or package, musician: present (part 2 of 2) | musician | exported MIDI or package | product | joint | 4 | MG-447, MG-014, MG-637 |
| CAP-0180 | generation engines, musician: create (part 1 of 2) | musician | generation engines | product | joint | 8 | MG-634, MG-033, MG-283 |
| CAP-0181 | generation engines, musician: create (part 2 of 2) | musician | generation engines | product | joint | 4 | MG-819, MG-1111, MG-648, MG-716, MG-003 |
| CAP-0182 | generation engines, musician: guard | musician | generation engines | product | joint | 2 | MG-785, MG-746, MG-190 |
| CAP-0183 | generation engines, musician: present | musician | generation engines | product | joint | 6 | MG-819, MG-1111, MG-648, MG-716, MG-003 |
| CAP-0184 | lab tool (studio lab), musician: create | musician | lab tool (studio lab) | product | research | 3 | MG-506, MG-687, MG-093, MG-1045, MG-089 |
| CAP-0185 | lab tool (studio lab), musician: interact | musician | lab tool (studio lab) | product | joint | 3 | MG-506, MG-687, MG-093, MG-1045, MG-089 |
| CAP-0186 | lab tool (studio lab), musician: persist | musician | lab tool (studio lab) | product | research | 2 | MG-506, MG-687, MG-093, MG-1045, MG-089 |
| CAP-0187 | lab tool (studio lab), musician: present | musician | lab tool (studio lab) | product | joint | 5 | MG-440, MG-500, MG-114, MG-1073, MG-093 |
| CAP-0188 | originality screen, musician: measure | musician | originality screen | product | eng | 2 | MG-1128, MG-792, MG-307, MG-522, MG-114 |
| CAP-0189 | originality screen, musician: present | musician | originality screen | product | eng | 6 | MG-1128, MG-792, MG-307, MG-522, MG-114 |
| CAP-0190 | performance bench, musician: create | musician | performance bench | product | research | 1 | MG-031, MG-084, MG-029 |
| CAP-0191 | performance bench, musician: interact | musician | performance bench | product | research | 1 | MG-1054, MG-260, MG-188, MG-111, MG-439 |
| CAP-0192 | piano roll, musician: create (part 1 of 3) | musician | piano roll | product | joint | 7 | MG-420, MG-1160, MG-431, MG-083 |
| CAP-0193 | piano roll, musician: create (part 2 of 3) | musician | piano roll | product | joint | 8 | MG-408 |
| CAP-0194 | piano roll, musician: create (part 3 of 3) | musician | piano roll | product | joint | 6 | - |
| CAP-0195 | piano roll, musician: guard | musician | piano roll | product | eng | 7 | MG-412 |
| CAP-0196 | piano roll, musician: interact (part 1 of 4) | musician | piano roll | product | eng | 5 | MG-420, MG-1160, MG-431, MG-083 |
| CAP-0197 | piano roll, musician: interact (part 2 of 4) | musician | piano roll | product | eng | 6 | MG-1076, MG-536, MG-411, MG-413 |
| CAP-0198 | piano roll, musician: interact (part 3 of 4) | musician | piano roll | product | eng | 5 | MG-423 |
| CAP-0199 | piano roll, musician: interact (part 4 of 4) | musician | piano roll | product | joint | 8 | MG-534, MG-527 |
| CAP-0200 | piano roll, musician: measure | musician | piano roll | product | joint | 3 | MG-158, MG-1054, MG-665, MG-013, MG-101 |
| CAP-0201 | piano roll, musician: persist (part 1 of 4) | musician | piano roll | product | eng | 7 | MG-756, MG-905, MG-714, MG-721, MG-455 |
| CAP-0202 | piano roll, musician: persist (part 2 of 4) | musician | piano roll | product | eng | 8 | MG-011, MG-1024, MG-521, MG-532 |
| CAP-0203 | piano roll, musician: persist (part 3 of 4) | musician | piano roll | product | eng | 7 | MG-554 |
| CAP-0204 | piano roll, musician: persist (part 4 of 4) | musician | piano roll | product | eng | 6 | - |
| CAP-0205 | piano roll, musician: present (part 1 of 2) | musician | piano roll | product | eng | 7 | MG-412 |
| CAP-0206 | piano roll, musician: present (part 2 of 2) | musician | piano roll | product | eng | 7 | MG-532, MG-533, MG-436 |
| CAP-0207 | proposal review, musician: create | musician | proposal review | product | eng | 1 | MG-402, MG-1102, MG-471 |
| CAP-0208 | proposal review, musician: guard | musician | proposal review | product | eng | 5 | MG-444, MG-1059, MG-452, MG-471 |
| CAP-0209 | proposal review, musician: interact | musician | proposal review | product | joint | 5 | MG-444, MG-1059, MG-452, MG-471 |
| CAP-0210 | proposal review, musician: measure | musician | proposal review | product | eng | 1 | MG-367, MG-496, MG-1101, MG-599 |
| CAP-0211 | proposal review, musician: persist | musician | proposal review | product | eng | 2 | MG-785, MG-746, MG-190 |
| CAP-0212 | proposal review, musician: present (part 1 of 2) | musician | proposal review | product | joint | 5 | MG-785, MG-746, MG-190 |
| CAP-0213 | proposal review, musician: present (part 2 of 2) | musician | proposal review | product | eng | 6 | MG-386, MG-703, MG-687, MG-378, MG-468 |
| CAP-0214 | role orchestration, musician: create | musician | role orchestration | product | research | 2 | MG-477, MG-388, MG-654, MG-441, MG-480 |
| CAP-0215 | role orchestration, musician: guard | musician | role orchestration | product | eng | 2 | MG-477, MG-388, MG-654, MG-441, MG-480 |
| CAP-0216 | role orchestration, musician: interact | musician | role orchestration | product | eng | 1 | MG-116, MG-341, MG-1010, MG-203, MG-469 |
| CAP-0217 | role orchestration, musician: persist | musician | role orchestration | product | research | 1 | MG-477, MG-388, MG-654, MG-441, MG-480 |
| CAP-0218 | role orchestration, musician: present (part 1 of 2) | musician | role orchestration | product | joint | 5 | MG-477, MG-388, MG-654, MG-441, MG-480 |
| CAP-0219 | role orchestration, musician: present (part 2 of 2) | musician | role orchestration | product | joint | 4 | MG-646 |
| CAP-0220 | song import, musician: create | musician | song import | product | joint | 8 | MG-1107, MG-1102, MG-617, MG-876, MG-879 |
| CAP-0221 | song import, musician: interact | musician | song import | product | research | 1 | MG-333, MG-248, MG-014, MG-1037 |
| CAP-0222 | song import, musician: present | musician | song import | product | eng | 8 | MG-1107, MG-1102, MG-617, MG-876, MG-879 |
| CAP-0223 | song workspace, musician: create (part 1 of 2) | musician | song workspace | product | joint | 7 | MG-256, MG-795, MG-390 |
| CAP-0224 | song workspace, musician: create (part 2 of 2) | musician | song workspace | product | joint | 6 | MG-348, MG-049, MG-266, MG-825 |
| CAP-0225 | song workspace, musician: guard | musician | song workspace | product | joint | 6 | MG-507, MG-691, MG-105, MG-1090, MG-648 |
| CAP-0226 | song workspace, musician: interact | musician | song workspace | product | joint | 5 | MG-036, MG-365, MG-744 |
| CAP-0227 | song workspace, musician: measure | musician | song workspace | product | eng | 4 | MG-507, MG-691, MG-105, MG-1090, MG-648 |
| CAP-0228 | song workspace, musician: persist (part 1 of 2) | musician | song workspace | product | joint | 7 | MG-256, MG-795, MG-390 |
| CAP-0229 | song workspace, musician: persist (part 2 of 2) | musician | song workspace | product | joint | 6 | MG-199, MG-340, MG-1145, MG-097, MG-280 |
| CAP-0230 | song workspace, musician: present (part 1 of 2) | musician | song workspace | product | joint | 5 | MG-102, MG-219, MG-326, MG-518, MG-191 |
| CAP-0231 | song workspace, musician: present (part 2 of 2) | musician | song workspace | product | joint | 5 | MG-346, MG-330, MG-341 |
| CAP-0232 | studio song CLI, musician: create | musician | studio song CLI | product | research | 5 | MG-890, MG-654, MG-035, MG-228, MG-209 |
| CAP-0233 | studio song CLI, musician: guard | musician | studio song CLI | product | eng | 1 | MG-047, MG-064, MG-213, MG-263, MG-733 |
| CAP-0234 | studio song CLI, musician: measure | musician | studio song CLI | product | eng | 5 | MG-047, MG-064, MG-213, MG-263, MG-733 |
| CAP-0235 | studio song CLI, musician: present (part 1 of 2) | musician | studio song CLI | product | joint | 5 | MG-661, MG-613, MG-268, MG-154, MG-262 |
| CAP-0236 | studio song CLI, musician: present (part 2 of 2) | musician | studio song CLI | product | eng | 5 | MG-807, MG-259, MG-190, MG-382, MG-568 |
| CAP-0237 | studio window, musician: create (part 1 of 2) | musician | studio window | product | joint | 8 | MG-213, MG-818, MG-028, MG-307, MG-037 |
| CAP-0238 | studio window, musician: create (part 2 of 2) | musician | studio window | product | joint | 8 | MG-503, MG-039, MG-042, MG-227, MG-080 |
| CAP-0239 | studio window, musician: guard | musician | studio window | product | joint | 4 | MG-595 |
| CAP-0240 | studio window, musician: interact (part 1 of 3) | musician | studio window | product | eng | 5 | MG-595 |
| CAP-0241 | studio window, musician: interact (part 2 of 3) | musician | studio window | product | eng | 6 | MG-1168, MG-424, MG-350, MG-548 |
| CAP-0242 | studio window, musician: interact (part 3 of 3) | musician | studio window | product | joint | 6 | MG-322, MG-470, MG-540 |
| CAP-0243 | studio window, musician: measure | musician | studio window | product | joint | 7 | MG-371, MG-531, MG-596, MG-552, MG-110 |
| CAP-0244 | studio window, musician: persist (part 1 of 3) | musician | studio window | product | joint | 7 | MG-036, MG-365, MG-744 |
| CAP-0245 | studio window, musician: persist (part 2 of 3) | musician | studio window | product | eng | 5 | MG-465, MG-537, MG-302, MG-437, MG-354 |
| CAP-0246 | studio window, musician: persist (part 3 of 3) | musician | studio window | product | eng | 5 | MG-322, MG-470, MG-540 |
| CAP-0247 | studio window, musician: present (part 1 of 4) | musician | studio window | product | joint | 7 | MG-595 |
| CAP-0248 | studio window, musician: present (part 2 of 4) | musician | studio window | product | joint | 7 | MG-369, MG-291, MG-079, MG-017, MG-503 |
| CAP-0249 | studio window, musician: present (part 3 of 4) | musician | studio window | product | eng | 8 | MG-513, MG-550, MG-284 |
| CAP-0250 | studio window, musician: present (part 4 of 4) | musician | studio window | product | eng | 8 | MG-537, MG-371, MG-534, MG-465 |
| CAP-0251 | user documentation, musician: create | musician | user documentation | product | research | 1 | MG-574, MG-605, MG-584 |
| CAP-0252 | user documentation, musician: guard | musician | user documentation | product | research | 2 | MG-574, MG-605, MG-584 |
| CAP-0253 | user documentation, musician: present | musician | user documentation | product | joint | 2 | MG-574, MG-605, MG-584 |
| CAP-0254 | MCP and role tools, operator: create | operator | MCP and role tools | product | joint | 2 | MG-331 |
| CAP-0255 | MCP and role tools, operator: guard | operator | MCP and role tools | product | eng | 3 | - |
| CAP-0256 | MCP and role tools, operator: interact | operator | MCP and role tools | product | eng | 1 | MG-331 |
| CAP-0257 | MCP and role tools, operator: persist | operator | MCP and role tools | product | research | 1 | MG-331 |
| CAP-0258 | MCP and role tools, operator: present | operator | MCP and role tools | product | eng | 4 | MG-331 |
| CAP-0259 | MGL plan and diagnostics, operator: create | operator | MGL plan and diagnostics | product | joint | 3 | - |
| CAP-0260 | MGL plan and diagnostics, operator: guard | operator | MGL plan and diagnostics | product | eng | 3 | MG-545, MG-548 |
| CAP-0261 | MGL plan and diagnostics, operator: interact | operator | MGL plan and diagnostics | product | joint | 4 | MG-831, MG-889, MG-874, MG-725, MG-735 |
| CAP-0262 | MGL plan and diagnostics, operator: measure | operator | MGL plan and diagnostics | product | eng | 2 | MG-831, MG-889, MG-874, MG-725, MG-735 |
| CAP-0263 | MGL plan and diagnostics, operator: persist | operator | MGL plan and diagnostics | product | research | 3 | MG-831, MG-889, MG-874, MG-725, MG-735 |
| CAP-0264 | MGL plan and diagnostics, operator: present | operator | MGL plan and diagnostics | product | eng | 4 | MG-201, MG-881 |
| CAP-0265 | album, operator: create | operator | album | product | research | 1 | MG-1111, MG-1138 |
| CAP-0266 | audio render and preview, operator: create | operator | audio render and preview | product | research | 1 | MG-294, MG-879 |
| CAP-0267 | audio render and preview, operator: guard | operator | audio render and preview | product | eng | 2 | - |
| CAP-0268 | brief adherence report, operator: create | operator | brief adherence report | product | research | 1 | - |
| CAP-0269 | brief adherence report, operator: guard | operator | brief adherence report | product | research | 1 | - |
| CAP-0270 | build, gate and release, operator: create | operator | build, gate and release | product | joint | 8 | - |
| CAP-0271 | build, gate and release, operator: guard | operator | build, gate and release | product | joint | 6 | MG-1097, MG-1113, MG-429, MG-1052, MG-096 |
| CAP-0272 | build, gate and release, operator: interact | operator | build, gate and release | product | joint | 4 | MG-1097, MG-1113, MG-429, MG-1052, MG-096 |
| CAP-0273 | build, gate and release, operator: measure | operator | build, gate and release | product | eng | 2 | MG-1012, MG-772, MG-180, MG-752, MG-322 |
| CAP-0274 | build, gate and release, operator: persist | operator | build, gate and release | product | research | 5 | MG-1097, MG-1113, MG-429, MG-1052, MG-096 |
| CAP-0275 | build, gate and release, operator: present | operator | build, gate and release | product | joint | 2 | MG-123 |
| CAP-0276 | candidate chooser, operator: create | operator | candidate chooser | product | research | 1 | - |
| CAP-0277 | candidate chooser, operator: guard | operator | candidate chooser | product | research | 1 | - |
| CAP-0278 | evaluation: form and tension, operator: create | operator | evaluation: form and tension | product | research | 1 | - |
| CAP-0279 | evaluation: metric catalog and calibration, operator: create | operator | evaluation: metric catalog and calibration | product | research | 1 | MG-1155, MG-798, MG-124 |
| CAP-0280 | evaluation: metric catalog and calibration, operator: guard | operator | evaluation: metric catalog and calibration | product | research | 1 | MG-1155, MG-798, MG-124 |
| CAP-0281 | evaluation: metric catalog and calibration, operator: interact | operator | evaluation: metric catalog and calibration | product | research | 1 | MG-1155, MG-798, MG-124 |
| CAP-0282 | evaluation: metric catalog and calibration, operator: measure | operator | evaluation: metric catalog and calibration | product | research | 1 | MG-1155, MG-798, MG-124 |
| CAP-0283 | evaluation: metric catalog and calibration, operator: persist | operator | evaluation: metric catalog and calibration | product | eng | 1 | MG-1155, MG-798, MG-124 |
| CAP-0284 | evaluation: metric catalog and calibration, operator: present | operator | evaluation: metric catalog and calibration | product | joint | 2 | MG-1155, MG-798, MG-124 |
| CAP-0285 | evidence checks (mg_evidence), operator: create | operator | evidence checks (mg_evidence) | product | research | 2 | MG-199, MG-340, MG-791 |
| CAP-0286 | evidence checks (mg_evidence), operator: guard | operator | evidence checks (mg_evidence) | product | research | 3 | MG-199, MG-340, MG-791 |
| CAP-0287 | evidence checks (mg_evidence), operator: measure | operator | evidence checks (mg_evidence) | product | research | 2 | MG-737, MG-888, MG-534, MG-1147, MG-1134 |
| CAP-0288 | evidence checks (mg_evidence), operator: persist | operator | evidence checks (mg_evidence) | product | research | 1 | MG-1155, MG-588, MG-341, MG-698, MG-103 |
| CAP-0289 | evidence checks (mg_evidence), operator: present | operator | evidence checks (mg_evidence) | product | eng | 1 | MG-1141 |
| CAP-0290 | experiment runner (mg_evidence), operator: create | operator | experiment runner (mg_evidence) | product | research | 5 | - |
| CAP-0291 | experiment runner (mg_evidence), operator: guard (part 1 of 2) | operator | experiment runner (mg_evidence) | product | joint | 7 | MG-199, MG-340, MG-791 |
| CAP-0292 | experiment runner (mg_evidence), operator: guard (part 2 of 2) | operator | experiment runner (mg_evidence) | product | joint | 5 | MG-737, MG-888, MG-534, MG-1147, MG-1134 |
| CAP-0293 | experiment runner (mg_evidence), operator: interact | operator | experiment runner (mg_evidence) | product | joint | 6 | MG-1012, MG-772, MG-180, MG-752, MG-322 |
| CAP-0294 | experiment runner (mg_evidence), operator: measure | operator | experiment runner (mg_evidence) | product | joint | 4 | MG-199, MG-340, MG-791 |
| CAP-0295 | experiment runner (mg_evidence), operator: persist (part 1 of 3) | operator | experiment runner (mg_evidence) | product | research | 5 | MG-494, MG-1134, MG-782 |
| CAP-0296 | experiment runner (mg_evidence), operator: persist (part 2 of 3) | operator | experiment runner (mg_evidence) | product | joint | 8 | MG-1155, MG-588, MG-341, MG-698, MG-103 |
| CAP-0297 | experiment runner (mg_evidence), operator: persist (part 3 of 3) | operator | experiment runner (mg_evidence) | product | joint | 7 | MG-549 |
| CAP-0298 | experiment runner (mg_evidence), operator: present | operator | experiment runner (mg_evidence) | product | joint | 5 | MG-1141 |
| CAP-0299 | exported MIDI or package, operator: create | operator | exported MIDI or package | product | joint | 4 | MG-498 |
| CAP-0300 | exported MIDI or package, operator: guard | operator | exported MIDI or package | product | eng | 1 | MG-498 |
| CAP-0301 | exported MIDI or package, operator: measure | operator | exported MIDI or package | product | eng | 3 | MG-498 |
| CAP-0302 | generation engines, operator: persist | operator | generation engines | product | research | 1 | - |
| CAP-0303 | lab tool (studio lab), operator: create | operator | lab tool (studio lab) | product | joint | 2 | MG-288, MG-1129 |
| CAP-0304 | lab tool (studio lab), operator: guard | operator | lab tool (studio lab) | product | research | 3 | MG-698 |
| CAP-0305 | lab tool (studio lab), operator: persist | operator | lab tool (studio lab) | product | joint | 8 | MG-698 |
| CAP-0306 | lab tool (studio lab), operator: present | operator | lab tool (studio lab) | product | joint | 2 | MG-035 |
| CAP-0307 | ledger tool (mg_ledger), operator: create | operator | ledger tool (mg_ledger) | product | research | 1 | - |
| CAP-0308 | ledger tool (mg_ledger), operator: guard | operator | ledger tool (mg_ledger) | product | joint | 2 | - |
| CAP-0309 | ledger tool (mg_ledger), operator: persist | operator | ledger tool (mg_ledger) | product | research | 1 | - |
| CAP-0310 | originality screen, operator: persist | operator | originality screen | product | research | 1 | MG-567 |
| CAP-0311 | originality screen, operator: present | operator | originality screen | product | research | 2 | MG-669, MG-743, MG-893 |
| CAP-0312 | performance bench, operator: create | operator | performance bench | product | eng | 2 | MG-545, MG-548 |
| CAP-0313 | performance bench, operator: guard | operator | performance bench | product | joint | 2 | MG-100, MG-802, MG-544, MG-294 |
| CAP-0314 | performance bench, operator: interact | operator | performance bench | product | research | 1 | MG-550, MG-545, MG-719, MG-526, MG-523 |
| CAP-0315 | performance bench, operator: measure | operator | performance bench | product | eng | 6 | MG-100, MG-802, MG-544, MG-294 |
| CAP-0316 | performance bench, operator: persist | operator | performance bench | product | joint | 3 | MG-100, MG-802, MG-544, MG-294 |
| CAP-0317 | performance bench, operator: present | operator | performance bench | product | eng | 2 | MG-100, MG-802, MG-544, MG-294 |
| CAP-0318 | piano roll, operator: present | operator | piano roll | product | research | 1 | - |
| CAP-0319 | proposal review, operator: create | operator | proposal review | product | research | 1 | - |
| CAP-0320 | research records, operator: create | operator | research records | product | research | 1 | MG-011 |
| CAP-0321 | research records, operator: guard | operator | research records | product | research | 1 | MG-011 |
| CAP-0322 | role orchestration, operator: create | operator | role orchestration | product | research | 2 | MG-892, MG-740, MG-692 |
| CAP-0323 | role orchestration, operator: measure | operator | role orchestration | product | research | 1 | MG-892, MG-740, MG-692 |
| CAP-0324 | role orchestration, operator: present | operator | role orchestration | product | joint | 3 | MG-892, MG-740, MG-692 |
| CAP-0325 | song import, operator: create | operator | song import | product | eng | 1 | - |
| CAP-0326 | song import, operator: guard | operator | song import | product | eng | 1 | - |
| CAP-0327 | song import, operator: present | operator | song import | product | eng | 2 | - |
| CAP-0328 | song workspace, operator: guard | operator | song workspace | product | research | 5 | - |
| CAP-0329 | song workspace, operator: interact | operator | song workspace | product | research | 2 | MG-1127, MG-375, MG-813, MG-265, MG-124 |
| CAP-0330 | song workspace, operator: measure | operator | song workspace | product | eng | 1 | MG-549 |
| CAP-0331 | song workspace, operator: persist | operator | song workspace | product | joint | 7 | MG-567 |
| CAP-0332 | song workspace, operator: present | operator | song workspace | product | eng | 1 | - |
| CAP-0333 | studio song CLI, operator: create | operator | studio song CLI | product | joint | 4 | MG-618, MG-878, MG-835, MG-657 |
| CAP-0334 | studio song CLI, operator: guard | operator | studio song CLI | product | eng | 1 | MG-215, MG-176, MG-770, MG-753, MG-578 |
| CAP-0335 | studio song CLI, operator: interact | operator | studio song CLI | product | eng | 3 | MG-618, MG-878, MG-835, MG-657 |
| CAP-0336 | studio song CLI, operator: measure | operator | studio song CLI | product | eng | 3 | MG-618, MG-878, MG-835, MG-657 |
| CAP-0337 | studio song CLI, operator: persist | operator | studio song CLI | product | research | 2 | MG-567 |
| CAP-0338 | studio song CLI, operator: present | operator | studio song CLI | product | eng | 5 | MG-041, MG-684, MG-259 |
| CAP-0339 | studio window, operator: measure | operator | studio window | product | eng | 1 | MG-215, MG-176, MG-770, MG-753, MG-578 |
| CAP-0340 | user documentation, operator: create | operator | user documentation | product | joint | 6 | MG-1076, MG-332, MG-662, MG-336 |
| CAP-0341 | user documentation, operator: guard | operator | user documentation | product | joint | 5 | MG-1076, MG-332, MG-662, MG-336 |
| CAP-0342 | user documentation, operator: interact | operator | user documentation | product | research | 1 | MG-637, MG-342, MG-609 |
| CAP-0343 | user documentation, operator: measure | operator | user documentation | product | eng | 2 | MG-1076, MG-332, MG-662, MG-336 |
| CAP-0344 | user documentation, operator: persist (part 1 of 2) | operator | user documentation | product | research | 5 | MG-008, MG-609, MG-309, MG-459, MG-466 |
| CAP-0345 | user documentation, operator: persist (part 2 of 2) | operator | user documentation | product | research | 4 | - |
| CAP-0346 | user documentation, operator: present | operator | user documentation | product | joint | 5 | MG-831, MG-889, MG-874, MG-725, MG-735 |
| CAP-0347 | A/B player, researcher: guard | researcher | A/B player | product | eng | 1 | MG-287, MG-646, MG-434, MG-295, MG-440 |
| CAP-0348 | DAW round trip, researcher: present | researcher | DAW round trip | product | research | 1 | - |
| CAP-0349 | MGL plan and diagnostics, researcher: create | researcher | MGL plan and diagnostics | product | joint | 5 | MG-739, MG-1023, MG-290, MG-701 |
| CAP-0350 | MGL plan and diagnostics, researcher: guard | researcher | MGL plan and diagnostics | product | research | 6 | - |
| CAP-0351 | MGL plan and diagnostics, researcher: measure | researcher | MGL plan and diagnostics | product | joint | 4 | MG-739, MG-1023, MG-290, MG-701 |
| CAP-0352 | MGL plan and diagnostics, researcher: present | researcher | MGL plan and diagnostics | product | research | 1 | - |
| CAP-0353 | album, researcher: create | researcher | album | product | research | 1 | MG-1136, MG-1101 |
| CAP-0354 | album, researcher: measure | researcher | album | product | eng | 1 | MG-1136, MG-1101 |
| CAP-0355 | brief adherence report, researcher: guard | researcher | brief adherence report | product | research | 1 | - |
| CAP-0356 | brief adherence report, researcher: present | researcher | brief adherence report | product | joint | 2 | - |
| CAP-0357 | evaluation: form and tension, researcher: guard | researcher | evaluation: form and tension | product | research | 2 | - |
| CAP-0358 | evaluation: melody and motif, researcher: create | researcher | evaluation: melody and motif | product | research | 1 | - |
| CAP-0359 | evaluation: melody and motif, researcher: measure | researcher | evaluation: melody and motif | product | research | 1 | - |
| CAP-0360 | evaluation: melody and motif, researcher: present | researcher | evaluation: melody and motif | product | research | 1 | - |
| CAP-0361 | evaluation: metric catalog and calibration, researcher: create | researcher | evaluation: metric catalog and calibration | product | research | 4 | MG-1129 |
| CAP-0362 | evaluation: metric catalog and calibration, researcher: guard | researcher | evaluation: metric catalog and calibration | product | research | 1 | MG-287, MG-273, MG-264 |
| CAP-0363 | evaluation: metric catalog and calibration, researcher: persist | researcher | evaluation: metric catalog and calibration | product | research | 3 | MG-347, MG-749, MG-452 |
| CAP-0364 | evaluation: metric catalog and calibration, researcher: present | researcher | evaluation: metric catalog and calibration | product | research | 4 | MG-347, MG-749, MG-452 |
| CAP-0365 | evidence checks (mg_evidence), researcher: create | researcher | evidence checks (mg_evidence) | product | research | 1 | MG-642, MG-496, MG-768, MG-270 |
| CAP-0366 | evidence checks (mg_evidence), researcher: persist | researcher | evidence checks (mg_evidence) | product | research | 1 | MG-940, MG-944, MG-947 |
| CAP-0367 | evidence checks (mg_evidence), researcher: present | researcher | evidence checks (mg_evidence) | product | research | 1 | MG-129, MG-421 |
| CAP-0368 | experiment runner (mg_evidence), researcher: create | researcher | experiment runner (mg_evidence) | product | research | 2 | MG-642, MG-496, MG-768, MG-270 |
| CAP-0369 | experiment runner (mg_evidence), researcher: guard | researcher | experiment runner (mg_evidence) | product | eng | 7 | MG-287, MG-646, MG-434, MG-295, MG-440 |
| CAP-0370 | experiment runner (mg_evidence), researcher: interact | researcher | experiment runner (mg_evidence) | product | joint | 3 | - |
| CAP-0371 | experiment runner (mg_evidence), researcher: measure | researcher | experiment runner (mg_evidence) | product | joint | 4 | MG-287, MG-646, MG-434, MG-295, MG-440 |
| CAP-0372 | experiment runner (mg_evidence), researcher: persist | researcher | experiment runner (mg_evidence) | product | joint | 7 | MG-642, MG-496, MG-768, MG-270 |
| CAP-0373 | experiment runner (mg_evidence), researcher: present (part 1 of 2) | researcher | experiment runner (mg_evidence) | product | joint | 5 | MG-1088, MG-221, MG-555, MG-666, MG-758 |
| CAP-0374 | experiment runner (mg_evidence), researcher: present (part 2 of 2) | researcher | experiment runner (mg_evidence) | product | joint | 4 | MG-714, MG-811, MG-286, MG-1134, MG-265 |
| CAP-0375 | exported MIDI or package, researcher: create | researcher | exported MIDI or package | product | research | 3 | - |
| CAP-0376 | generation engines, researcher: guard | researcher | generation engines | product | eng | 1 | MG-383, MG-042, MG-211, MG-088, MG-449 |
| CAP-0377 | generation engines, researcher: present | researcher | generation engines | product | eng | 1 | MG-383, MG-042, MG-211, MG-088, MG-449 |
| CAP-0378 | lab tool (studio lab), researcher: create | researcher | lab tool (studio lab) | product | joint | 5 | - |
| CAP-0379 | lab tool (studio lab), researcher: guard | researcher | lab tool (studio lab) | product | joint | 2 | MG-232, MG-215, MG-815, MG-919 |
| CAP-0380 | lab tool (studio lab), researcher: measure | researcher | lab tool (studio lab) | product | joint | 4 | - |
| CAP-0381 | lab tool (studio lab), researcher: persist | researcher | lab tool (studio lab) | product | joint | 2 | - |
| CAP-0382 | lab tool (studio lab), researcher: present | researcher | lab tool (studio lab) | product | joint | 2 | MG-454, MG-472 |
| CAP-0383 | ledger tool (mg_ledger), researcher: create | researcher | ledger tool (mg_ledger) | product | research | 3 | - |
| CAP-0384 | performance bench, researcher: measure | researcher | performance bench | product | research | 1 | - |
| CAP-0385 | performance bench, researcher: present | researcher | performance bench | product | research | 1 | - |
| CAP-0386 | research records, researcher: create | researcher | research records | product | research | 1 | MG-663, MG-820, MG-1129, MG-1048 |
| CAP-0387 | research records, researcher: guard | researcher | research records | product | research | 3 | MG-663, MG-820, MG-1129, MG-1048 |
| CAP-0388 | research records, researcher: measure | researcher | research records | product | research | 1 | MG-663, MG-820, MG-1129, MG-1048 |
| CAP-0389 | research records, researcher: present | researcher | research records | product | research | 2 | MG-663, MG-820, MG-1129, MG-1048 |
| CAP-0390 | role orchestration, researcher: measure | researcher | role orchestration | product | research | 1 | MG-1129 |
| CAP-0391 | song workspace, researcher: guard | researcher | song workspace | product | research | 2 | - |
| CAP-0392 | song workspace, researcher: measure | researcher | song workspace | product | research | 2 | - |
| CAP-0393 | studio song CLI, researcher: create | researcher | studio song CLI | product | research | 1 | - |
| CAP-0394 | studio song CLI, researcher: interact | researcher | studio song CLI | product | research | 1 | - |
| CAP-0395 | studio song CLI, researcher: measure | researcher | studio song CLI | product | eng | 2 | MG-774 |
| CAP-0396 | studio song CLI, researcher: persist | researcher | studio song CLI | product | joint | 2 | - |
| CAP-0397 | studio song CLI, researcher: present | researcher | studio song CLI | product | research | 3 | - |
| CAP-0398 | studio window, researcher: create | researcher | studio window | product | research | 1 | - |
| CAP-0399 | user documentation, researcher: create | researcher | user documentation | product | research | 1 | MG-787 |
| CAP-0400 | user documentation, researcher: present | researcher | user documentation | product | research | 1 | MG-787 |
| CAP-0401 | DAW round trip, system: measure | system | DAW round trip | product | research | 1 | MG-014 |
| CAP-0402 | DAW round trip, system: present | system | DAW round trip | product | research | 1 | MG-014 |
| CAP-0403 | MCP and role tools, system: create | system | MCP and role tools | product | research | 2 | MG-191, MG-198 |
| CAP-0404 | MCP and role tools, system: guard | system | MCP and role tools | product | research | 4 | MG-191, MG-198 |
| CAP-0405 | MCP and role tools, system: interact | system | MCP and role tools | product | research | 2 | - |
| CAP-0406 | MCP and role tools, system: measure | system | MCP and role tools | product | research | 1 | MG-191, MG-198 |
| CAP-0407 | MGL migration, system: present | system | MGL migration | product | eng | 1 | MG-646, MG-733, MG-615, MG-1108 |
| CAP-0408 | MGL plan and diagnostics, system: create (part 1 of 2) | system | MGL plan and diagnostics | product | research | 7 | MG-807 |
| CAP-0409 | MGL plan and diagnostics, system: create (part 2 of 2) | system | MGL plan and diagnostics | product | joint | 6 | - |
| CAP-0410 | MGL plan and diagnostics, system: guard (part 1 of 2) | system | MGL plan and diagnostics | product | research | 6 | MG-157 |
| CAP-0411 | MGL plan and diagnostics, system: guard (part 2 of 2) | system | MGL plan and diagnostics | product | joint | 8 | - |
| CAP-0412 | MGL plan and diagnostics, system: interact | system | MGL plan and diagnostics | product | research | 5 | - |
| CAP-0413 | MGL plan and diagnostics, system: measure | system | MGL plan and diagnostics | product | research | 4 | MG-735 |
| CAP-0414 | MGL plan and diagnostics, system: persist | system | MGL plan and diagnostics | product | research | 6 | MG-211, MG-813, MG-664, MG-286, MG-439 |
| CAP-0415 | MGL plan and diagnostics, system: present | system | MGL plan and diagnostics | product | research | 8 | MG-173 |
| CAP-0416 | album, system: create | system | album | product | research | 1 | - |
| CAP-0417 | album, system: guard | system | album | product | research | 1 | MG-630, MG-1111 |
| CAP-0418 | album, system: measure | system | album | product | research | 2 | - |
| CAP-0419 | album, system: persist | system | album | product | research | 1 | - |
| CAP-0420 | album, system: present | system | album | product | joint | 5 | MG-630, MG-1111 |
| CAP-0421 | audio render and preview, system: create | system | audio render and preview | product | eng | 4 | - |
| CAP-0422 | audio render and preview, system: guard | system | audio render and preview | product | eng | 2 | - |
| CAP-0423 | audio render and preview, system: interact | system | audio render and preview | product | research | 1 | MG-788, MG-1107 |
| CAP-0424 | audio render and preview, system: measure | system | audio render and preview | product | joint | 5 | - |
| CAP-0425 | audio render and preview, system: persist | system | audio render and preview | product | eng | 1 | - |
| CAP-0426 | audio render and preview, system: present | system | audio render and preview | product | eng | 3 | - |
| CAP-0427 | auto refine loop, system: guard | system | auto refine loop | product | eng | 1 | MG-1105, MG-028 |
| CAP-0428 | auto refine loop, system: present | system | auto refine loop | product | eng | 2 | MG-1105, MG-028 |
| CAP-0429 | brief adherence report, system: guard | system | brief adherence report | product | research | 1 | - |
| CAP-0430 | brief adherence report, system: measure | system | brief adherence report | product | eng | 1 | MG-783, MG-1062, MG-668 |
| CAP-0431 | brief adherence report, system: present | system | brief adherence report | product | research | 2 | MG-783, MG-1062, MG-668 |
| CAP-0432 | build, gate and release, system: create | system | build, gate and release | product | research | 2 | MG-1107, MG-648 |
| CAP-0433 | build, gate and release, system: guard | system | build, gate and release | product | research | 4 | MG-1107, MG-648 |
| CAP-0434 | build, gate and release, system: persist | system | build, gate and release | product | research | 4 | MG-1107, MG-648 |
| CAP-0435 | candidate chooser, system: create | system | candidate chooser | product | eng | 1 | MG-780, MG-362, MG-527, MG-391 |
| CAP-0436 | candidate chooser, system: guard | system | candidate chooser | product | eng | 1 | MG-339, MG-673 |
| CAP-0437 | candidate chooser, system: interact | system | candidate chooser | product | eng | 1 | MG-661, MG-553 |
| CAP-0438 | candidate chooser, system: persist | system | candidate chooser | product | joint | 3 | MG-339, MG-673 |
| CAP-0439 | candidate chooser, system: present | system | candidate chooser | product | research | 1 | MG-339, MG-673 |
| CAP-0440 | critique report, system: create | system | critique report | product | research | 7 | MG-735 |
| CAP-0441 | critique report, system: guard (part 1 of 2) | system | critique report | product | joint | 5 | MG-775, MG-816, MG-381, MG-340, MG-697 |
| CAP-0442 | critique report, system: guard (part 2 of 2) | system | critique report | product | research | 4 | MG-655 |
| CAP-0443 | critique report, system: interact | system | critique report | product | eng | 1 | MG-219 |
| CAP-0444 | critique report, system: measure | system | critique report | product | research | 5 | MG-036, MG-607 |
| CAP-0445 | critique report, system: persist | system | critique report | product | joint | 8 | MG-621, MG-453, MG-803 |
| CAP-0446 | critique report, system: present | system | critique report | product | joint | 7 | MG-742, MG-272, MG-247, MG-374 |
| CAP-0447 | evaluation: form and tension, system: create | system | evaluation: form and tension | product | research | 4 | MG-1105, MG-028 |
| CAP-0448 | evaluation: form and tension, system: guard | system | evaluation: form and tension | product | research | 3 | MG-807 |
| CAP-0449 | evaluation: form and tension, system: interact | system | evaluation: form and tension | product | joint | 3 | MG-266, MG-589, MG-052 |
| CAP-0450 | evaluation: form and tension, system: measure | system | evaluation: form and tension | product | joint | 6 | MG-807 |
| CAP-0451 | evaluation: form and tension, system: persist | system | evaluation: form and tension | product | research | 1 | MG-266, MG-589, MG-052 |
| CAP-0452 | evaluation: form and tension, system: present | system | evaluation: form and tension | product | joint | 4 | MG-620, MG-688, MG-920, MG-917 |
| CAP-0453 | evaluation: harmony, system: create | system | evaluation: harmony | product | research | 3 | MG-623, MG-621 |
| CAP-0454 | evaluation: harmony, system: guard | system | evaluation: harmony | product | joint | 2 | MG-623, MG-621 |
| CAP-0455 | evaluation: harmony, system: interact | system | evaluation: harmony | product | research | 1 | MG-623, MG-621 |
| CAP-0456 | evaluation: harmony, system: measure (part 1 of 2) | system | evaluation: harmony | product | joint | 6 | MG-623, MG-621 |
| CAP-0457 | evaluation: harmony, system: measure (part 2 of 2) | system | evaluation: harmony | product | joint | 5 | MG-621, MG-666, MG-646 |
| CAP-0458 | evaluation: harmony, system: persist | system | evaluation: harmony | product | research | 4 | MG-1106, MG-621, MG-189, MG-079 |
| CAP-0459 | evaluation: harmony, system: present | system | evaluation: harmony | product | joint | 7 | MG-646, MG-733, MG-615, MG-1108 |
| CAP-0460 | evaluation: melody and motif, system: create | system | evaluation: melody and motif | product | research | 2 | MG-623, MG-621 |
| CAP-0461 | evaluation: melody and motif, system: guard | system | evaluation: melody and motif | product | eng | 1 | MG-623, MG-615, MG-266, MG-703 |
| CAP-0462 | evaluation: melody and motif, system: interact | system | evaluation: melody and motif | product | research | 2 | MG-036, MG-607 |
| CAP-0463 | evaluation: melody and motif, system: measure | system | evaluation: melody and motif | product | joint | 4 | MG-680, MG-703, MG-1070, MG-049, MG-615 |
| CAP-0464 | evaluation: melody and motif, system: present | system | evaluation: melody and motif | product | joint | 7 | MG-621, MG-666, MG-646 |
| CAP-0465 | evaluation: melody and motif (unlabeled hook), system: measure | system | evaluation: melody and motif (unlabeled hook) | product | research | 1 | MG-623, MG-615, MG-266, MG-703 |
| CAP-0466 | evaluation: metric catalog and calibration, system: create | system | evaluation: metric catalog and calibration | product | joint | 7 | - |
| CAP-0467 | evaluation: metric catalog and calibration, system: guard (part 1 of 2) | system | evaluation: metric catalog and calibration | product | joint | 5 | MG-886 |
| CAP-0468 | evaluation: metric catalog and calibration, system: guard (part 2 of 2) | system | evaluation: metric catalog and calibration | product | joint | 4 | MG-788, MG-1107 |
| CAP-0469 | evaluation: metric catalog and calibration, system: interact | system | evaluation: metric catalog and calibration | product | joint | 5 | MG-1106, MG-621, MG-189, MG-079 |
| CAP-0470 | evaluation: metric catalog and calibration, system: measure (part 1 of 3) | system | evaluation: metric catalog and calibration | product | joint | 8 | MG-886 |
| CAP-0471 | evaluation: metric catalog and calibration, system: measure (part 2 of 3) | system | evaluation: metric catalog and calibration | product | joint | 6 | MG-101, MG-015, MG-259, MG-1058 |
| CAP-0472 | evaluation: metric catalog and calibration, system: measure (part 3 of 3) | system | evaluation: metric catalog and calibration | product | joint | 5 | MG-1129, MG-401, MG-498 |
| CAP-0473 | evaluation: metric catalog and calibration, system: persist | system | evaluation: metric catalog and calibration | product | joint | 5 | MG-886 |
| CAP-0474 | evaluation: metric catalog and calibration, system: present (part 1 of 3) | system | evaluation: metric catalog and calibration | product | joint | 7 | MG-788, MG-1107 |
| CAP-0475 | evaluation: metric catalog and calibration, system: present (part 2 of 3) | system | evaluation: metric catalog and calibration | product | joint | 7 | MG-667, MG-258, MG-550, MG-495, MG-085 |
| CAP-0476 | evaluation: metric catalog and calibration, system: present (part 3 of 3) | system | evaluation: metric catalog and calibration | product | eng | 5 | MG-807, MG-733 |
| CAP-0477 | evaluation: rhythm, system: create | system | evaluation: rhythm | product | joint | 8 | MG-264, MG-635, MG-1063, MG-207 |
| CAP-0478 | evaluation: rhythm, system: guard | system | evaluation: rhythm | product | eng | 3 | MG-064, MG-885, MG-753, MG-756, MG-203 |
| CAP-0479 | evaluation: rhythm, system: interact | system | evaluation: rhythm | product | eng | 1 | MG-646, MG-287, MG-250, MG-1063 |
| CAP-0480 | evaluation: rhythm, system: measure | system | evaluation: rhythm | product | joint | 5 | MG-064, MG-885, MG-753, MG-756, MG-203 |
| CAP-0481 | evaluation: rhythm, system: present | system | evaluation: rhythm | product | eng | 4 | MG-646, MG-287, MG-250, MG-1063 |
| CAP-0482 | evaluation: voice leading, system: interact | system | evaluation: voice leading | product | eng | 1 | MG-646, MG-733, MG-615, MG-1108 |
| CAP-0483 | evaluation: voice leading, system: measure | system | evaluation: voice leading | product | eng | 3 | MG-617, MG-668 |
| CAP-0484 | evidence checks (mg_evidence), system: create | system | evidence checks (mg_evidence) | product | research | 3 | MG-775, MG-816, MG-381, MG-340, MG-697 |
| CAP-0485 | evidence checks (mg_evidence), system: guard | system | evidence checks (mg_evidence) | product | research | 1 | MG-1079 |
| CAP-0486 | evidence checks (mg_evidence), system: interact | system | evidence checks (mg_evidence) | product | research | 2 | MG-806, MG-625 |
| CAP-0487 | evidence checks (mg_evidence), system: persist | system | evidence checks (mg_evidence) | product | joint | 6 | MG-749 |
| CAP-0488 | experiment runner (mg_evidence), system: create | system | experiment runner (mg_evidence) | product | research | 1 | MG-611, MG-782 |
| CAP-0489 | experiment runner (mg_evidence), system: guard (part 1 of 2) | system | experiment runner (mg_evidence) | product | research | 6 | MG-611, MG-782 |
| CAP-0490 | experiment runner (mg_evidence), system: guard (part 2 of 2) | system | experiment runner (mg_evidence) | product | joint | 6 | MG-739, MG-1098, MG-367, MG-053 |
| CAP-0491 | experiment runner (mg_evidence), system: interact | system | experiment runner (mg_evidence) | product | research | 7 | MG-611, MG-782 |
| CAP-0492 | experiment runner (mg_evidence), system: measure | system | experiment runner (mg_evidence) | product | joint | 5 | MG-611, MG-782 |
| CAP-0493 | experiment runner (mg_evidence), system: persist (part 1 of 3) | system | experiment runner (mg_evidence) | product | joint | 8 | MG-806, MG-625 |
| CAP-0494 | experiment runner (mg_evidence), system: persist (part 2 of 3) | system | experiment runner (mg_evidence) | product | joint | 7 | MG-931, MG-944, MG-633 |
| CAP-0495 | experiment runner (mg_evidence), system: persist (part 3 of 3) | system | experiment runner (mg_evidence) | product | research | 5 | MG-1079 |
| CAP-0496 | experiment runner (mg_evidence), system: present | system | experiment runner (mg_evidence) | product | joint | 8 | MG-705, MG-679, MG-1158, MG-287, MG-1047 |
| CAP-0497 | exported MIDI or package, system: create | system | exported MIDI or package | product | eng | 3 | MG-245, MG-526, MG-516, MG-1041 |
| CAP-0498 | exported MIDI or package, system: guard | system | exported MIDI or package | product | joint | 6 | MG-245, MG-526, MG-516, MG-1041 |
| CAP-0499 | exported MIDI or package, system: interact | system | exported MIDI or package | product | joint | 2 | - |
| CAP-0500 | exported MIDI or package, system: measure | system | exported MIDI or package | product | joint | 2 | MG-245, MG-526, MG-516, MG-1041 |
| CAP-0501 | exported MIDI or package, system: persist (part 1 of 2) | system | exported MIDI or package | product | joint | 5 | MG-1039, MG-245 |
| CAP-0502 | exported MIDI or package, system: persist (part 2 of 2) | system | exported MIDI or package | product | joint | 5 | MG-830, MG-894, MG-653 |
| CAP-0503 | exported MIDI or package, system: present | system | exported MIDI or package | product | research | 4 | MG-830, MG-894, MG-653 |
| CAP-0504 | generation engines, system: create | system | generation engines | product | joint | 5 | MG-264, MG-635, MG-1063, MG-207 |
| CAP-0505 | generation engines, system: guard | system | generation engines | product | eng | 1 | MG-036, MG-607 |
| CAP-0506 | generation engines, system: interact | system | generation engines | product | research | 1 | MG-638, MG-617 |
| CAP-0507 | generation engines, system: measure | system | generation engines | product | eng | 1 | MG-079, MG-620, MG-783, MG-621 |
| CAP-0508 | generation engines, system: persist | system | generation engines | product | research | 1 | MG-638, MG-617 |
| CAP-0509 | generation engines, system: present | system | generation engines | product | joint | 7 | MG-079, MG-620, MG-783, MG-621 |
| CAP-0510 | lab tool (studio lab), system: create | system | lab tool (studio lab) | product | research | 5 | MG-023, MG-453, MG-082, MG-1066 |
| CAP-0511 | lab tool (studio lab), system: guard (part 1 of 2) | system | lab tool (studio lab) | product | joint | 5 | MG-023, MG-453, MG-082, MG-1066 |
| CAP-0512 | lab tool (studio lab), system: guard (part 2 of 2) | system | lab tool (studio lab) | product | joint | 4 | MG-150, MG-091, MG-1054, MG-287 |
| CAP-0513 | lab tool (studio lab), system: measure | system | lab tool (studio lab) | product | joint | 6 | - |
| CAP-0514 | lab tool (studio lab), system: persist (part 1 of 2) | system | lab tool (studio lab) | product | research | 5 | MG-085, MG-414, MG-356, MG-1059, MG-214 |
| CAP-0515 | lab tool (studio lab), system: persist (part 2 of 2) | system | lab tool (studio lab) | product | research | 5 | - |
| CAP-0516 | lab tool (studio lab), system: present | system | lab tool (studio lab) | product | joint | 5 | MG-661 |
| CAP-0517 | ledger tool (mg_ledger), system: create | system | ledger tool (mg_ledger) | product | research | 1 | - |
| CAP-0518 | ledger tool (mg_ledger), system: guard | system | ledger tool (mg_ledger) | product | research | 2 | MG-157 |
| CAP-0519 | ledger tool (mg_ledger), system: persist | system | ledger tool (mg_ledger) | product | research | 1 | MG-1061, MG-787 |
| CAP-0520 | ledger tool (mg_ledger), system: present | system | ledger tool (mg_ledger) | product | research | 1 | - |
| CAP-0521 | originality screen, system: guard | system | originality screen | product | research | 6 | MG-792, MG-687, MG-703, MG-028, MG-493 |
| CAP-0522 | originality screen, system: measure | system | originality screen | product | research | 4 | MG-792, MG-687, MG-703, MG-028, MG-493 |
| CAP-0523 | originality screen, system: persist | system | originality screen | product | research | 1 | MG-792, MG-687, MG-703, MG-028, MG-493 |
| CAP-0524 | originality screen, system: present | system | originality screen | product | joint | 2 | MG-045, MG-537, MG-792, MG-1110, MG-687 |
| CAP-0525 | performance bench, system: create | system | performance bench | product | research | 1 | MG-266, MG-589, MG-052 |
| CAP-0526 | performance bench, system: guard | system | performance bench | product | joint | 3 | MG-886 |
| CAP-0527 | performance bench, system: interact | system | performance bench | product | research | 1 | MG-886 |
| CAP-0528 | performance bench, system: measure | system | performance bench | product | research | 2 | - |
| CAP-0529 | piano roll, system: guard | system | piano roll | product | joint | 3 | MG-379, MG-845, MG-635 |
| CAP-0530 | piano roll, system: persist | system | piano roll | product | joint | 5 | - |
| CAP-0531 | piano roll, system: present | system | piano roll | product | joint | 2 | MG-173 |
| CAP-0532 | proposal review, system: guard | system | proposal review | product | joint | 3 | MG-346, MG-560, MG-385, MG-384 |
| CAP-0533 | proposal review, system: measure | system | proposal review | product | eng | 1 | MG-310, MG-688 |
| CAP-0534 | proposal review, system: persist | system | proposal review | product | research | 2 | MG-617 |
| CAP-0535 | proposal review, system: present | system | proposal review | product | joint | 2 | MG-310, MG-688 |
| CAP-0536 | role orchestration, system: create | system | role orchestration | product | research | 4 | MG-375, MG-1055, MG-747 |
| CAP-0537 | role orchestration, system: guard | system | role orchestration | product | research | 8 | MG-375, MG-1055, MG-747 |
| CAP-0538 | role orchestration, system: interact | system | role orchestration | product | joint | 4 | MG-375, MG-1055, MG-747 |
| CAP-0539 | role orchestration, system: persist | system | role orchestration | product | joint | 8 | MG-779, MG-889, MG-894, MG-895, MG-890 |
| CAP-0540 | role orchestration, system: present | system | role orchestration | product | joint | 3 | MG-779, MG-889, MG-894, MG-895, MG-890 |
| CAP-0541 | song import, system: persist | system | song import | product | research | 2 | MG-014, MG-876, MG-1039, MG-665, MG-1038 |
| CAP-0542 | song workspace, system: create | system | song workspace | product | joint | 6 | MG-661, MG-553 |
| CAP-0543 | song workspace, system: guard (part 1 of 2) | system | song workspace | product | joint | 8 | MG-775, MG-816, MG-381, MG-340, MG-697 |
| CAP-0544 | song workspace, system: guard (part 2 of 2) | system | song workspace | product | joint | 5 | MG-277, MG-567, MG-194, MG-878 |
| CAP-0545 | song workspace, system: interact | system | song workspace | product | joint | 8 | MG-775, MG-816, MG-381, MG-340, MG-697 |
| CAP-0546 | song workspace, system: measure | system | song workspace | product | joint | 5 | MG-817, MG-064, MG-082, MG-042, MG-234 |
| CAP-0547 | song workspace, system: persist (part 1 of 2) | system | song workspace | product | eng | 5 | MG-655 |
| CAP-0548 | song workspace, system: persist (part 2 of 2) | system | song workspace | product | joint | 8 | MG-654 |
| CAP-0549 | song workspace, system: present | system | song workspace | product | joint | 5 | MG-817, MG-064, MG-082, MG-042, MG-234 |
| CAP-0550 | studio song CLI, system: create | system | studio song CLI | product | research | 1 | MG-1129, MG-401, MG-498 |
| CAP-0551 | studio song CLI, system: guard | system | studio song CLI | product | joint | 3 | - |
| CAP-0552 | studio song CLI, system: measure | system | studio song CLI | product | eng | 7 | MG-886 |
| CAP-0553 | studio song CLI, system: present | system | studio song CLI | product | joint | 6 | MG-885, MG-441, MG-266, MG-082, MG-807 |
| CAP-0554 | studio window, system: guard | system | studio window | product | joint | 5 | MG-685, MG-691 |
| CAP-0555 | studio window, system: interact | system | studio window | product | research | 1 | MG-685, MG-691 |
| CAP-0556 | studio window, system: measure | system | studio window | product | eng | 1 | - |
| CAP-0557 | studio window, system: persist | system | studio window | product | eng | 1 | MG-685, MG-691 |
| CAP-0558 | studio window, system: present | system | studio window | product | eng | 2 | MG-685, MG-691 |
| CAP-0559 | user documentation, system: create | system | user documentation | product | research | 1 | MG-375, MG-159 |
| CAP-0560 | user documentation, system: guard | system | user documentation | product | research | 1 | MG-375, MG-159 |
| CAP-0561 | user documentation, system: persist | system | user documentation | product | research | 4 | MG-375, MG-159 |
| CAP-0562 | user documentation, system: present | system | user documentation | product | research | 1 | MG-157 |
| CAP-0563 | RS-001 residual: no cue sheet or transition preview in src (git grep cue.?sheet / transition.?preview: 0 hi | musician | - | product | eng | 1 | MG-630, MG-766 |
| CAP-0564 | RS-002 residual: no role-to-instrument routing dictionary in src/export (only MusicXML part names, package. | musician | - | product | eng | 1 | MG-1156, MG-1158 |
| CAP-0565 | RS-003 residual: base revision and stale refusal exist (a: MG-194, MG-360, MG-366 pass) but no one-bar diff | musician | - | product | eng | 1 | MG-194, MG-360, MG-366, MG-488 |
| CAP-0566 | RS-004 residual: compilePrompt (src/ai/ai.cpp:544-640) emits only the key-not-stated notice and never names | musician | - | product | eng | 1 | MG-674, MG-716 |
| CAP-0567 | RS-008 residual: RegionContext (MG-1061, region_context.h) reads only one bar before and after the scope; n | musician | - | product | eng | 1 | MG-1061, MG-1061, MG-113 |
| CAP-0568 | RS-009 residual: contextual AI actions (MG-594) carry no musical constraint fields such as notes per bar, a | musician | - | product | eng | 1 | MG-594, MG-594 |
| CAP-0569 | RS-010 residual: no loopback or device-delay measurement in src (MG-519 measures streaming first-chunk late | musician | - | product | eng | 1 | MG-519, MG-545 |
| CAP-0570 | RS-007 residual: Same gap as R-B-0020's view-history residual: no back/forward view history in src (git gre | musician | - | product | eng | 1 | MG-404 |
| CAP-0571 | RS-011 residual: src/gui/main.cpp parses --smoke-test, --smoke-offer-pending, --workspace, --shell only; no | musician | - | product | eng | 1 | - |
| CAP-0572 | RS-012 residual: no lock warning on tempo or key edits in src/workspace or src/orchestration; product decis | musician | - | product | eng | 1 | MG-443, MG-829 |
| CAP-0573 | RS-013 residual: LibraryEntry (include/midigenesis/workspace/library_index.h:50-62) keeps one versions/bran | musician | - | product | eng | 1 | MG-349 |
| CAP-0574 | RS-014 residual: cmdCommand (src/cli_ws/ws_cli.cpp:1603-1605) reads --request - to EOF with no time or size | musician | - | product | eng | 1 | MG-662 |
| CAP-0575 | RS-015 residual: role result schema in src/orchestration/result_ingestion.cpp has no claims field (git grep | musician | - | product | eng | 1 | - |
| CAP-0576 | RS-016 residual: no information-content or late_low_ic_share metric in src/analysis (git grep IDyOM, surpri | musician | - | product | eng | 1 | MG-617 |
| CAP-0577 | RS-017 residual: no sonification or earcon code in src (git grep earcon, sonif: 0 hits); nearest MG-541 (RS | musician | - | product | eng | 1 | MG-541 |
| CAP-0578 | RS-018 residual: no cache_control or prompt-cache layout in src (0 hits); backlog.md:36 R-10 "Prompt cache; | musician | - | product | eng | 1 | MG-588 |
| CAP-0579 | RS-023 residual: src/orchestration/role_tools.cpp:3 still says "MG-375 measured a benefit"; Round 8 chore n | musician | - | product | eng | 1 | MG-375 |
| CAP-0580 | RS-024 residual: docs/lab/engineering/runs/o-test.sh:88-91 prints result.json committed but counts PASS on  | musician | - | product | eng | 1 | - |
| CAP-0581 | CC-007 Planner prompt: tempo, key and metre only as the person set them | musician | - | privacy-provider-consent-spend | research | 1 | - |
| CAP-0582 | DAW round trip, musician: interact | musician | DAW round trip | product | research | 1 | - |
| CAP-0583 | MCP and role tools, musician: create | musician | MCP and role tools | product | research | 1 | - |
| CAP-0584 | album, musician: create | musician | album | product | research | 2 | - |
| CAP-0585 | build, gate and release, musician: guard | musician | build, gate and release | product | research | 1 | - |
| CAP-0586 | candidate chooser, musician: create | musician | candidate chooser | product | research | 1 | - |
| CAP-0587 | evaluation: melody and motif, musician: guard | musician | evaluation: melody and motif | product | research | 1 | - |
| CAP-0588 | evaluation: metric catalog and calibration, musician: present | musician | evaluation: metric catalog and calibration | product | research | 1 | - |
| CAP-0589 | evaluation: voice leading, musician: create | musician | evaluation: voice leading | product | research | 1 | - |
| CAP-0590 | generation engines, musician: interact | musician | generation engines | product | research | 1 | - |
| CAP-0591 | generation engines, musician: measure | musician | generation engines | product | research | 1 | - |
| CAP-0592 | generation engines, musician: present | musician | generation engines | product | research | 1 | - |
| CAP-0593 | song import, musician: create | musician | song import | product | research | 1 | - |
| CAP-0594 | studio window, operator: create | operator | studio window | product | research | 4 | - |
| CAP-0595 | studio window, operator: guard | operator | studio window | product | research | 1 | - |
| CAP-0596 | [privacy/provider/consent/spend] provider request (send preview, payload, egress), system: persist (continued 2 of 2, 8-row ceiling) | system | provider request (send preview, payload, egress) | privacy-provider-consent-spend | joint | 4 | MG-106 |
| CAP-0597 | MGL plan and diagnostics, musician: create (part 1 of 2) (continued 2 of 2, 8-row ceiling) | musician | MGL plan and diagnostics | product | research | 4 | - |
| CAP-0598 | MGL plan and diagnostics, musician: persist (continued 2 of 2, 8-row ceiling) | musician | MGL plan and diagnostics | product | research | 4 | - |
| CAP-0599 | album, musician: present (part 1 of 2) (continued 2 of 2, 8-row ceiling) | musician | album | product | eng | 7 | - |
| CAP-0600 | audio render and preview, musician: create (continued 2 of 2, 8-row ceiling) | musician | audio render and preview | product | joint | 4 | MG-294, MG-596, MG-1140, MG-097, MG-526 |
| CAP-0601 | candidate chooser, musician: present (continued 2 of 2, 8-row ceiling) | musician | candidate chooser | product | eng | 4 | MG-240, MG-113, MG-1059, MG-497, MG-368 |
| CAP-0602 | critique report, musician: present (continued 2 of 2, 8-row ceiling) | musician | critique report | product | joint | 5 | MG-682, MG-763, MG-725, MG-261, MG-747 |
| CAP-0603 | evaluation: metric catalog and calibration, musician: present (part 1 of 2) (continued 2 of 2, 8-row ceiling) | musician | evaluation: metric catalog and calibration | product | eng | 5 | MG-272, MG-1061, MG-017, MG-753 |
| CAP-0604 | evaluation: metric catalog and calibration, musician: present (part 2 of 2) (continued 2 of 2, 8-row ceiling) | musician | evaluation: metric catalog and calibration | product | joint | 4 | MG-1104, MG-189, MG-646, MG-807, MG-203 |
| CAP-0605 | exported MIDI or package, musician: create (part 1 of 2) (continued 2 of 2, 8-row ceiling) | musician | exported MIDI or package | product | joint | 5 | MG-1157, MG-648, MG-346 |
| CAP-0606 | generation engines, musician: present (continued 2 of 2, 8-row ceiling) | musician | generation engines | product | eng | 5 | MG-154, MG-439, MG-845 |
| CAP-0607 | lab tool (studio lab), musician: present (continued 2 of 2, 8-row ceiling) | musician | lab tool (studio lab) | product | eng | 5 | - |
| CAP-0608 | piano roll, musician: interact (part 1 of 4) (continued 2 of 2, 8-row ceiling) | musician | piano roll | product | eng | 5 | MG-412 |
| CAP-0609 | piano roll, musician: interact (part 2 of 4) (continued 2 of 2, 8-row ceiling) | musician | piano roll | product | eng | 6 | MG-272, MG-1055, MG-428 |
| CAP-0610 | piano roll, musician: interact (part 3 of 4) (continued 2 of 2, 8-row ceiling) | musician | piano roll | product | eng | 4 | - |
| CAP-0611 | proposal review, musician: interact (continued 2 of 2, 8-row ceiling) | musician | proposal review | product | joint | 5 | MG-1059, MG-655, MG-687, MG-773, MG-453 |
| CAP-0612 | song workspace, musician: persist (part 2 of 2) (continued 2 of 2, 8-row ceiling) | musician | song workspace | product | eng | 5 | MG-1076, MG-507, MG-341 |
| CAP-0613 | song workspace, musician: present (part 1 of 2) (continued 2 of 2, 8-row ceiling) | musician | song workspace | product | eng | 4 | MG-354, MG-910, MG-503, MG-216, MG-1157 |
| CAP-0614 | song workspace, musician: present (part 2 of 2) (continued 2 of 2, 8-row ceiling) | musician | song workspace | product | eng | 5 | MG-1076, MG-507, MG-341 |
| CAP-0615 | studio song CLI, musician: present (part 1 of 2) (continued 2 of 2, 8-row ceiling) | musician | studio song CLI | product | eng | 5 | - |
| CAP-0616 | studio window, musician: interact (part 1 of 3) (continued 2 of 2, 8-row ceiling) | musician | studio window | product | joint | 4 | MG-1168, MG-424, MG-350, MG-548 |
| CAP-0617 | studio window, musician: interact (part 2 of 3) (continued 2 of 2, 8-row ceiling) | musician | studio window | product | joint | 6 | MG-322, MG-470, MG-540 |
| CAP-0618 | studio window, musician: persist (part 1 of 3) (continued 2 of 2, 8-row ceiling) | musician | studio window | product | eng | 6 | - |
| CAP-0619 | studio window, musician: persist (part 2 of 3) (continued 2 of 2, 8-row ceiling) | musician | studio window | product | eng | 5 | MG-608, MG-404, MG-597, MG-1059, MG-394 |
| CAP-0620 | studio window, musician: present (part 1 of 4) (continued 2 of 3, 8-row ceiling) | musician | studio window | product | research | 7 | - |
| CAP-0621 | studio window, musician: present (part 1 of 4) (continued 3 of 3, 8-row ceiling) | musician | studio window | product | eng | 5 | - |
| CAP-0622 | experiment runner (mg_evidence), operator: persist (part 1 of 3) (continued 2 of 2, 8-row ceiling) | operator | experiment runner (mg_evidence) | product | joint | 4 | MG-216, MG-611, MG-1154, MG-588, MG-790 |
| CAP-0623 | studio song CLI, operator: present (continued 2 of 2, 8-row ceiling) | operator | studio song CLI | product | eng | 4 | MG-215, MG-176, MG-770, MG-753, MG-578 |
| CAP-0624 | user documentation, operator: persist (part 1 of 2) (continued 2 of 2, 8-row ceiling) | operator | user documentation | product | eng | 4 | - |
| CAP-0625 | experiment runner (mg_evidence), researcher: present (part 1 of 2) (continued 2 of 2, 8-row ceiling) | researcher | experiment runner (mg_evidence) | product | research | 4 | - |
| CAP-0626 | lab tool (studio lab), researcher: create (continued 2 of 2, 8-row ceiling) | researcher | lab tool (studio lab) | product | joint | 5 | MG-454, MG-472 |
| CAP-0627 | MGL plan and diagnostics, system: guard (part 1 of 2) (continued 2 of 2, 8-row ceiling) | system | MGL plan and diagnostics | product | research | 6 | - |
| CAP-0628 | album, system: present (continued 2 of 2, 8-row ceiling) | system | album | product | joint | 4 | - |
| CAP-0629 | lab tool (studio lab), system: create (continued 2 of 2, 8-row ceiling) | system | lab tool (studio lab) | product | research | 4 | - |
| CAP-0630 | song workspace, system: guard (part 2 of 2) (continued 2 of 2, 8-row ceiling) | system | song workspace | product | joint | 4 | MG-655, MG-795 |
| CAP-0631 | song workspace, system: persist (part 1 of 2) (continued 2 of 2, 8-row ceiling) | system | song workspace | product | eng | 4 | MG-661, MG-553 |
## Rule-8 entries (R8): changes to passed MG ids need a new id

Codex 11.7.134 rule: an ask already covered by the passed MG gets no id (r8-decisions.tsv gives the file:line); a genuine extension that shares actor, action family, product artifact, preconditions and risk class with a CAP rides in that CAP as its own AC row; the rest get one id per passed MG and risk class, up to 8 AC rows. Unversioned historical observations are not extensions. Engineering b:id units on passed ids inside an owner-decided PG group are traced to that group.

| draft id | extends | MG name | action family | side | units | unit ids |
|---|---|---|---|---|---|---|
| R8-001 | MG-011 | Time model | extends MG-011 Time model | engineering-only | 3 | CX008-0060, CX016-0167, RR05-0013 |
| R8-002 | MG-013 | Composition schema | extends MG-013 Composition schema | engineering-only | 1 | CX015-0453 |
| R8-003 | MG-015 | MIDI SMF writer | extends MG-015 MIDI SMF writer | engineering-only | 2 | CX007-0140; CX007-0230, CX016-0062 |
| R8-004 | MG-017 | Import and normalization | extends MG-017 Import and normalization | engineering-only | 1 | CX013-0285 |
| R8-005 | MG-020 | Project persistence | extends MG-020 Project persistence | engineering-only | 1 | RR28-0001 |
| R8-006 | MG-021 | Scales and modes | extends MG-021 Scales and modes | engineering-only | 1 | CX002-0023; CX007-0130 |
| R8-007 | MG-023 | Roman numeral harmony | extends MG-023 Roman numeral harmony | engineering-only | 1 | CX015-0142 |
| R8-008 | MG-027 | Modulation | extends MG-027 Modulation | engineering-only | 1 | CX008-0157 |
| R8-009 | MG-028 | Tension and resolution | extends MG-028 Tension and resolution | engineering-only | 4 | CX013-0056, CX015-0260, CX016-0013, RR11-0022 |
| R8-010 | MG-029 | Counterpoint | extends MG-029 Counterpoint | engineering-only | 2 | CX008-0144, CX015-0250 |
| R8-011 | MG-031 | Melodic contour | extends MG-031 Melodic contour | engineering-only | 1 | CX015-0248 |
| R8-012 | MG-033 | Motif transformation | extends MG-033 Motif transformation | engineering-only | 1 | CX015-0246 |
| R8-013 | MG-035 | Melodic variation | extends MG-035 Melodic variation | engineering-only | 1 | CX007-0070 |
| R8-014 | MG-036 | Constrained melody search | extends MG-036 Constrained melody search | engineering-only | 3 | P-E-0144; RR19-0003, P-E-0153; RR19-0002, RR12-0021 |
| R8-015 | MG-037 | Markov melody | extends MG-037 Markov melody | engineering-only | 1 | CX008-0148; CX008-0149 |
| R8-016 | MG-038 | Euclidean rhythm | extends MG-038 Euclidean rhythm | engineering-only | 1 | CX008-0166; CX008-0209 |
| R8-017 | MG-039 | Groove and swing | extends MG-039 Groove and swing | shared | 4 | CX007-0131; CX008-0039, CX008-0045, CX015-0251, R-IDEA-41909:res1 |
| R8-018 | MG-042 | Bass generator | extends MG-042 Bass generator | engineering-only | 2 | CX008-0012; CX008-0013; CX008-0021, CX008-0034; CX008-0041 |
| R8-019 | MG-049 | Theme recurrence | extends MG-049 Theme recurrence | engineering-only | 5 | CX015-0001, CX015-0051, CX015-0180; CX015-0247, CX015-0458, P-E-0146; RR19-0007 |
| R8-020 | MG-050 | Humanization | extends MG-050 Humanization | research-only | 1 | R-IDEA-42222 |
| R8-021 | MG-053 | Fibonacci and integer sequences | extends MG-053 Fibonacci and integer sequences | engineering-only | 1 | CX008-0246 |
| R8-022 | MG-054 | Cellular automata | extends MG-054 Cellular automata | engineering-only | 2 | CX008-0203; CX008-0205; codex-wave-009:90, CX008-0207 |
| R8-023 | MG-059 | Algorithm catalog | extends MG-059 Algorithm catalog | research-only | 1 | R-IDEA-40400 |
| R8-024 | MG-060 | Genre presets | extends MG-060 Genre presets | engineering-only | 1 | CX017-0001 |
| R8-025 | MG-061 | Planner interface | extends MG-061 Planner interface | engineering-only | 1 | CX008-0067 |
| R8-026 | MG-062 | Local LLM connection | [privacy/provider/consent/spend] extends MG-062 Local LLM connection | engineering-only | 1 | CX015-0273 |
| R8-027 | MG-062 | Local LLM connection | extends MG-062 Local LLM connection | engineering-only | 1 | CX007-0045 |
| R8-028 | MG-067 | AI critic | extends MG-067 AI critic | engineering-only | 1 | CX008-0076 |
| R8-029 | MG-071 | MIDI-LLM adapter | [privacy/provider/consent/spend] extends MG-071 MIDI-LLM adapter | engineering-only | 1 | CX016-0045 |
| R8-030 | MG-078 | Harmony metrics | extends MG-078 Harmony metrics | engineering-only | 4 | CX012-0218, CX012-0219, CX012-0225, CX016-0087 |
| R8-031 | MG-079 | Melody metrics | extends MG-079 Melody metrics | engineering-only | 3 | CX007-0200, CX015-0004; CX016-0036, CX015-0265 |
| R8-032 | MG-080 | Rhythm metrics | extends MG-080 Rhythm metrics | engineering-only | 5 | CX008-0019; CX008-0036, CX008-0164, CX013-0035, R-B-0003, RR11-0005 |
| R8-033 | MG-081 | Arrangement metrics | extends MG-081 Arrangement metrics | shared | 6 | CX013-0061, CX013-0063, CX013-0064, CX013-0065, CX013-0066, R-IDEA-41305:res1 |
| R8-034 | MG-083 | Expression metrics | extends MG-083 Expression metrics | engineering-only | 1 | CX016-0137 |
| R8-035 | MG-084 | Prompt adherence | extends MG-084 Prompt adherence | engineering-only | 2 | CX007-0029, CX007-0236 |
| R8-036 | MG-085 | Originality screening | extends MG-085 Originality screening | engineering-only | 1 | CX014-0207 |
| R8-037 | MG-086 | Composite quality scores | extends MG-086 Composite quality scores | engineering-only | 1 | CX006-0009 |
| R8-038 | MG-088 | Evolutionary selection | extends MG-088 Evolutionary selection | engineering-only | 1 | CX015-0181 |
| R8-039 | MG-091 | Refinement orchestration | extends MG-091 Refinement orchestration | shared | 2 | CX015-0130; CX015-0153; CX015-0205; CX015-0239, R-IDEA-42228 |
| R8-040 | MG-092 | Audio evaluation | extends MG-092 Audio evaluation | engineering-only | 2 | RR17-0002, codex-wave-010:127 |
| R8-041 | MG-093 | Blind listening evaluation | extends MG-093 Blind listening evaluation | engineering-only | 1 | RR07-0012 |
| R8-042 | MG-094 | Personal preference learning | extends MG-094 Personal preference learning | engineering-only | 1 | CX016-0077 |
| R8-043 | MG-097 | Synth preview abstraction | extends MG-097 Synth preview abstraction | engineering-only | 2 | CX007-0047, CX016-0149 |
| R8-044 | MG-099 | Qt audio playback | extends MG-099 Qt audio playback | engineering-only | 2 | RR16-0001; RR20-0001, RR17-0003 |
| R8-045 | MG-101 | MIDI export package | extends MG-101 MIDI export package | engineering-only | 3 | CX008-0113, CX015-0028, CX015-0376 |
| R8-046 | MG-102 | MusicXML export | extends MG-102 MusicXML export (part 1 of 2) | shared | 5 | CX007-0027, CX015-0262, CX015-0263; R-IDEA-12005, E-IDEA-0009, R-IDEA-7333:res1 |
| R8-047 | MG-102 | MusicXML export | extends MG-102 MusicXML export (part 2 of 2) | shared | 4 | R-IDEA-7399:res2, R-IDEA-7478:res2, R-IDEA-7510:res1, codex-wave-009:311 |
| R8-048 | MG-105 | Batch export and library | extends MG-105 Batch export and library | engineering-only | 1 | CX015-0296; CX015-0297; CX015-0298 |
| R8-049 | MG-106 | Reproducibility manifest | [privacy/provider/consent/spend] extends MG-106 Reproducibility manifest | engineering-only | 1 | CX014-0210 |
| R8-050 | MG-106 | Reproducibility manifest | extends MG-106 Reproducibility manifest | engineering-only | 2 | CX014-0172, CX014-0223 |
| R8-051 | MG-113 | Selective regeneration | extends MG-113 Selective regeneration | research-only | 1 | R-IDEA-41630 |
| R8-052 | MG-116 | Job manager | extends MG-116 Job manager | engineering-only | 4 | CX008-0084, CX014-0110, CX015-0178, RR05-0056 |
| R8-053 | MG-119 | Accessibility and polish | extends MG-119 Accessibility and polish | engineering-only | 1 | CX016-0146 |
| R8-054 | MG-121 | Command line | extends MG-121 Command line | engineering-only | 2 | CX015-0402, CX016-0068; CX017-0008; CX017-0009; CX017-0010 |
| R8-055 | MG-122 | Session resilience | extends MG-122 Session resilience | engineering-only | 1 | RR28-0004 |
| R8-056 | MG-123 | Windows deployment | extends MG-123 Windows deployment | engineering-only | 1 | CX011-0055 |
| R8-057 | MG-124 | Performance and memory | extends MG-124 Performance and memory | engineering-only | 2 | CX015-0146; CX015-0212; CX016-0147, CX016-0243 |
| R8-058 | MG-126 | User documentation | extends MG-126 User documentation | engineering-only | 1 | CX016-0063 |
| R8-059 | MG-133 | License release audit | extends MG-133 License release audit | research-only | 1 | R-IDEA-30375 |
| R8-060 | MG-137 | Baseline evidence reconciliation | extends MG-137 Baseline evidence reconciliation | engineering-only | 1 | CX016-0048 |
| R8-061 | MG-139 | Provider networking policy | [privacy/provider/consent/spend] extends MG-139 Provider networking policy | engineering-only | 2 | P-E-0182, RR20-0008 |
| R8-062 | MG-139 | Provider networking policy | extends MG-139 Provider networking policy | research-only | 1 | R-IDEA-7764 |
| R8-063 | MG-143 | Revised architecture contracts | extends MG-143 Revised architecture contracts | shared | 2 | CX016-0067; CX016-0072, R-IDEA-6110 |
| R8-064 | MG-147 | MGL design contract | extends MG-147 MGL design contract | research-only | 1 | R-IDEA-6420 |
| R8-065 | MG-150 | Semantic validation | [privacy/provider/consent/spend] extends MG-150 Semantic validation | research-only | 1 | R-IDEA-6218 |
| R8-066 | MG-152 | Harmony language | extends MG-152 Harmony language | engineering-only | 1 | CX008-0077 |
| R8-067 | MG-155 | Exact note directives | extends MG-155 Exact note directives | engineering-only | 1 | CX008-0064 |
| R8-068 | MG-156 | Canonical formatter | extends MG-156 Canonical formatter | engineering-only | 1 | CX015-0149; R-IDEA-12004 |
| R8-069 | MG-157 | MGL compiler | extends MG-157 MGL compiler | research-only | 1 | R-IDEA-11512; R-IDEA-11712; R-IDEA-20707:child; R-IDEA-22056:child |
| R8-070 | MG-158 | MGL decompiler | extends MG-158 MGL decompiler | research-only | 1 | R-IDEA-41407:res1 |
| R8-071 | MG-159 | MGL patches | extends MG-159 MGL patches | research-only | 1 | R-IDEA-41627 |
| R8-072 | MG-160 | MGL preview and dry run | extends MG-160 MGL preview and dry run | engineering-only | 2 | CX008-0204, CX015-0189 |
| R8-073 | MG-161 | MGL CLI | extends MG-161 MGL CLI | shared | 2 | CX015-0027; CX015-0139; CX015-0190; CX016-0065; CX016-0066, R-IDEA-6426 |
| R8-074 | MG-162 | MGL studio editor | extends MG-162 MGL studio editor | engineering-only | 2 | CX015-0422; CX015-0452, RR27-0007 |
| R8-075 | MG-166 | MGL robustness | extends MG-166 MGL robustness | engineering-only | 2 | P-E-0058, RR12-0027 |
| R8-076 | MG-169 | Secure API credentials | [privacy/provider/consent/spend] extends MG-169 Secure API credentials | engineering-only | 1 | CX016-0242 |
| R8-077 | MG-171 | Network consent | [privacy/provider/consent/spend] extends MG-171 Network consent | engineering-only | 2 | CX008-0241, CX015-0132 |
| R8-078 | MG-173 | Structured outputs | extends MG-173 Structured outputs | shared | 2 | CX008-0222, R-IDEA-41602 |
| R8-079 | MG-175 | Streaming and cancellation | extends MG-175 Streaming and cancellation | engineering-only | 2 | CX005-0013, CX008-0224 |
| R8-080 | MG-176 | Cost and rate budget | [privacy/provider/consent/spend] extends MG-176 Cost and rate budget | research-only | 1 | R-IDEA-21960:child |
| R8-081 | MG-177 | Provider resilience | [privacy/provider/consent/spend] extends MG-177 Provider resilience | research-only | 1 | R-IDEA-41653 |
| R8-082 | MG-178 | Local Qwen / LM Studio | [privacy/provider/consent/spend] extends MG-178 Local Qwen / LM Studio | engineering-only | 1 | CX016-0157 |
| R8-083 | MG-179 | Privacy and retention | [privacy/provider/consent/spend] extends MG-179 Privacy and retention | shared | 3 | CX015-0103, R-IDEA-30350, R-IDEA-30726 |
| R8-084 | MG-180 | Session audit and replay | [privacy/provider/consent/spend] extends MG-180 Session audit and replay | research-only | 1 | R-IDEA-41649 |
| R8-085 | MG-180 | Session audit and replay | extends MG-180 Session audit and replay | engineering-only | 1 | CX008-0111 |
| R8-086 | MG-182 | MCP protocol research | extends MG-182 MCP protocol research | engineering-only | 1 | CX008-0232 |
| R8-087 | MG-186 | Read-only inspection tools | extends MG-186 Read-only inspection tools | engineering-only | 1 | CX016-0080 |
| R8-088 | MG-187 | Generator tools | extends MG-187 Generator tools | engineering-only | 1 | CX008-0193 |
| R8-089 | MG-188 | Harmony tools | extends MG-188 Harmony tools | engineering-only | 2 | CX008-0075, CX016-0115 |
| R8-090 | MG-192 | Evaluation tools | extends MG-192 Evaluation tools | shared | 2 | CX008-0074, R-IDEA-6405 |
| R8-091 | MG-193 | Evolution tools | extends MG-193 Evolution tools | engineering-only | 1 | P-E-0163; RR19-0004 |
| R8-092 | MG-194 | Transactional edit tools | extends MG-194 Transactional edit tools | engineering-only | 1 | CX007-0062 |
| R8-093 | MG-196 | MCP permissions | extends MG-196 MCP permissions | engineering-only | 1 | codex-wave-009:237 |
| R8-094 | MG-198 | MCP host configuration | [privacy/provider/consent/spend] extends MG-198 MCP host configuration | engineering-only | 1 | CX016-0156 |
| R8-095 | MG-198 | MCP host configuration | extends MG-198 MCP host configuration | shared | 3 | codex-wave-009:107, NA-0448, NA-0507 |
| R8-096 | MG-201 | MCP end-to-end | extends MG-201 MCP end-to-end | engineering-only | 2 | P-E-0143, codex-wave-009:106 |
| R8-097 | MG-205 | Melody specialist | extends MG-205 Melody specialist | engineering-only | 1 | CX008-0085 |
| R8-098 | MG-207 | Rhythm specialist | extends MG-207 Rhythm specialist | engineering-only | 1 | CX008-0178 |
| R8-099 | MG-208 | Bass specialist | extends MG-208 Bass specialist | engineering-only | 2 | CX008-0054, RR02-0003 |
| R8-100 | MG-209 | Percussion specialist | extends MG-209 Percussion specialist | engineering-only | 1 | CX008-0088 |
| R8-101 | MG-211 | Orchestrator role | extends MG-211 Orchestrator role | engineering-only | 1 | CX008-0145 |
| R8-102 | MG-213 | Transition specialist | extends MG-213 Transition specialist | engineering-only | 2 | CX008-0092, CX016-0076 |
| R8-103 | MG-214 | Form specialist | extends MG-214 Form specialist | engineering-only | 2 | CX008-0065, P-E-0154; RR19-0006 |
| R8-104 | MG-215 | Genre specialist | extends MG-215 Genre specialist | engineering-only | 1 | CX008-0163 |
| R8-105 | MG-216 | Independent critic | extends MG-216 Independent critic | research-only | 1 | R-IDEA-6580 |
| R8-106 | MG-219 | Critique iteration | extends MG-219 Critique iteration | shared | 3 | CX008-0090, R-B-0010, R-IDEA-41631 |
| R8-107 | MG-220 | Context compression | [privacy/provider/consent/spend] extends MG-220 Context compression | engineering-only | 1 | CX015-0100 |
| R8-108 | MG-220 | Context compression | extends MG-220 Context compression | engineering-only | 3 | CX008-0056, CX008-0138, CX015-0256 |
| R8-109 | MG-221 | Composer session UI | extends MG-221 Composer session UI | engineering-only | 1 | CX015-0118 |
| R8-110 | MG-222 | Constrained melody search | extends MG-222 Constrained melody search | research-only | 1 | R-IDEA-40403 |
| R8-111 | MG-223 | Motivic transformation library | extends MG-223 Motivic transformation library | research-only | 1 | R-IDEA-40402 |
| R8-112 | MG-224 | Phrase architecture | extends MG-224 Phrase architecture | engineering-only | 1 | CX008-0162 |
| R8-113 | MG-226 | Voice-leading optimization | extends MG-226 Voice-leading optimization | engineering-only | 1 | CX008-0159 |
| R8-114 | MG-228 | Tonal motion | extends MG-228 Tonal motion | research-only | 1 | R-IDEA-40410 |
| R8-115 | MG-231 | Rhythm grammar | extends MG-231 Rhythm grammar | engineering-only | 1 | CX008-0173 |
| R8-116 | MG-233 | Percussion composition | extends MG-233 Percussion composition | research-only | 1 | R-IDEA-40406 |
| R8-117 | MG-234 | Bass interaction | extends MG-234 Bass interaction | research-only | 1 | R-IDEA-40405 |
| R8-118 | MG-237 | Integer sequence research | extends MG-237 Integer sequence research | research-only | 1 | R-IDEA-40408 |
| R8-119 | MG-239 | Reaction-diffusion and automata | extends MG-239 Reaction-diffusion and automata | engineering-only | 1 | CX008-0208 |
| R8-120 | MG-243 | Minimalism and phase | extends MG-243 Minimalism and phase | shared | 2 | CX008-0213, R-IDEA-40409 |
| R8-121 | MG-244 | Algorithmic form | extends MG-244 Algorithmic form | engineering-only | 1 | CX016-0129 |
| R8-122 | MG-245 | Narrative energy planning | extends MG-245 Narrative energy planning | engineering-only | 4 | CX008-0152, CX011-0045, CX011-0075, R-B-0001; R-B-0002; R-G-0006 |
| R8-123 | MG-246 | Orchestration textures | extends MG-246 Orchestration textures | engineering-only | 1 | CX008-0214 |
| R8-124 | MG-248 | Expression generation | extends MG-248 Expression generation | shared | 2 | CX008-0175, R-IDEA-40411 |
| R8-125 | MG-251 | Arrangement template catalog | extends MG-251 Arrangement template catalog | research-only | 1 | R-IDEA-41669:res1 |
| R8-126 | MG-252 | Catalog integration | extends MG-252 Catalog integration | research-only | 1 | R-IDEA-6117 |
| R8-127 | MG-253 | Multi-seed semantic diversity | extends MG-253 Multi-seed semantic diversity | engineering-only | 1 | CX015-0095 |
| R8-128 | MG-255 | Generator discovery lab | extends MG-255 Generator discovery lab | engineering-only | 3 | CX008-0007/b1, CX008-0011/b1, CX008-0042/b1 |
| R8-129 | MG-256 | Generator UX | extends MG-256 Generator UX | shared | 4 | R-IDEA-31354, RR07-0003, codex-wave-009:26, codex-wave-009:33 |
| R8-130 | MG-257 | Metric baseline audit | extends MG-257 Metric baseline audit | research-only | 1 | R-IDEA-6118 |
| R8-131 | MG-258 | Pitch statistics | extends MG-258 Pitch statistics | engineering-only | 4 | CX008-0095, CX013-0023, CX015-0013, CX015-0393 |
| R8-132 | MG-259 | Interval descriptors | extends MG-259 Interval descriptors | engineering-only | 4 | CX007-0040; CX008-0030, CX008-0033, CX008-0147, CX013-0007 |
| R8-133 | MG-260 | Harmonic descriptors | extends MG-260 Harmonic descriptors | engineering-only | 1 | CX008-0121 |
| R8-134 | MG-261 | Voice-leading descriptors | extends MG-261 Voice-leading descriptors | shared | 7 | CX008-0062, CX013-0071, CX013-0314, CX015-0198, CX015-0252, NA-0923 ... |
| R8-135 | MG-262 | Tonal tension descriptors | extends MG-262 Tonal tension descriptors | engineering-only | 3 | CX008-0158, CX013-0012, CX013-0058 |
| R8-136 | MG-263 | Rhythmic descriptors | extends MG-263 Rhythmic descriptors | engineering-only | 2 | CX008-0006; CX008-0018; CX008-0044, CX013-0038 |
| R8-137 | MG-264 | Cross-track groove descriptors | extends MG-264 Cross-track groove descriptors | shared | 4 | CX008-0167, CX015-0219, R-IDEA-41672, NA-0939 |
| R8-138 | MG-266 | Form and recurrence metrics | extends MG-266 Form and recurrence metrics (part 1 of 2) | engineering-only | 5 | CX013-0010, CX013-0014, CX013-0279, CX013-0301, CX014-0193 |
| R8-139 | MG-266 | Form and recurrence metrics | extends MG-266 Form and recurrence metrics (part 2 of 2) | shared | 4 | CX015-0183, R-IDEA-30378, R-IDEA-41607, R-IDEA-41609 |
| R8-140 | MG-267 | Development metrics | extends MG-267 Development metrics | engineering-only | 3 | CX007-0043, CX012-0189, E-IDEA-0032 |
| R8-141 | MG-269 | Audio preview descriptors | extends MG-269 Audio preview descriptors | shared | 6 | codex-wave-009:287, NA-0723, NA-0912, NA-0913, NA-0914, NA-0915 |
| R8-142 | MG-270 | Originality and diversity | extends MG-270 Originality and diversity | engineering-only | 1 | CX008-0180 |
| R8-143 | MG-272 | Metric localization | extends MG-272 Metric localization | engineering-only | 6 | CX008-0063, CX013-0005, CX013-0048, CX014-0006, CX014-0108, RR12-0009 |
| R8-144 | MG-273 | Metric calibration | extends MG-273 Metric calibration | engineering-only | 2 | CX008-0040, CX016-0338 |
| R8-145 | MG-274 | Multiobjective ranking | extends MG-274 Multiobjective ranking | shared | 4 | CX016-0094, CX016-0271; CX016-0327, R-IDEA-41663, R-IDEA-41664 |
| R8-146 | MG-279 | Diversity search | extends MG-279 Diversity search | research-only | 1 | R-IDEA-41666 |
| R8-147 | MG-287 | Metric validity study | extends MG-287 Metric validity study | engineering-only | 3 | CX013-0016, CX013-0017, CX013-0031 |
| R8-148 | MG-288 | Musical regression library | extends MG-288 Musical regression library | engineering-only | 1 | CX016-0096 |
| R8-149 | MG-292 | Provider studio UX | extends MG-292 Provider studio UX | engineering-only | 1 | CX008-0099 |
| R8-150 | MG-293 | Composer workbench | extends MG-293 Composer workbench | shared | 4 | CX014-0107, RR28-0003, NA-0026, NA-0598 |
| R8-151 | MG-294 | Instrument preview | extends MG-294 Instrument preview | engineering-only | 2 | CX014-0023, CX016-0047 |
| R8-152 | MG-295 | MIDI production enhancements | extends MG-295 MIDI production enhancements | research-only | 1 | R-IDEA-41638 |
| R8-153 | MG-296 | VisualCore/projectM interchange | extends MG-296 VisualCore/projectM interchange | shared | 2 | CX015-0277, NA-0589 |
| R8-154 | MG-302 | Baseline UX inventory | extends MG-302 Baseline UX inventory | engineering-only | 2 | CX015-0276, CX015-0280; CX015-0281 |
| R8-155 | MG-303 | Task analysis | extends MG-303 Task analysis | engineering-only | 1 | CX008-0181 |
| R8-156 | MG-307 | Music co-creation research | extends MG-307 Music co-creation research | engineering-only | 1 | CX015-0249 |
| R8-157 | MG-308 | Accessibility research | extends MG-308 Accessibility research | engineering-only | 1 | codex-wave-009:142; codex-wave-009:143 |
| R8-158 | MG-309 | Information architecture | extends MG-309 Information architecture | engineering-only | 2 | CX013-0113, CX014-0133 |
| R8-159 | MG-311 | Wireframes | extends MG-311 Wireframes | engineering-only | 2 | CX014-0149, CX014-0150 |
| R8-160 | MG-312 | Design system | extends MG-312 Design system | engineering-only | 1 | CX013-0098 |
| R8-161 | MG-313 | Error and trust language | extends MG-313 Error and trust language | engineering-only | 2 | codex-wave-009:184, codex-wave-009:185 |
| R8-162 | MG-322 | Workspace service API | extends MG-322 Workspace service API | shared | 7 | CX015-0044, CX017-0007, P-E-0205, NA-0489, NA-0490, NA-0548 ... |
| R8-163 | MG-323 | SQLite adapter | extends MG-323 SQLite adapter | engineering-only | 1 | codex-wave-009:244 |
| R8-164 | MG-324 | Single writer queue | extends MG-324 Single writer queue | engineering-only | 1 | CX013-0123 |
| R8-165 | MG-325 | Per-project locking | extends MG-325 Per-project locking | engineering-only | 1 | CX013-0122 |
| R8-166 | MG-326 | Read models | extends MG-326 Read models | engineering-only | 1 | CX008-0049 |
| R8-167 | MG-327 | Document bridge | extends MG-327 Document bridge | engineering-only | 2 | codex-wave-009:276, codex-wave-009:277 |
| R8-168 | MG-328 | MGL bridge | extends MG-328 MGL bridge | engineering-only | 1 | CX013-0206 |
| R8-169 | MG-330 | Composer session bridge | extends MG-330 Composer session bridge | engineering-only | 2 | CX015-0098, RR06-0013 |
| R8-170 | MG-331 | MCP bridge | [privacy/provider/consent/spend] extends MG-331 MCP bridge | engineering-only | 1 | CX016-0070 |
| R8-171 | MG-331 | MCP bridge | extends MG-331 MCP bridge | engineering-only | 1 | CX008-0050 |
| R8-172 | MG-333 | Legacy import | extends MG-333 Legacy import | engineering-only | 1 | RR16-0005 |
| R8-173 | MG-334 | Library integration | extends MG-334 Library integration | engineering-only | 1 | CX011-0052 |
| R8-174 | MG-338 | Atomic revision commit | extends MG-338 Atomic revision commit | engineering-only | 1 | CX013-0137 |
| R8-175 | MG-339 | Durable proposal receipt | extends MG-339 Durable proposal receipt | engineering-only | 2 | CX012-0241, CX013-0158 |
| R8-176 | MG-340 | Request intent journal | [privacy/provider/consent/spend] extends MG-340 Request intent journal | engineering-only | 2 | CX016-0231; CX016-0232; CX016-0291, codex-wave-009:297 |
| R8-177 | MG-340 | Request intent journal | extends MG-340 Request intent journal | engineering-only | 1 | P-E-0166; RR19-0009 |
| R8-178 | MG-341 | In-flight uncertainty | [privacy/provider/consent/spend] extends MG-341 In-flight uncertainty | shared | 3 | CX014-0009, R-IDEA-30735, codex-wave-009:283 |
| R8-179 | MG-341 | In-flight uncertainty | extends MG-341 In-flight uncertainty | engineering-only | 3 | CX005-0004; CX008-0047; CX008-0183, CX013-0144, CX017-0011 |
| R8-180 | MG-342 | Manual edit autosave | extends MG-342 Manual edit autosave | engineering-only | 1 | CX013-0141 |
| R8-181 | MG-343 | Periodic checkpoint | extends MG-343 Periodic checkpoint | engineering-only | 2 | CX013-0142, codex-wave-009:358; codex-wave-009:359 |
| R8-182 | MG-345 | Graceful shutdown | extends MG-345 Graceful shutdown | engineering-only | 5 | CX008-0105, CX014-0097, CX014-0138, RR05-0055, codex-wave-009:122 |
| R8-183 | MG-346 | Startup recovery | extends MG-346 Startup recovery | engineering-only | 1 | CX015-0126 |
| R8-184 | MG-347 | Backup creation | extends MG-347 Backup creation | engineering-only | 2 | CX015-0275, CX016-0125; CX016-0126 |
| R8-185 | MG-348 | Backup scheduling | extends MG-348 Backup scheduling | engineering-only | 2 | codex-wave-009:130, codex-wave-009:154 |
| R8-186 | MG-350 | Disk failure handling | extends MG-350 Disk failure handling | shared | 2 | CX015-0274, R-IDEA-42010 |
| R8-187 | MG-351 | Power-loss testing | extends MG-351 Power-loss testing | research-only | 1 | R-IDEA-30719 |
| R8-188 | MG-353 | Portable archive | extends MG-353 Portable archive | shared | 3 | R-IDEA-41423:res2, R-IDEA-7506, codex-wave-009:460; codex-wave-010:123 |
| R8-189 | MG-356 | Persistence end-to-end | extends MG-356 Persistence end-to-end | engineering-only | 1 | CX015-0007 |
| R8-190 | MG-359 | Session lifecycle | extends MG-359 Session lifecycle | engineering-only | 1 | CX013-0207 |
| R8-191 | MG-361 | Role context | extends MG-361 Role context | engineering-only | 2 | CX015-0111, codex-wave-009:313 |
| R8-192 | MG-362 | Structured result ingestion | extends MG-362 Structured result ingestion | engineering-only | 2 | CX007-0225, P-E-0081 |
| R8-193 | MG-364 | Dependency invalidation | extends MG-364 Dependency invalidation | research-only | 1 | R-IDEA-41411 |
| R8-194 | MG-365 | Conflict resolution | extends MG-365 Conflict resolution | shared | 2 | CX008-0053, R-IDEA-41625 |
| R8-195 | MG-367 | Guided mode | extends MG-367 Guided mode | engineering-only | 2 | codex-wave-009:394, codex-wave-009:395 |
| R8-196 | MG-371 | Cancellation semantics | extends MG-371 Cancellation semantics | engineering-only | 1 | CX012-0134 |
| R8-197 | MG-372 | Retry policy | [privacy/provider/consent/spend] extends MG-372 Retry policy | engineering-only | 1 | codex-wave-009:433; codex-wave-009:435 |
| R8-198 | MG-373 | Parallel role execution | extends MG-373 Parallel role execution | research-only | 1 | R-IDEA-30720 |
| R8-199 | MG-374 | Critique revision loop | extends MG-374 Critique revision loop | shared | 8 | CX007-0041, CX013-0305, P-E-0177, R-IDEA-41613, R-IDEA-41626, R-IDEA-41658 ... |
| R8-200 | MG-377 | Revision graph | extends MG-377 Revision graph | shared | 2 | CX013-0172, R-IDEA-41642 |
| R8-201 | MG-379 | Persistent undo | extends MG-379 Persistent undo | engineering-only | 2 | CX013-0114, CX013-0286 |
| R8-202 | MG-380 | Named versions | extends MG-380 Named versions | engineering-only | 1 | CX013-0175 |
| R8-203 | MG-383 | Version diff | extends MG-383 Version diff | shared | 3 | CX014-0002, CX015-0196, R-IDEA-41685:res1 |
| R8-204 | MG-384 | Selective merge | extends MG-384 Selective merge | engineering-only | 1 | CX016-0016; CX016-0041 |
| R8-205 | MG-385 | Three-way conflict UI contract | extends MG-385 Three-way conflict UI contract | research-only | 2 | R-IDEA-41643, R-IDEA-42209 |
| R8-206 | MG-386 | Revision restore | extends MG-386 Revision restore | engineering-only | 2 | CX013-0308, CX014-0153 |
| R8-207 | MG-388 | Candidate promotion | [privacy/provider/consent/spend] extends MG-388 Candidate promotion | engineering-only | 1 | CX017-0005; CX017-0013 |
| R8-208 | MG-388 | Candidate promotion | extends MG-388 Candidate promotion | engineering-only | 2 | CX007-0002, CX015-0184 |
| R8-209 | MG-391 | History integration | extends MG-391 History integration | engineering-only | 2 | CX013-0081, CX015-0037 |
| R8-210 | MG-393 | Workspace switcher | extends MG-393 Workspace switcher | engineering-only | 1 | CX014-0103 |
| R8-211 | MG-394 | Simple mode | extends MG-394 Simple mode | engineering-only | 1 | CX014-0140 |
| R8-212 | MG-395 | Professional mode | extends MG-395 Professional mode | engineering-only | 1 | CX014-0074 |
| R8-213 | MG-396 | Global transport | extends MG-396 Global transport | engineering-only | 4 | CX012-0126, codex-wave-009:252, codex-wave-009:392, codex-wave-009:393 |
| R8-214 | MG-398 | Context inspector | extends MG-398 Context inspector | engineering-only | 2 | CX007-0183, CX008-0109 |
| R8-215 | MG-400 | Progress and notifications | extends MG-400 Progress and notifications | engineering-only | 1 | CX008-0234 |
| R8-216 | MG-402 | Responsive layout | extends MG-402 Responsive layout | engineering-only | 2 | CX014-0119, CX014-0147 |
| R8-217 | MG-403 | Theme tokens | extends MG-403 Theme tokens | shared | 4 | CX013-0086, RR05-0007, NA-0835, NA-0836 |
| R8-218 | MG-404 | Session view restore | extends MG-404 Session view restore | engineering-only | 1 | codex-wave-009:125 |
| R8-219 | MG-406 | Shell integration | extends MG-406 Shell integration | shared | 3 | CX014-0129, codex-wave-009:457, NA-0622 |
| R8-220 | MG-409 | Track layer model | extends MG-409 Track layer model | engineering-only | 1 | codex-wave-009:131 |
| R8-221 | MG-418 | Zoom and pan | extends MG-418 Zoom and pan | engineering-only | 1 | codex-wave-009:271 |
| R8-222 | MG-421 | Move and resize | extends MG-421 Move and resize | engineering-only | 1 | codex-wave-009:141 |
| R8-223 | MG-424 | Expression lanes | extends MG-424 Expression lanes | engineering-only | 1 | CX015-0026 |
| R8-224 | MG-425 | Scale and chord guides | extends MG-425 Scale and chord guides | engineering-only | 1 | CX013-0052 |
| R8-225 | MG-427 | Proposal overlay | extends MG-427 Proposal overlay | engineering-only | 1 | codex-wave-009:377 |
| R8-226 | MG-429 | Rendering acceleration | extends MG-429 Rendering acceleration | engineering-only | 2 | RR17-0004, RR20-0005 |
| R8-227 | MG-430 | Large-score indexing | extends MG-430 Large-score indexing | engineering-only | 1 | CX013-0083 |
| R8-228 | MG-431 | Piano roll integration gate | extends MG-431 Piano roll integration gate | engineering-only | 1 | CX015-0106 |
| R8-229 | MG-440 | Motif lane | extends MG-440 Motif lane | engineering-only | 1 | CX007-0166 |
| R8-230 | MG-441 | Energy curve | extends MG-441 Energy curve (part 1 of 2) | engineering-only | 6 | CX008-0103, CX008-0216, CX012-0019, CX013-0047, CX013-0196, CX015-0005 |
| R8-231 | MG-441 | Energy curve | extends MG-441 Energy curve (part 2 of 2) | engineering-only | 6 | CX015-0094, CX015-0121; CX015-0228, CX015-0439, RR02-0004, RR11-0013, RR11-0015 |
| R8-232 | MG-442 | Arrangement templates | extends MG-442 Arrangement templates | engineering-only | 1 | RR15-0014 |
| R8-233 | MG-443 | Region locks | extends MG-443 Region locks | engineering-only | 1 | CX015-0022 |
| R8-234 | MG-444 | Agent overlay | extends MG-444 Agent overlay | engineering-only | 3 | R-C-0022, codex-wave-009:138, codex-wave-010:107 |
| R8-235 | MG-445 | Timeline comparison | extends MG-445 Timeline comparison | engineering-only | 1 | CX015-0440 |
| R8-236 | MG-446 | Arrangement integration | extends MG-446 Arrangement integration | engineering-only | 1 | codex-wave-009:351 |
| R8-237 | MG-447 | Natural-language brief | extends MG-447 Natural-language brief | engineering-only | 1 | CX014-0159 |
| R8-238 | MG-449 | Prompt templates | [privacy/provider/consent/spend] extends MG-449 Prompt templates | engineering-only | 1 | CX013-0204 |
| R8-239 | MG-451 | Plan card | extends MG-451 Plan card | engineering-only | 1 | codex-wave-010:80 |
| R8-240 | MG-452 | Plan editing | extends MG-452 Plan editing | engineering-only | 1 | codex-wave-010:132 |
| R8-241 | MG-453 | Region instructions | extends MG-453 Region instructions | engineering-only | 1 | CX014-0160 |
| R8-242 | MG-455 | Proposal detail | [privacy/provider/consent/spend] extends MG-455 Proposal detail | engineering-only | 2 | CX013-0112, RR05-0022 |
| R8-243 | MG-455 | Proposal detail | extends MG-455 Proposal detail | engineering-only | 1 | codex-wave-010:85 |
| R8-244 | MG-457 | Candidate generation UI | extends MG-457 Candidate generation UI | engineering-only | 1 | CX015-0396 |
| R8-245 | MG-461 | Provider handoff UI | extends MG-461 Provider handoff UI | engineering-only | 1 | CX015-0116 |
| R8-246 | MG-462 | Offline fallback choice | [privacy/provider/consent/spend] extends MG-462 Offline fallback choice | engineering-only | 2 | E-IDEA-0002, RR11-0043 |
| R8-247 | MG-463 | Cost and token view | [privacy/provider/consent/spend] extends MG-463 Cost and token view | shared | 2 | CX014-0043, R-IDEA-41651:res1 |
| R8-248 | MG-463 | Cost and token view | extends MG-463 Cost and token view | research-only | 1 | R-IDEA-30351 |
| R8-249 | MG-465 | Composer accessibility | extends MG-465 Composer accessibility | engineering-only | 1 | codex-wave-009:146 |
| R8-250 | MG-468 | Role task cards | [privacy/provider/consent/spend] extends MG-468 Role task cards | engineering-only | 1 | RR05-0045 |
| R8-251 | MG-468 | Role task cards | extends MG-468 Role task cards | engineering-only | 2 | CX013-0218, codex-wave-010:101 |
| R8-252 | MG-471 | Provenance badges | extends MG-471 Provenance badges | shared | 7 | CX005-0001, CX007-0026, R-IDEA-30372, R-IDEA-30579, R-IDEA-41307:res1, R-IDEA-41685:res2 ... |
| R8-253 | MG-472 | Agent findings view | extends MG-472 Agent findings view | engineering-only | 1 | CX013-0222 |
| R8-254 | MG-475 | Agent result summaries | extends MG-475 Agent result summaries | engineering-only | 1 | codex-wave-010:84; codex-wave-010:110; codex-wave-010:130 |
| R8-255 | MG-484 | Role routing | [privacy/provider/consent/spend] extends MG-484 Role routing | engineering-only | 3 | CX007-0204, P-E-0167; RR19-0013, R-B-0015 |
| R8-256 | MG-485 | Provider budget ledger | extends MG-485 Provider budget ledger | research-only | 2 | R-IDEA-41654, R-IDEA-7537:res1 |
| R8-257 | MG-486 | Consent gate | [privacy/provider/consent/spend] extends MG-486 Consent gate | research-only | 1 | R-IDEA-41357:res1 |
| R8-258 | MG-487 | Payload inspector | [privacy/provider/consent/spend] extends MG-487 Payload inspector | engineering-only | 1 | CX011-0054 |
| R8-259 | MG-487 | Payload inspector | extends MG-487 Payload inspector | research-only | 1 | R-IDEA-41645 |
| R8-260 | MG-488 | Context minimization | extends MG-488 Context minimization | research-only | 1 | R-IDEA-30725 |
| R8-261 | MG-489 | Provider response isolation | [privacy/provider/consent/spend] extends MG-489 Provider response isolation | research-only | 1 | R-IDEA-41647 |
| R8-262 | MG-490 | Audit persistence | [privacy/provider/consent/spend] extends MG-490 Audit persistence | engineering-only | 2 | CX008-0238, CX016-0219 |
| R8-263 | MG-491 | Optional encrypted transcripts | extends MG-491 Optional encrypted transcripts | research-only | 1 | R-IDEA-41648 |
| R8-264 | MG-492 | Transcript controls | [privacy/provider/consent/spend] extends MG-492 Transcript controls | engineering-only | 1 | codex-wave-009:286 |
| R8-265 | MG-494 | Resume/retry routing | extends MG-494 Resume/retry routing | shared | 3 | CX015-0175, P-E-0020, R-IDEA-41629 |
| R8-266 | MG-495 | Provider privacy review | [privacy/provider/consent/spend] extends MG-495 Provider privacy review | engineering-only | 3 | CX008-0229, CX014-0078, RR05-0053 |
| R8-267 | MG-495 | Provider privacy review | extends MG-495 Provider privacy review | research-only | 1 | R-IDEA-41646:res1 |
| R8-268 | MG-496 | Provider integration gate | [privacy/provider/consent/spend] extends MG-496 Provider integration gate | research-only | 1 | R-IDEA-6453 |
| R8-269 | MG-497 | Candidate browser | extends MG-497 Candidate browser | engineering-only | 1 | codex-wave-010:124 |
| R8-270 | MG-498 | Before/after note diff | extends MG-498 Before/after note diff | engineering-only | 1 | CX016-0095 |
| R8-271 | MG-499 | Side-by-side roll | extends MG-499 Side-by-side roll | engineering-only | 1 | CX014-0192 |
| R8-272 | MG-500 | A/B playback | extends MG-500 A/B playback | engineering-only | 1 | RR04-0002 |
| R8-273 | MG-504 | Preference feedback | extends MG-504 Preference feedback | engineering-only | 1 | CX014-0008 |
| R8-274 | MG-505 | Revision request | extends MG-505 Revision request | engineering-only | 1 | CX015-0024 |
| R8-275 | MG-506 | Variant ranking | extends MG-506 Variant ranking | engineering-only | 1 | CX014-0010 |
| R8-276 | MG-512 | Transport state | extends MG-512 Transport state | engineering-only | 1 | codex-wave-009:251 |
| R8-277 | MG-513 | Tempo and meter playback | extends MG-513 Tempo and meter playback | engineering-only | 1 | CX017-0016 |
| R8-278 | MG-514 | Instrument preview selector | extends MG-514 Instrument preview selector | engineering-only | 3 | CX014-0052, RR05-0049, codex-wave-009:255 |
| R8-279 | MG-515 | Instrument browser | extends MG-515 Instrument browser | engineering-only | 1 | CX008-0001 |
| R8-280 | MG-516 | Track mixer | extends MG-516 Track mixer | engineering-only | 1 | CX014-0020 |
| R8-281 | MG-521 | MIDI input | extends MG-521 MIDI input | engineering-only | 3 | RR16-0002, RR17-0008, RR20-0002 |
| R8-282 | MG-527 | Keyboard action map | extends MG-527 Keyboard action map | engineering-only | 2 | CX014-0042, codex-wave-009:193 |
| R8-283 | MG-528 | Focus traversal | extends MG-528 Focus traversal | shared | 3 | CX015-0271, NA-0459, NA-0518 |
| R8-284 | MG-533 | Contrast validation | extends MG-533 Contrast validation | shared | 5 | RR17-0007, codex-wave-009:175; codex-wave-009:176; codex-wave-009:403, lead:lead GUI-1, NA-0824, NA-0825 |
| R8-285 | MG-534 | DPI scaling | extends MG-534 DPI scaling | engineering-only | 2 | CX015-0109, codex-wave-009:116; codex-wave-009:405 |
| R8-286 | MG-538 | Shortcut help | extends MG-538 Shortcut help | engineering-only | 1 | CX015-0113 |
| R8-287 | MG-540 | Manual accessibility review | extends MG-540 Manual accessibility review | shared | 2 | RR04-0019, NA-0594 |
| R8-288 | MG-542 | Performance baseline | extends MG-542 Performance baseline | engineering-only | 1 | codex-wave-009:439 |
| R8-289 | MG-545 | Interaction latency | [privacy/provider/consent/spend] extends MG-545 Interaction latency | engineering-only | 1 | codex-wave-009:228 |
| R8-290 | MG-545 | Interaction latency | extends MG-545 Interaction latency | engineering-only | 2 | CX014-0070, codex-wave-009:229; codex-wave-009:230 |
| R8-291 | MG-548 | Memory budgets | extends MG-548 Memory budgets | engineering-only | 1 | CX008-0055 |
| R8-292 | MG-551 | Performance gate | extends MG-551 Performance gate | engineering-only | 1 | CX007-0049 |
| R8-293 | MG-552 | Task success harness | extends MG-552 Task success harness (first song from a clean install) | engineering-only | 1 | RR04-0001 |
| R8-294 | MG-553 | New user workflow | extends MG-553 New user workflow | engineering-only | 2 | CX008-0132, CX015-0279 |
| R8-295 | MG-554 | Professional workflow | extends MG-554 Professional workflow | engineering-only | 1 | codex-wave-010:175 |
| R8-296 | MG-555 | Guided workflow | extends MG-555 Guided workflow | engineering-only | 1 | CX008-0009 |
| R8-297 | MG-559 | Crash after dispatch | [privacy/provider/consent/spend] extends MG-559 Crash after dispatch | research-only | 1 | R-IDEA-22514:child; R-IDEA-22603:child |
| R8-298 | MG-559 | Crash after dispatch | extends MG-559 Crash after dispatch | engineering-only | 1 | E-IDEA-0013 |
| R8-299 | MG-567 | Archive portability test | extends MG-567 Archive portability test | research-only | 2 | R-IDEA-30545, R-IDEA-41423:res1 |
| R8-300 | MG-584 | Information architecture | extends MG-584 Information architecture | engineering-only | 1 | CX015-0115 |
| R8-301 | MG-585 | Online-offer default policy | [privacy/provider/consent/spend] extends MG-585 Online-offer default policy | engineering-only | 1 | RR06-0011 |
| R8-302 | MG-586 | Start screen | extends MG-586 Start screen (reopen a workspace missing from recents, by path) | engineering-only | 1 | P-E-0138 |
| R8-303 | MG-587 | One-step Claude connect | [privacy/provider/consent/spend] extends MG-587 One-step Claude connect | engineering-only | 2 | P-E-0139, RR07-0006 |
| R8-304 | MG-588 | Automatic provider parameters | [privacy/provider/consent/spend] extends MG-588 Automatic provider parameters | engineering-only | 1 | RR12-0017 |
| R8-305 | MG-588 | Automatic provider parameters | extends MG-588 Automatic provider parameters | engineering-only | 1 | CX016-0182 |
| R8-306 | MG-589 | Local model auto-detect | [privacy/provider/consent/spend] extends MG-589 Local model auto-detect | engineering-only | 2 | CX015-0101, CX015-0176 |
| R8-307 | MG-590 | Connection status and fallback | [privacy/provider/consent/spend] extends MG-590 Connection status and fallback | engineering-only | 1 | P-E-0077 |
| R8-308 | MG-590 | Connection status and fallback | extends MG-590 Connection status and fallback | engineering-only | 1 | codex-wave-010:176 |
| R8-309 | MG-594 | Contextual AI actions | extends MG-594 Contextual AI actions | shared | 2 | R-IDEA-30714, RR07-0005 |
| R8-310 | MG-595 | AI activity view | [privacy/provider/consent/spend] extends MG-595 AI activity view | engineering-only | 1 | R-B-0040 |
| R8-311 | MG-596 | Main window layout redesign | extends MG-596 Main window layout redesign | shared | 5 | RR07-0009; RR07-0010, NA-0461, NA-0520, NA-0826, NA-0833 |
| R8-312 | MG-599 | Panel help and empty states | extends MG-599 Panel help and empty states | shared | 5 | CX015-0105, RR07-0011, NA-0827, NA-0828, NA-0834 |
| R8-313 | MG-607 | Real provider connect check | extends MG-607 Real provider connect check | research-only | 1 | R-IDEA-31333 |
| R8-314 | MG-608 | Round 4 accessibility gate | extends MG-608 Round 4 accessibility gate | shared | 7 | P-E-0003, NA-0483, NA-0485, NA-0498, NA-0542, NA-0544 ... |
| R8-315 | MG-611 | Role tool sets and tool-use prompting | extends MG-611 Role tool sets and tool-use prompting | shared | 2 | CX015-0088, R-IDEA-7766 |
| R8-316 | MG-615 | Theme recurrence for MGL songs | extends MG-615 Theme recurrence for MGL songs | shared | 5 | CX012-0002, CX013-0013, CX013-0049, R-IDEA-21204:child, RR11-0016 |
| R8-317 | MG-617 | Whole-melody metrics | extends MG-617 Whole-melody metrics | shared | 3 | CX015-0264, CX016-0123; CX016-0331, R-IDEA-7334 |
| R8-318 | MG-619 | MGL plan lint | extends MG-619 MGL plan lint | shared | 3 | CX007-0129, P-E-0062, R-IDEA-7414:res1 |
| R8-319 | MG-620 | Harmony-aware themes | extends MG-620 Harmony-aware themes | shared | 4 | CX007-0132, P-E-0145; RR19-0005, codex-wave-010:215, NA-0625 |
| R8-320 | MG-622 | Anti-gaming guards | extends MG-622 Anti-gaming guards | shared | 3 | CX008-0023, R-IDEA-30739, R-IDEA-7544:res1 |
| R8-321 | MG-623 | Song-level metrics | extends MG-623 Song-level metrics | shared | 5 | CX016-0051, R-B-0014, codex-wave-009:103, codex-wave-010:216, NA-0934 |
| R8-322 | MG-624 | Refused plan retention | extends MG-624 Refused plan retention | shared | 3 | CX007-0009; CX007-0202; CX008-0210, R-IDEA-7426:res1, R-IDEA-7872 |
| R8-323 | MG-625 | Prompt kit in the product | [privacy/provider/consent/spend] extends MG-625 Prompt kit in the product | engineering-only | 1 | codex-wave-010:221 |
| R8-324 | MG-625 | Prompt kit in the product | extends MG-625 Prompt kit in the product (part 1 of 2) | research-only | 6 | R-IDEA-22054:child, R-IDEA-31335, R-IDEA-31344, R-IDEA-44116, R-IDEA-44220, NA-0691 |
| R8-325 | MG-625 | Prompt kit in the product | extends MG-625 Prompt kit in the product (part 2 of 2) | shared | 4 | R-IDEA-6603, R-IDEA-6609, codex-wave-009:20, codex-wave-010:205 |
| R8-326 | MG-629 | Album layer | extends MG-629 Album layer | shared | 4 | CX008-0140, R-IDEA-31328, R-IDEA-31331, NA-0054 |
| R8-327 | MG-631 | Two-order LLM judge | extends MG-631 Two-order LLM judge | shared | 2 | CX016-0079, NA-0695 |
| R8-328 | MG-632 | Owner preference loop | extends MG-632 Owner preference loop | shared | 3 | CX008-0189, CX015-0354, R-IDEA-42233 |
| R8-329 | MG-633 | Provider batch campaigns | extends MG-633 Provider batch campaigns | research-only | 4 | R-IDEA-31332, R-IDEA-31340, NA-0050, NA-0052 |
| R8-330 | MG-634 | Prompt aliases and analysis profiles | extends MG-634 Prompt aliases and analysis profiles | shared | 5 | P-E-0203, R-IDEA-41028, R-IDEA-41701, R-IDEA-7326, R-IDEA-7860 |
| R8-331 | MG-635 | Genre presets | extends MG-635 Genre presets | research-only | 2 | R-IDEA-7471:res2, R-IDEA-7517:res2 |
| R8-332 | MG-636 | Engine robustness per section | extends MG-636 Engine robustness per section | research-only | 5 | R-IDEA-30941, R-IDEA-6474:res1, R-IDEA-6475:res1, R-IDEA-7800, NA-0685 |
| R8-333 | MG-637 | Plan directive realization | extends MG-637 Plan directive realization | shared | 5 | CX007-0185, CX007-0186, R-IDEA-30404, R-IDEA-30903, R-IDEA-7330:res1 |
| R8-334 | MG-638 | Whole-mix register planner | extends MG-638 Whole-mix register planner | shared | 2 | R-IDEA-12001, codex-wave-009:15 |
| R8-335 | MG-640 | Song and album guide | extends MG-640 Song and album guide | engineering-only | 1 | CX015-0316 |
| R8-336 | MG-645 | Build provenance in manifests and per-revision engine version | extends MG-645 Build provenance in manifests and per-revision engine version | research-only | 7 | R-IDEA-41011, R-IDEA-41016, R-IDEA-4149, R-IDEA-41689:res1, R-IDEA-42030, R-IDEA-7781 ... |
| R8-337 | MG-646 | Per-metric validity record (MetricCard data) | extends MG-646 Per-metric validity record (MetricCard data) | shared | 4 | R-IDEA-30536, R-IDEA-7136:res1, RR10-0047, NA-0896 |
| R8-338 | MG-647 | Objective-conflict diagnostic, Chebyshev ranking and unknown policy | extends MG-647 Objective-conflict diagnostic, Chebyshev ranking and unknown policy (part 1 of 2) | shared | 6 | CX005-0006, CX007-0100, R-IDEA-23407, R-IDEA-23500, R-IDEA-30327, R-IDEA-30805 |
| R8-339 | MG-647 | Objective-conflict diagnostic, Chebyshev ranking and unknown policy | extends MG-647 Objective-conflict diagnostic, Chebyshev ranking and unknown policy (part 2 of 2) | research-only | 6 | R-IDEA-30917, R-IDEA-31025, R-IDEA-40220, R-IDEA-41319, R-IDEA-7027, R-IDEA-7772 |
| R8-340 | MG-648 | Package export fidelity report | extends MG-648 Package export fidelity report (part 1 of 2) | shared | 5 | CX007-0240, CX013-0335/b1, R-IDEA-11724; R-IDEA-22501:child, R-IDEA-20712:child; R-IDEA-22336:child, R-IDEA-22500:child |
| R8-341 | MG-648 | Package export fidelity report | extends MG-648 Package export fidelity report (part 2 of 2) | research-only | 5 | R-IDEA-30362, R-IDEA-30761, R-IDEA-40212, R-IDEA-4144, R-IDEA-7025 |
| R8-342 | MG-650 | Claims-code alignment: README, guides and spec text | extends MG-650 Claims-code alignment: README, guides and spec text | research-only | 1 | R-IDEA-40253 |
| R8-343 | MG-653 | Parameter integrity: density, energy and integer checks | extends MG-653 Parameter integrity: density, energy and integer checks (part 1 of 2) | shared | 8 | CX002-0016, CX014-0278/b-lead; CX015-0245; CX016-0001; CX016-0100, R-IDEA-11637:res1; R-IDEA-21304:child; R-IDEA-22052:child, R-IDEA-11637:res2; R-IDEA-22415:child, R-IDEA-12030, R-IDEA-30746 ... |
| R8-344 | MG-653 | Parameter integrity: density, energy and integer checks | extends MG-653 Parameter integrity: density, energy and integer checks (part 2 of 2) | shared | 8 | R-IDEA-41402:res1, R-IDEA-41402:res2, R-IDEA-41406, R-IDEA-6643, R-IDEA-7376:res2, R-IDEA-7801 ... |
| R8-345 | MG-654 | CLI and MCP promote and merge | extends MG-654 CLI and MCP promote and merge | shared | 7 | CX013-0089, R-IDEA-31917, R-IDEA-32014, R-IDEA-7433:copy2; R-IDEA-11603:res1; R-IDEA-20702:child, R-IDEA-7503, RR05-0009 ... |
| R8-346 | MG-655 | Note-level section locks and declared scope | extends MG-655 Note-level section locks and declared scope | research-only | 5 | R-IDEA-22007:child; R-IDEA-22330:child; R-IDEA-22717, R-IDEA-32011, R-IDEA-40809, R-IDEA-41636, R-IDEA-7367 |
| R8-347 | MG-657 | Pinned model id in audit and run records | [privacy/provider/consent/spend] extends MG-657 Pinned model id in audit and run records | research-only | 1 | R-IDEA-7768 |
| R8-348 | MG-657 | Pinned model id in audit and run records | extends MG-657 Pinned model id in audit and run records | research-only | 8 | R-IDEA-30341, R-IDEA-30552, R-IDEA-30915, R-IDEA-31028, R-IDEA-40214, R-IDEA-40912 ... |
| R8-349 | MG-658 | Test hardening: Round 5 requirements without a direct test | extends MG-658 Test hardening: Round 5 requirements without a direct test | engineering-only | 1 | CX015-0031 |
| R8-350 | MG-660 | Tool-result redaction and loopback-bind check | [privacy/provider/consent/spend] extends MG-660 Tool-result redaction and loopback-bind check | research-only | 4 | R-IDEA-22507, R-IDEA-23202, R-IDEA-30324, R-IDEA-32010 |
| R8-351 | MG-660 | Tool-result redaction and loopback-bind check | extends MG-660 Tool-result redaction and loopback-bind check | research-only | 7 | R-IDEA-23200, R-IDEA-30547, R-IDEA-30724, R-IDEA-40917, R-IDEA-7339, R-IDEA-7700 ... |
| R8-352 | MG-661 | Human-referenced bands and style-band diagnosis | extends MG-661 Human-referenced bands and style-band diagnosis | shared | 4 | CX002-0015, R-IDEA-13134, R-IDEA-41659, R-IDEA-7471:res1 |
| R8-353 | MG-663 | Citation integrity check in the release | extends MG-663 Citation integrity check in the release | research-only | 2 | R-IDEA-42100, R-IDEA-7003 |
| R8-354 | MG-664 | Recorded-plan corpus loader and source census | extends MG-664 Recorded-plan corpus loader and source census | research-only | 2 | R-IDEA-4006, R-IDEA-40250 |
| R8-355 | MG-665 | Lossless decompile of same-pitch overlapping notes | extends MG-665 Lossless decompile of same-pitch overlapping notes | engineering-only | 2 | CX007-0008, P-E-0061 |
| R8-356 | MG-666 | Preregistered experiment runner | extends MG-666 Preregistered experiment runner | shared | 7 | R-IDEA-30335, R-IDEA-32001, R-IDEA-32185, R-IDEA-32186, R-IDEA-4009, R-IDEA-7724 ... |
| R8-357 | MG-667 | Registry-wide metric report engine and seed variance | [privacy/provider/consent/spend] extends MG-667 Registry-wide metric report engine and seed variance | research-only | 1 | R-IDEA-7754 |
| R8-358 | MG-667 | Registry-wide metric report engine and seed variance | extends MG-667 Registry-wide metric report engine and seed variance | shared | 8 | R-IDEA-22736, R-IDEA-30563, R-IDEA-30800, R-IDEA-31904, R-IDEA-40204, R-IDEA-4126 ... |
| R8-359 | MG-668 | Adherence instrument in the studio CLI and MCP | extends MG-668 Adherence instrument in the studio CLI and MCP | shared | 7 | CX007-0007, R-IDEA-30768, R-IDEA-30769, R-IDEA-30835, R-IDEA-30936, RR12-0023 ... |
| R8-360 | MG-669 | Originality screen as a product command | extends MG-669 Originality screen as a product command (part 1 of 2) | shared | 6 | , P-E-0172; RR19-0022, R-IDEA-22303:child, R-IDEA-22537:child, R-IDEA-30580, R-IDEA-30932 |
| R8-361 | MG-669 | Originality screen as a product command | extends MG-669 Originality screen as a product command (part 2 of 2) | research-only | 5 | R-IDEA-31907, R-IDEA-41324, R-IDEA-41354:res1, R-IDEA-41354:res2, R-IDEA-7336 |
| R8-362 | MG-670 | Plan replay and reproduce for MGL songs | extends MG-670 Plan replay and reproduce for MGL songs | shared | 7 | CX002-0020, CX007-0219, CX008-0127, R-IDEA-22806, R-IDEA-31210, R-IDEA-40208 ... |
| R8-363 | MG-671 | Recurrence ceilings and guards on campaigns | extends MG-671 Recurrence ceilings and guards on campaigns (part 1 of 2) | research-only | 6 | R-IDEA-30371, R-IDEA-30510, R-IDEA-30744, R-IDEA-41006, R-IDEA-41608, R-IDEA-41662 |
| R8-364 | MG-671 | Recurrence ceilings and guards on campaigns | extends MG-671 Recurrence ceilings and guards on campaigns (part 2 of 2) | research-only | 5 | R-IDEA-7411:res1, R-IDEA-7467, R-IDEA-7552:res1, R-IDEA-7777, R-IDEA-7813 |
| R8-365 | MG-672 | Stored Round 5 critique subset read through the R6-220 corpus loader | extends MG-672 Stored Round 5 critique subset read through the R6-220 corpus loader | research-only | 1 | R-IDEA-31946 |
| R8-366 | MG-673 | TENSION and CADENCE realisation | extends MG-673 TENSION and CADENCE realisation (part 1 of 2) | shared | 6 | CX012-0216, R-IDEA-11217, R-IDEA-11709, R-IDEA-30515, R-IDEA-31671, R-IDEA-31912 |
| R8-367 | MG-673 | TENSION and CADENCE realisation | extends MG-673 TENSION and CADENCE realisation (part 2 of 2) | research-only | 5 | R-IDEA-41005, R-IDEA-41610, R-IDEA-41612, R-IDEA-42218, R-IDEA-7472 |
| R8-368 | MG-674 | Brief-constraint re-check gate | [privacy/provider/consent/spend] extends MG-674 Brief-constraint re-check gate | shared | 2 | P-E-0159; RR19-0010, R-IDEA-40205 |
| R8-369 | MG-674 | Brief-constraint re-check gate | extends MG-674 Brief-constraint re-check gate (part 1 of 2) | research-only | 8 | R-IDEA-11708, R-IDEA-30500, R-IDEA-30534, R-IDEA-30700, R-IDEA-30713, R-IDEA-40820 ... |
| R8-370 | MG-674 | Brief-constraint re-check gate | extends MG-674 Brief-constraint re-check gate (part 2 of 2) | research-only | 5 | R-IDEA-4140, R-IDEA-7404:res1, R-IDEA-7496:res1, R-IDEA-7751, R-IDEA-7751:copy2 |
| R8-371 | MG-675 | Planted-transform suite | extends MG-675 Planted-transform suite | research-only | 4 | R-IDEA-32005, R-IDEA-32236, R-IDEA-40206, NA-0740 |
| R8-372 | MG-676 | Archive data-only renders and cross-version fixture | extends MG-676 Archive data-only renders and cross-version fixture | research-only | 5 | R-IDEA-13121, R-IDEA-30722, R-IDEA-31687, R-IDEA-31916, R-IDEA-7439:res1 |
| R8-373 | MG-677 | Audit telemetry fields and audit export | [privacy/provider/consent/spend] extends MG-677 Audit telemetry fields and audit export | research-only | 2 | R-IDEA-30323, R-IDEA-7531:res1 |
| R8-374 | MG-677 | Audit telemetry fields and audit export | extends MG-677 Audit telemetry fields and audit export | research-only | 7 | R-IDEA-13126, R-IDEA-30381, R-IDEA-30551, R-IDEA-30729, R-IDEA-32009, R-IDEA-7366 ... |
| R8-375 | MG-678 | Requested-form completion check, cap-hit counters and retry alignment | [privacy/provider/consent/spend] extends MG-678 Requested-form completion check, cap-hit counters and retry alignment | research-only | 1 | R-IDEA-30734 |
| R8-376 | MG-678 | Requested-form completion check, cap-hit counters and retry alignment | extends MG-678 Requested-form completion check, cap-hit counters and retry alignment | research-only | 8 | R-IDEA-13131, R-IDEA-30736, R-IDEA-40916, R-IDEA-40918, R-IDEA-4158, R-IDEA-42373 ... |
| R8-377 | MG-679 | Evidence bridge to the paper | extends MG-679 Evidence bridge to the paper | research-only | 1 | R-IDEA-31933 |
| R8-378 | MG-680 | Development detector | extends MG-680 Development detector | shared | 4 | R-IDEA-30706, R-IDEA-31914, R-IDEA-7466, codex-wave-010:199 |
| R8-379 | MG-681 | Seeded-fault song set and answer key | [privacy/provider/consent/spend] extends MG-681 Seeded-fault song set and answer key | research-only | 1 | R-IDEA-31920 |
| R8-380 | MG-681 | Seeded-fault song set and answer key | extends MG-681 Seeded-fault song set and answer key | engineering-only | 1 | CX016-0027 |
| R8-381 | MG-682 | Located repair and resample strategies for the loop | extends MG-682 Located repair and resample strategies for the loop | shared | 4 | CX007-0018, R-IDEA-30310, R-IDEA-31815, R-IDEA-7373:res1 |
| R8-382 | MG-683 | Round 6 scripted journeys | extends MG-683 Round 6 scripted journeys | research-only | 1 | R-IDEA-31924 |
| R8-383 | MG-684 | Machine-readable command catalog from the registration table | extends MG-684 Machine-readable command catalog from the registration table | engineering-only | 1 | CX008-0124 |
| R8-384 | MG-685 | Provider, consent and budget commands (offline default, mock and replay) | [privacy/provider/consent/spend] extends MG-685 Provider, consent and budget commands (offline default, mock and replay) | research-only | 1 | R-IDEA-31926 |
| R8-385 | MG-685 | Provider, consent and budget commands (offline default, mock and replay) | extends MG-685 Provider, consent and budget commands (offline default, mock and replay) | research-only | 1 | R-IDEA-40612 |
| R8-386 | MG-686 | Plan edit and MGL apply commands | extends MG-686 Plan edit and MGL apply commands | research-only | 2 | R-IDEA-32030, R-IDEA-40511 |
| R8-387 | MG-687 | All-voices fingerprints and inner-voice motif search | extends MG-687 All-voices fingerprints and inner-voice motif search | engineering-only | 4 | CX007-0133, CX007-0148, CX007-0207, CX012-0004 |
| R8-388 | MG-688 | Role task and proposal commands | extends MG-688 Role task and proposal commands | shared | 4 | CX007-0258, CX015-0140, R-IDEA-41037, NA-0652 |
| R8-389 | MG-689 | Edit-op and lock commands | extends MG-689 Edit-op and lock commands | shared | 2 | CX015-0056, R-IDEA-30801 |
| R8-390 | MG-690 | Branch, promote, merge, restore and history commands | extends MG-690 Branch, promote, merge, restore and history commands | research-only | 1 | R-IDEA-40510 |
| R8-391 | MG-691 | Album, export, analyze and metrics commands on workspace revisions | extends MG-691 Album, export, analyze and metrics commands on workspace revisions | research-only | 2 | R-IDEA-7020, R-IDEA-7377 |
| R8-392 | MG-692 | Tool contract audit: strict schemas and per-role subsets | extends MG-692 Tool contract audit: strict schemas and per-role subsets | research-only | 2 | R-IDEA-32015, R-IDEA-6374 |
| R8-393 | MG-693 | Operator guide for research sessions (written contract, no enforcement) | extends MG-693 Operator guide for research sessions (written contract, no enforcement) | research-only | 1 | R-IDEA-31955 |
| R8-394 | MG-695 | Album checks: palette, signature, arc baseline and order profiles | extends MG-695 Album checks: palette, signature, arc baseline and order profiles | research-only | 3 | R-IDEA-13142, R-IDEA-31922, R-IDEA-41008 |
| R8-395 | MG-696 | Headless AI song flow command | extends MG-696 Headless AI song flow command | research-only | 1 | R-IDEA-31211 |
| R8-396 | MG-697 | Batch and script mode with transactional execution and transcript | extends MG-697 Batch and script mode with transactional execution and transcript | research-only | 1 | R-IDEA-31357 |
| R8-397 | MG-698 | Property-based schema fuzzing with an independent oracle | extends MG-698 Property-based schema fuzzing with an independent oracle | engineering-only | 1 | CX015-0085 |
| R8-398 | MG-699 | Propose-only enforcement probes | extends MG-699 Propose-only enforcement probes | research-only | 1 | R-IDEA-40232 |
| R8-399 | MG-701 | Frozen critique statement generator for checker validation | extends MG-701 Frozen critique statement generator for checker validation | engineering-only | 1 | CX015-0148 |
| R8-400 | MG-702 | Album arc check command and order-profile catalogue | extends MG-702 Album arc check command and order-profile catalogue | shared | 5 | CX007-0012, CX016-0003, R-IDEA-41038, R-IDEA-6605, NA-0653 |
| R8-401 | MG-703 | Album motif map with chance baseline | extends MG-703 Album motif map with chance baseline | shared | 4 | CX014-0171, CX014-0246, R-IDEA-40230, R-IDEA-41044 |
| R8-402 | MG-704 | Tool-call budget and loop-limit probes | extends MG-704 Tool-call budget and loop-limit probes | research-only | 3 | R-IDEA-42354:res1, R-IDEA-42355:res1, R-IDEA-42374:res1 |
| R8-403 | MG-705 | Power and MDE calculator in the one stats package | extends MG-705 Power and MDE calculator in the one stats package | research-only | 2 | R-IDEA-31939, R-IDEA-32016 |
| R8-404 | MG-706 | Automatic preregistration-deviation report | extends MG-706 Automatic preregistration-deviation report | research-only | 2 | R-IDEA-30208, R-IDEA-42722:res1 |
| R8-405 | MG-707 | Metamorphic relation library | extends MG-707 Metamorphic relation library | research-only | 2 | R-IDEA-31941, R-IDEA-32017 |
| R8-406 | MG-708 | Equivalence testing (TOST) and null-result wording guard | extends MG-708 Equivalence testing (TOST) and null-result wording guard | research-only | 2 | R-IDEA-40234, NA-0388 |
| R8-407 | MG-710 | Effect sizes with cluster bootstrap, BCa and Newcombe intervals | extends MG-710 Effect sizes with cluster bootstrap, BCa and Newcombe intervals | research-only | 3 | R-IDEA-31940, R-IDEA-7869, NA-0681 |
| R8-408 | MG-711 | Property-based harness with seeded generation and shrinking | extends MG-711 Property-based harness with seeded generation and shrinking | research-only | 1 | R-IDEA-40236 |
| R8-409 | MG-713 | Deterministic brief paraphrase templates | extends MG-713 Deterministic brief paraphrase templates | research-only | 2 | R-IDEA-30824, R-IDEA-31942 |
| R8-410 | MG-715 | Engine, analyzer and export metamorphic suite | extends MG-715 Engine, analyzer and export metamorphic suite | engineering-only | 1 | E-IDEA-0010 |
| R8-411 | MG-716 | Brief-perturbation robustness harness on the plan path | extends MG-716 Brief-perturbation robustness harness on the plan path | shared | 5 | CX011-0050, CX016-0117, R-IDEA-30555, R-IDEA-7449, NA-0572 |
| R8-412 | MG-717 | Graded construct planting classes in the one planted-fixture generator (level set frozen by hash) | extends MG-717 Graded construct planting classes in the one planted-fixture generator (level set frozen by hash) | research-only | 1 | R-IDEA-32018 |
| R8-413 | MG-719 | Headless performance benchmark suite for engines, analysis and the song pipeline | extends MG-719 Headless performance benchmark suite for engines, analysis and the song pipeline | research-only | 1 | R-IDEA-31944 |
| R8-414 | MG-720 | Lab command surface for library-only capabilities | extends MG-720 Lab command surface for library-only capabilities | engineering-only | 1 | CX015-0370 |
| R8-415 | MG-723 | Critique statement splitter with a recall test on real stored text | extends MG-723 Critique statement splitter with a recall test on real stored text | research-only | 1 | R-IDEA-31945 |
| R8-416 | MG-724 | Machine-readable MGL text grammar generated from the parser | extends MG-724 Machine-readable MGL text grammar generated from the parser | research-only | 3 | R-IDEA-32021, R-IDEA-40244, R-IDEA-7369 |
| R8-417 | MG-725 | Frozen theory definitions spec and constructed labelled fixtures | extends MG-725 Frozen theory definitions spec and constructed labelled fixtures | shared | 4 | CX015-0032, CX015-0199, CX015-0200, R-IDEA-42208 |
| R8-418 | MG-729 | Operator wrapper: convenience entry point for recorded runs | [privacy/provider/consent/spend] extends MG-729 Operator wrapper: convenience entry point for recorded runs | engineering-only | 1 | CX015-0227 |
| R8-419 | MG-729 | Operator wrapper: convenience entry point for recorded runs | extends MG-729 Operator wrapper: convenience entry point for recorded runs | research-only | 1 | R-IDEA-31956 |
| R8-420 | MG-732 | CLI-GUI service-seam parity map, golden tests and repeat identity | extends MG-732 CLI-GUI service-seam parity map, golden tests and repeat identity | research-only | 1 | R-IDEA-31931 |
| R8-421 | MG-733 | Metric documentation cards | extends MG-733 Metric documentation cards | shared | 6 | CX013-0015, R-IDEA-40238, R-IDEA-7550:res1, R-IDEA-7554:res1, NA-0918, NA-0941 |
| R8-422 | MG-735 | Diagnostic code registry and diagnostic-quality census | extends MG-735 Diagnostic code registry and diagnostic-quality census | shared | 3 | RR11-0036, NA-0874, NA-0876 |
| R8-423 | MG-736 | Single key-estimate module with shipped and notes-only modes | extends MG-736 Single key-estimate module with shipped and notes-only modes | shared | 3 | CX012-0023, R-IDEA-30711, RR13-0006 |
| R8-424 | MG-737 | Operator transcript as hash-chained evidence | extends MG-737 Operator transcript as hash-chained evidence | shared | 3 | CX015-0225, CX015-0226, NA-0861 |
| R8-425 | MG-739 | LLM-plan diagnostic taxonomy from stored Round 5 attempts | extends MG-739 LLM-plan diagnostic taxonomy from stored Round 5 attempts | engineering-only | 1 | CX015-0207 |
| R8-426 | MG-740 | Deterministic agent-free operator replay | extends MG-740 Deterministic agent-free operator replay | shared | 2 | CX007-0034, R-IDEA-40817 |
| R8-427 | MG-742 | Located voice-leading checkers | extends MG-742 Located voice-leading checkers | shared | 4 | CX013-0068, CX013-0070, R-IDEA-40933, NA-0706 |
| R8-428 | MG-743 | Near-duplicate representations in the shared detector library | extends MG-743 Near-duplicate representations in the shared detector library | shared | 5 | CX008-0024/b1, CX008-0035/b1, R-IDEA-30741, R-IDEA-41012, codex-wave-010:203 |
| R8-429 | MG-744 | Prompt key-parser fix merge (pre-freeze parser input) | extends MG-744 Prompt key-parser fix merge (pre-freeze parser input) | shared | 3 | CX016-0006, R-IDEA-32002, R-IDEA-4172 |
| R8-430 | MG-745 | Semantic merge check | extends MG-745 Semantic merge check | research-only | 3 | R-IDEA-7432:res1, R-IDEA-7499:res1, NA-0567 |
| R8-431 | MG-746 | Album near-duplicate guard with intended-reuse exemption | extends MG-746 Album near-duplicate guard with intended-reuse exemption | research-only | 4 | R-IDEA-12033, R-IDEA-41683, R-IDEA-42239, NA-0626 |
| R8-432 | MG-747 | Critique-check studio command, MCP tool and commentary guard | extends MG-747 Critique-check studio command, MCP tool and commentary guard | shared | 4 | CX007-0015, R-IDEA-4137, R-IDEA-41624, R-IDEA-41632 |
| R8-433 | MG-748 | Counterfactual planted-fault critique harness | extends MG-748 Counterfactual planted-fault critique harness | shared | 4 | CX008-0126, R-IDEA-41618, R-IDEA-41660, R-IDEA-41670 |
| R8-434 | MG-749 | Explanation consistency across seeds and repeats | extends MG-749 Explanation consistency across seeds and repeats | engineering-only | 1 | CX007-0017 |
| R8-435 | MG-750 | Machine-applicable fixes for the most frequent diagnostics | extends MG-750 Machine-applicable fixes for the most frequent diagnostics | shared | 2 | CX015-0150, R-IDEA-7750 |
| R8-436 | MG-751 | Agent-facing MGL studio commands and grammar bundle | extends MG-751 Agent-facing MGL studio commands and grammar bundle | research-only | 1 | R-IDEA-41405:res1 |
| R8-437 | MG-753 | Located harmony and cadence checkers | extends MG-753 Located harmony and cadence checkers | shared | 3 | CX007-0028, CX015-0186, R-IDEA-42320:res1 |
| R8-438 | MG-756 | Seam metrics (frozen before any boundary-aware engine) | extends MG-756 Seam metrics (frozen before any boundary-aware engine) | shared | 3 | CX015-0195, R-IDEA-31913, R-IDEA-7185 |
| R8-439 | MG-758 | Autonomous production loop controller | extends MG-758 Autonomous production loop controller | research-only | 1 | R-IDEA-40228 |
| R8-440 | MG-759 | Song-to-song key, tempo and seam relations | extends MG-759 Song-to-song key, tempo and seam relations | engineering-only | 3 | CX008-0071, CX008-0072, CX016-0034 |
| R8-441 | MG-760 | Boundary-aware melody engine | extends MG-760 Boundary-aware melody engine | research-only | 3 | R-IDEA-32254:res1, R-IDEA-4118, R-IDEA-7412:res1 |
| R8-442 | MG-761 | Stop rules and anytime-quality curve | [privacy/provider/consent/spend] extends MG-761 Stop rules and anytime-quality curve | research-only | 3 | R-IDEA-30343, R-IDEA-40821, R-IDEA-41024 |
| R8-443 | MG-762 | Decision log and promotion guard | extends MG-762 Decision log and promotion guard | shared | 3 | R-IDEA-31935, R-IDEA-7486:res1, RR21-0006 |
| R8-444 | MG-763 | Fault locator and failure taxonomy | extends MG-763 Fault locator and failure taxonomy | research-only | 4 | R-IDEA-30312, R-IDEA-40823, R-IDEA-7758, NA-0719 |
| R8-445 | MG-764 | Diversity-preserving candidate selection | extends MG-764 Diversity-preserving candidate selection | shared | 4 | CX007-0020, R-IDEA-30533, R-IDEA-40924, R-IDEA-7548:res1 |
| R8-446 | MG-766 | Boundary-aware transition engine | extends MG-766 Boundary-aware transition engine | research-only | 1 | R-IDEA-30707 |
| R8-447 | MG-767 | Studio CLI for autonomous runs | extends MG-767 Studio CLI for autonomous runs | research-only | 1 | R-IDEA-7373:res2 |
| R8-448 | MG-828 | Start-screen connection: explain local detection, cancel restores the offer | extends MG-828 Start-screen connection: explain local detection, cancel restores the offer | research-only | 1 | R-IDEA-40254 |
| R8-449 | MG-830 | MIDI fidelity: markers, key changes and one export report for every MIDI path | extends MG-830 MIDI fidelity: markers, key changes and one export report for every MIDI path (part 1 of 2) | shared | 6 | CX008-0114, CX015-0021, CX016-0083, R-IDEA-11516; R-IDEA-22002:child, R-IDEA-30762, R-IDEA-30910 |
| R8-450 | MG-830 | MIDI fidelity: markers, key changes and one export report for every MIDI path | extends MG-830 MIDI fidelity: markers, key changes and one export report for every MIDI path (part 2 of 2) | research-only | 5 | R-IDEA-7331:res1, R-IDEA-7332:res1, R-IDEA-7399:res1, R-IDEA-7478:res1, R-IDEA-7562:res1 |
| R8-451 | MG-831 | MGL: one validation for CLI and MCP, and a sounding PICKUP | extends MG-831 MGL: one validation for CLI and MCP, and a sounding PICKUP | engineering-only | 1 | CX008-0116 |
| R8-452 | MG-832 | Provider cancel and timeouts: one cancel stops one request, paid answers are kept | extends MG-832 Provider cancel and timeouts: one cancel stops one request, paid answers are kept | shared | 3 | CX008-0118, R-IDEA-7539:res1, codex-wave-009:239 |
| R8-453 | MG-833 | Spend safety: limits, cost panel and request journal on every AI path | extends MG-833 Spend safety: limits, cost panel and request journal on every AI path | research-only | 1 | R-IDEA-30952 |
| R8-454 | MG-834 | Drafts and provenance: promote merges, approvals name their author, compose rounds run | [privacy/provider/consent/spend] extends MG-834 Drafts and provenance: promote merges, approvals name their author, compose rounds run | research-only | 1 | R-IDEA-41356:res1 |
| R8-455 | MG-834 | Drafts and provenance: promote merges, approvals name their author, compose rounds run | extends MG-834 Drafts and provenance: promote merges, approvals name their author, compose rounds run | research-only | 5 | R-IDEA-7398:res2, R-IDEA-7479:res2, R-IDEA-7563:res1, NA-0040, NA-0631 |
| R8-456 | MG-836 | mg_repo_check skeleton, portable helper layer and the first three checks | extends MG-836 mg_repo_check skeleton, portable helper layer and the first three checks | research-only | 1 | R-IDEA-31968 |
| R8-457 | MG-837 | mg_ledger library, validate and the byte-for-byte differential harness | extends MG-837 mg_ledger library, validate and the byte-for-byte differential harness | research-only | 1 | R-IDEA-6003 |
| R8-458 | MG-838 | mg_ledger record, set, extend, wording and lint | extends MG-838 mg_ledger record, set, extend, wording and lint | research-only | 2 | R-IDEA-31326, R-IDEA-6001 |
| R8-459 | MG-840 | mg_ledger bind, premerge, generated files, round bootstrap and the cutover | extends MG-840 mg_ledger bind, premerge, generated files, round bootstrap and the cutover | research-only | 1 | R-IDEA-3232 |
| R8-460 | MG-843 | Independent oracles in C++, part 1: metric families and the independence rule | extends MG-843 Independent oracles in C++, part 1: metric families and the independence rule | research-only | 4 | R-IDEA-30142, R-IDEA-31970, R-IDEA-32063, R-IDEA-7545 |
| R8-461 | MG-844 | Checks batch: UX inventory and capability | extends MG-844 Checks batch: UX inventory and capability | research-only | 1 | R-IDEA-31971 |
| R8-462 | MG-861 | Independent oracles in C++, part 2: SMF reader, tempo map, visual feed and bundle | extends MG-861 Independent oracles in C++, part 2: SMF reader, tempo map, visual feed and bundle | research-only | 1 | R-IDEA-31322 |
| R8-463 | MG-864 | Performance, timing and campaign runners as CMake scripts | extends MG-864 Performance, timing and campaign runners as CMake scripts | research-only | 1 | R-IDEA-6010 |
| R8-464 | MG-865 | DAW import runners and owner device checks as CMake scripts | extends MG-865 DAW import runners and owner device checks as CMake scripts | research-only | 1 | R-IDEA-6622 |
| R8-465 | MG-866 | Round 6 Python test folders to CTest: claims docs, hardening, holdout seal, fixture manifest, style bands | extends MG-866 Round 6 Python test folders to CTest: claims docs, hardening, holdout seal, fixture manifest, style bands | research-only | 2 | R-IDEA-31974, R-IDEA-32068 |
| R8-466 | MG-869 | Close: no Python or PowerShell tooling outside the allowed places, docs switched, wrappers removed | extends MG-869 Close: no Python or PowerShell tooling outside the allowed places, docs switched, wrappers removed | research-only | 1 | R-IDEA-40263 |
| R8-467 | MG-871 | Multi-key Claude credential store and announced key rollover | [privacy/provider/consent/spend] extends MG-871 Multi-key Claude credential store and announced key rollover | research-only | 1 | R-IDEA-7268 |
| R8-468 | MG-871 | Multi-key Claude credential store and announced key rollover | extends MG-871 Multi-key Claude credential store and announced key rollover | research-only | 2 | R-IDEA-42935:res1, R-IDEA-7273:res1 |
| R8-469 | MG-879 | Warnings for implausible SMF values on import (RP-178 F3-09) | extends MG-879 Warnings for implausible SMF values on import (RP-178 F3-09) | shared | 3 | P-E-0035, P-E-0039, R-IDEA-23002 |
| R8-470 | MG-885 | MG-753 quantisation guard checks onsets only (MG-756 red team B2) | extends MG-885 MG-753 quantisation guard checks onsets only (MG-756 red team B2) | engineering-only | 1 | RR11-0028 |
| R8-471 | MG-886 | Offline prose tempo parser reads "beats per minute" and never defaults silently (MG-716 finding) | extends MG-886 Offline prose tempo parser reads "beats per minute" and never defaults silently (MG-716 finding) | research-only | 1 | R-IDEA-5326 |
| R8-472 | MG-890 | sep/1 voice separation in the realised-notes cadence checker (seam deviation 3) | extends MG-890 sep/1 voice separation in the realised-notes cadence checker (seam deviation 3) | engineering-only | 1 | RR13-0005 |
| R8-473 | MG-894 | Section `ENERGY a TO b` ramps note velocities as the MGL grammar says (MG-653 defect) | extends MG-894 Section `ENERGY a TO b` ramps note velocities as the MGL grammar says (MG-653 defect) | research-only | 1 | R-IDEA-41304 |
| R8-474 | MG-898 | Experiment statistics base: portable exp, erfc and lgamma, shortest round-trip floats and the Python Mersenne Twister draw | extends MG-898 Experiment statistics base: portable exp, erfc and lgamma, shortest round-trip floats and the Python Mersenne Twister draw | research-only | 1 | R-IDEA-12044 |
| R8-475 | MG-900 | `studio stats proportion`: Wilson, Clopper-Pearson, exact binomial, rule of three, McNemar, Fisher and Newcombe | extends MG-900 `studio stats proportion`: Wilson, Clopper-Pearson, exact binomial, rule of three, McNemar, Fisher and Newcombe | research-only | 1 | R-IDEA-7156 |
| R8-476 | MG-901 | `studio stats association`: Spearman, Kendall, ICC(1), AUC, Cliff's delta, kappa, cluster mean t, matrices and effective number | extends MG-901 `studio stats association`: Spearman, Kendall, ICC(1), AUC, Cliff's delta, kappa, cluster mean t, matrices and effective number | research-only | 1 | R-IDEA-7194:res1 |
| R8-477 | MG-902 | `studio stats adjust` and `studio stats bootstrap`: Holm and BH families, percentile, cluster and BCa bootstrap | extends MG-902 `studio stats adjust` and `studio stats bootstrap`: Holm and BH families, percentile, cluster and BCa bootstrap | research-only | 1 | R-IDEA-7202:res1 |
| R8-478 | MG-907 | `mg_evidence equiv`: the Track C old-vs-new runner and comparator with the reproduction-rules tolerances | extends MG-907 `mg_evidence equiv`: the Track C old-vs-new runner and comparator with the reproduction-rules tolerances | research-only | 1 | R-IDEA-0022 |
| R8-479 | MG-914 | `mg_evidence freeze check/write`: the freeze.py entry parser, add-only frozen.json and multiplicity registry | extends MG-914 `mg_evidence freeze check/write`: the freeze.py entry parser, add-only frozen.json and multiplicity registry | research-only | 1 | R-IDEA-7096 |
| R8-480 | MG-916 | `mg_evidence build freeze/check`: the MG-769 preconditions, freeze build and record, and the catalog page target | [privacy/provider/consent/spend] extends MG-916 `mg_evidence build freeze/check`: the MG-769 preconditions, freeze build and record, and the catalog page target | research-only | 1 | R-IDEA-7280:res1 |
| R8-481 | MG-916 | `mg_evidence build freeze/check`: the MG-769 preconditions, freeze build and record, and the catalog page target | extends MG-916 `mg_evidence build freeze/check`: the MG-769 preconditions, freeze build and record, and the catalog page target | research-only | 1 | R-IDEA-7280:res2 |
| R8-482 | MG-917 | `studio smf dump`, `studio smf diff` and `studio smf write` | extends MG-917 `studio smf dump`, `studio smf diff` and `studio smf write` | shared | 4 | CX013-0342, R-IDEA-13008, R-IDEA-41640:res1, R-IDEA-41640:res2 |
| R8-483 | MG-920 | `studio analyze form-score`: notes-only segmentation and the form score | extends MG-920 `studio analyze form-score`: notes-only segmentation and the form score | engineering-only | 1 | RR13-0011 |
| R8-484 | MG-935 | Migrate E43 known-groups and graded sensitivity to the CLI with its equivalence proof | extends MG-935 Migrate E43 known-groups and graded sensitivity to the CLI with its equivalence proof | research-only | 1 | R-IDEA-7196 |
| R8-485 | MG-947 | Migrate E13 telemetry census and E60 stale-base refusal census and E14 mocked provider fault grid to the CLI with their equivalence proofs | extends MG-947 Migrate E13 telemetry census and E60 stale-base refusal census and E14 mocked provider fault grid to the CLI with their equivalence proofs | research-only | 1 | R-IDEA-0055 |
| R8-486 | MG-950 | `mg_evidence run-all`: the evidence.py run-all driver with its stage journal and --resume | extends MG-950 `mg_evidence run-all`: the evidence.py run-all driver with its stage journal and --resume | shared | 2 | R-IDEA-41335:res2, lead:run-all-no-new-cli-run |
| R8-487 | MG-952 | `mg_evidence run` rendering: result.md, the wording guard, the deviation report and the manifest | extends MG-952 `mg_evidence run` rendering: result.md, the wording guard, the deviation report and the manifest | research-only | 1 | R-IDEA-7151 |
| R8-488 | MG-954 | `mg_evidence reproduce`: re-run everything on a build and compare | extends MG-954 `mg_evidence reproduce`: re-run everything on a build and compare | research-only | 1 | R-IDEA-13003 |
| R8-489 | MG-956 | `mg_evidence op plan/run/studio/status`: the operator argv template table and secret-argument refusal | [privacy/provider/consent/spend] extends MG-956 `mg_evidence op plan/run/studio/status`: the operator argv template table and secret-argument refusal | research-only | 1 | R-IDEA-42359:res1 |
| R8-490 | MG-956 | `mg_evidence op plan/run/studio/status`: the operator argv template table and secret-argument refusal | extends MG-956 `mg_evidence op plan/run/studio/status`: the operator argv template table and secret-argument refusal | research-only | 3 | R-IDEA-41335:res1, R-IDEA-42335:res1, R-IDEA-42363:res1 |
| R8-491 | MG-962 | Track C equivalence report and the experiments-path-map rows, committed before any removal | extends MG-962 Track C equivalence report and the experiments-path-map rows, committed before any removal | research-only | 2 | R-IDEA-7153, R-IDEA-7293 |
| R8-492 | MG-965 | Remove the duplicated experiment Python, take stats.py off the run path and add the script-size check | [privacy/provider/consent/spend] extends MG-965 Remove the duplicated experiment Python, take stats.py off the run path and add the script-size check | research-only | 1 | R-IDEA-32263 |
| R8-493 | MG-965 | Remove the duplicated experiment Python, take stats.py off the run path and add the script-size check | extends MG-965 Remove the duplicated experiment Python, take stats.py off the run path and add the script-size check | research-only | 2 | R-IDEA-0032, R-IDEA-0043 |
| R8-494 | MG-975 | Runner failure stand-ins, recorded-input no-peek checks and the fixture regeneration test | extends MG-975 Runner failure stand-ins, recorded-input no-peek checks and the fixture regeneration test | research-only | 1 | R-IDEA-7154 |
| R8-495 | MG-976 | Convert the in-process entry tests e02, e06, e17, e29, e59 and e43 to fixture-fed CTest tests | extends MG-976 Convert the in-process entry tests e02, e06, e17, e29, e59 and e43 to fixture-fed CTest tests | research-only | 1 | R-IDEA-7164 |
| R8-496 | MG-985 | mg_core builds warning-clean with GCC and Clang (generators, analysis, evolution, composer) and cross-platform note identity | extends MG-985 mg_core builds warning-clean with GCC and Clang (generators, analysis, evolution, composer) and cross-platform note identity | research-only | 1 | R-IDEA-31217 |
| R8-497 | MG-989 | Credential store and transcript cipher on Linux, replacing DPAPI there | [privacy/provider/consent/spend] extends MG-989 Credential store and transcript cipher on Linux, replacing DPAPI there | engineering-only | 2 | CX015-0172, RR13-0010 |
| R8-498 | MG-992 | Portable tests: core, cli, research, governance, repo_check and ledger tests | extends MG-992 Portable tests: core, cli, research, governance, repo_check and ledger tests | research-only | 3 | R-IDEA-13015, NA-0446, NA-0505 |
| R8-499 | MG-1000 | F01-a MG-769 pass record check and owner authority matrix | extends MG-1000 F01-a MG-769 pass record check and owner authority matrix | research-only | 5 | R-IDEA-6041, R-IDEA-6042, R-IDEA-6043, R-IDEA-6088, R-IDEA-6089 |
| R8-500 | MG-1005 | F05-a `mg_repo_check test-census` from the ctest json-v1 reader | extends MG-1005 F05-a `mg_repo_check test-census` from the ctest json-v1 reader | research-only | 5 | R-IDEA-6044, R-IDEA-6052, R-IDEA-6053, R-IDEA-6058, R-IDEA-6060 |
| R8-501 | MG-1110 | FB-076 Brief overlap-audit tool (`mg_evidence`, counts only) | extends MG-1110 FB-076 Brief overlap-audit tool (`mg_evidence`, counts only) | shared | 5 | CX012-0050, R-IDEA-11653, NA-0147, NA-0420, NA-0431 |
| R8-502 | MG-1218 | CLI checkpoint and resume | extends MG-1218 CLI checkpoint and resume | research-only | 1 | NA-0342 |
| R8-503 | MG-990 | Sandbox, project lock, MIDI devices and the FluidSynth and projectM loaders on Linux | extends MG-990 Sandbox, project lock, MIDI devices and the FluidSynth and projectM loaders on Linux | research-only | 4 | NA-0445, NA-0488, NA-0504, NA-0547 |
| R8-504 | MG-986 | Platform seam for process, environment and error mode, and src/evolution/campaign.cpp on it | extends MG-986 Platform seam for process, environment and error mode, and src/evolution/campaign.cpp on it | research-only | 6 | NA-0447, NA-0474, NA-0482, NA-0506, NA-0533, NA-0541 |
| R8-505 | MG-983 | Linux configure, build and test presets (GCC and Clang, Ninja, Qt 6 for Linux) | extends MG-983 Linux configure, build and test presets (GCC and Clang, Ninja, Qt 6 for Linux) | research-only | 2 | NA-0449, NA-0508 |
| R8-506 | MG-989 | Credential store and transcript cipher on Linux, replacing DPAPI there | extends MG-989 Credential store and transcript cipher on Linux, replacing DPAPI there | research-only | 8 | NA-0450, NA-0475, NA-0499, NA-0502, NA-0509, NA-0534 ... |
| R8-507 | MG-993 | Linux CI job on dev fixtures, the no-registered-inputs guard, Linux build docs and the Track B runbook | extends MG-993 Linux CI job on dev fixtures, the no-registered-inputs guard, Linux build docs and the Track B runbook | research-only | 4 | NA-0451, NA-0496, NA-0510, NA-0555 |
| R8-508 | MG-337 | Durability policy | extends MG-337 Durability policy | research-only | 2 | NA-0460, NA-0519 |
| R8-509 | MG-564 | Corruption recovery | extends MG-564 Corruption recovery | research-only | 2 | NA-0473, NA-0532 |
| R8-510 | MG-352 | Migration safety | extends MG-352 Migration safety | research-only | 2 | NA-0476, NA-0535 |
| R8-511 | MG-344 | Checkpoint compaction | extends MG-344 Checkpoint compaction | research-only | 2 | NA-0477, NA-0536 |
| R8-512 | MG-991 | Studio hosts, CLI entry points and the studio window (offscreen) on Linux | extends MG-991 Studio hosts, CLI entry points and the studio window (offscreen) on Linux | research-only | 2 | NA-0481, NA-0540 |
| R8-513 | MG-573 | User quickstart | extends MG-573 User quickstart | research-only | 1 | NA-0599 |
| R8-514 | MG-541 | Accessibility gate | extends MG-541 Accessibility gate | research-only | 3 | NA-0601, NA-0603, NA-0610 |
| R8-515 | MG-370 | Pause and resume | [privacy/provider/consent/spend] extends MG-370 Pause and resume | research-only | 1 | NA-0604 |
| R8-516 | MG-598 | Command palette | extends MG-598 Command palette | research-only | 1 | NA-0609 |
| R8-517 | MG-694 | Studio action audit: IA catalogue, legacy commands and experiment instruments | extends MG-694 Studio action audit: IA catalogue, legacy commands and experiment instruments | research-only | 1 | NA-0623 |
| R8-518 | MG-108 | Composition wizard | extends MG-108 Composition wizard | research-only | 1 | NA-0633 |
| R8-519 | MG-374 | Critique revision loop | extends MG-374 Critique revision loop | research-only | 1 | NA-0659 |
| R8-520 | MG-628 | Songwriter guide in role prompts | extends MG-628 Songwriter guide in role prompts | research-only | 1 | NA-0696 |
| R8-521 | MG-892 | `op plan` and `op run` take --clock (MG-740 finding) | extends MG-892 `op plan` and `op run` take --clock (MG-740 finding) | research-only | 1 | NA-0716 |
| R8-522 | MG-282 | Campaign improvements | extends MG-282 Campaign improvements | research-only | 1 | NA-0734 |
| R8-523 | MG-621 | Chord-aware melody engines | extends MG-621 Chord-aware melody engines | research-only | 1 | NA-0792 |
| R8-524 | MG-276 | Evaluation visualization | extends MG-276 Evaluation visualization | research-only | 1 | NA-0829 |
| R8-525 | MG-117 | Model manager | [privacy/provider/consent/spend] extends MG-117 Model manager | research-only | 1 | NA-0832 |
| R8-526 | MG-905 | `studio stats validate`, coverage simulation and the re-binding of every MG-714 and MG-721 method id | extends MG-905 `studio stats validate`, coverage simulation and the re-binding of every MG-714 and MG-721 method id | research-only | 1 | NA-0844 |
| R8-527 | MG-959 | `mg_evidence op new-experiment/freeze` and the reproducibility lint | extends MG-959 `mg_evidence op new-experiment/freeze` and the reproducibility lint | research-only | 1 | NA-0862 |
| R8-528 | MG-883 | Unique workspace event ids for repeated runs with a pinned seed and clock | extends MG-883 Unique workspace event ids for repeated runs with a pinned seed and clock | research-only | 1 | NA-0864 |
## Research C features deduplicated against the capability features

| research cap | title | units | CAP ids |
|---|---|---|---|
| CA-001 | extends PG-27: onset-alignment coordination metric | 1 | CAP-0466 |
| CA-002 | extends PG-40: bounded recurrence and degenerate-loop flag | 1 | CAP-0448 |
| CA-003 | extends PG-24: per-track chord_tone_ratio | 1 | CAP-0457 |
| CA-004 | extends PG-26: long-range structure measure | 2 | CAP-0450 |
| CA-005 | extends PG-17: similarity screen in CLI, MCP and GUI | 1 | CAP-0311 |
| CA-006 | extends PG-40: repetition per role | 1 | CAP-0450 |
| CA-007 | extends PG-19: event-run copy-overlap screen | 2 | CAP-0522 |
| CA-008 | Key estimation and key checks | 8 | CAP-0453, CAP-0456, CAP-0458, CAP-0459, CAP-0469 |
| CA-009 | Cadence and phrase-end diagnostics | 7 | CAP-0408, CAP-0410, CAP-0418, CAP-0420, CAP-0457 |
| CA-010 | Chord-fit metrics | 7 | CAP-0363, CAP-0408, CAP-0456, CAP-0457, CAP-0458, CAP-0464 |
| CA-011 | Metric catalog assumption and scope flags | 8 | CAP-0348, CAP-0364, CAP-0402, CAP-0423, CAP-0473, CAP-0474 |
| CA-012 | Metric confidence and uncertainty reporting | 5 | CAP-0472, CAP-0473, CAP-0474, CAP-0475 |
| CA-013 | Analyzer reads the real notes | 9 | CAP-0410, CAP-0416, CAP-0465, CAP-0466, CAP-0472, CAP-0480, CAP-0538 |
| CA-014 | New descriptors in the metric registry | 6 | CAP-0358, CAP-0424, CAP-0466, CAP-0553 |
| CA-015 | Motif recurrence reports | 7 | CAP-0359, CAP-0360, CAP-0463, CAP-0464 |
| CA-016 | Form audit and realised section tension | 4 | CAP-0357, CAP-0448, CAP-0450 |
| CA-017 | Per-engine hard and soft rule reports | 4 | CAP-0183, CAP-0509 |
| CA-018 | Brief adherence checks on plan and song | 6 | CAP-0410, CAP-0411, CAP-0415, CAP-0429 |
| CA-019 | Brief adherence by constraint load | 5 | CAP-0352, CAP-0356, CAP-0431 |
| CA-020 | Metric bands from the musician's own corpus | 2 | CAP-0158 |
| CA-021 | Calibrated genre and style bands | 6 | CAP-0355, CAP-0361, CAP-0363, CAP-0462, CAP-0470, CAP-0516 |
| CA-022 | Part collision and masking warnings | 3 | CAP-0467, CAP-0468 |
| CA-023 | Pareto ranking correctness and stability | 6 | CAP-0439, CAP-0513, CAP-0514, CAP-0516 |
| CA-024 | Search pool, diversity and tension-curve ranking | 6 | CAP-0509, CAP-0510, CAP-0513 |
| CA-025 | Critique loop acceptance and stop gates | 10 | CAP-0440, CAP-0441, CAP-0442, CAP-0544 |
| CA-026 | Critic findings grounded in facts and brief | 7 | CAP-0442, CAP-0444, CAP-0446, CAP-0489 |
| CA-027 | Located note repair and whole-song recheck | 4 | CAP-0441, CAP-0530, CAP-0548, CAP-0550 |
| CA-028 | Edit continuity and locality metrics | 6 | CAP-0378, CAP-0380, CAP-0392, CAP-0471 |
| CA-029 | Multi-role chain verification | 10 | CAP-0294, CAP-0350, CAP-0364, CAP-0537, MG-1055 |
| CA-030 | Validity versus content: abstention and degeneracy | 5 | CAP-0415, CAP-0469, CAP-0493, CAP-0537, CAP-0553 |
| CA-031 | Provider-backed critic and repair safeguards | 5 | CAP-0442, CAP-0539 |
| CA-032 | Blind listening sheet import into ranking | 1 | CAP-0184 |
| CA-033 | Metric oracle documentation and doc-code agreement | 3 | CAP-0361, CAP-0373, CAP-0468 |
| CA-034 | Analysis profile, scope and entry-point parity | 6 | CAP-0212, CAP-0237, CAP-0378, CAP-0527 |
| CB-001 | extends PG-05: third-party reader reparse arm | 2 | CAP-0375 |
| CB-002 | Statistics methods and oracle coverage | 6 | CAP-0378, CAP-0381, CAP-0510, CAP-0513 |
| CB-003 | Study readiness and method-precondition checks before seal | 8 | CAP-0320, CAP-0349, CAP-0350, CAP-0386, CAP-0467, CAP-0489, CAP-0511 |
| CB-004 | Bench arm and seed design guards | 8 | CAP-0313, CAP-0316, CAP-0366, CAP-0372, CAP-0489, CAP-0516, CAP-0526 |
| CB-005 | Study route and tool-loop semantics | 10 | CAP-0056, CAP-0379, CAP-0400, CAP-0404, CAP-0445, CAP-0491 |
| CB-006 | Provider call records, fallback and outage handling | 7 | CAP-0037, CAP-0039, CAP-0046, CAP-0081, CAP-0290, CAP-0291, CAP-0371 |
| CB-007 | Paid arm registration, preflight and spend refusals | 6 | CAP-0049, CAP-0054, CAP-0055, CAP-0297, CAP-0314 |
| CB-008 | Uncertain and interrupted cell reruns | 6 | CAP-0292, CAP-0296, CAP-0297, CAP-0298, CAP-0331 |
| CB-009 | Bench cells.jsonl record fields | 8 | CAP-0046, CAP-0295, CAP-0296, CAP-0322, CAP-0372, CAP-0374, CAP-0489 |
| CB-010 | mg_evidence ports: songs, cells and paired analysis | 10 | CAP-0257, CAP-0285, CAP-0365, CAP-0487, CAP-0515 |
| CB-011 | mg_evidence command hygiene and runner modes | 9 | CAP-0288, CAP-0305, CAP-0367, CAP-0396, CAP-0484, CAP-0485, CAP-0486 |
| CB-012 | Analysis step time bounds under load | 7 | CAP-0280, CAP-0281, CAP-0284, CAP-0287, CAP-0297, CAP-0494 |
| CB-013 | Analysis error reporting and robust inputs | 7 | CAP-0475, CAP-0493, CAP-0496, CAP-0513, CAP-0515 |
| CB-014 | Batch and run report arithmetic and rounding | 8 | CAP-0447, CAP-0452, CAP-0489, CAP-0492, CAP-0493, CAP-0496 |
| CB-015 | Benchmark harness parity with product repair settings | 6 | CAP-0384, CAP-0385, CAP-0413, CAP-0496, CAP-0528 |
| CB-016 | Run output keeping: songs, attempts and manifests | 10 | CAP-0290, CAP-0295, CAP-0296, CAP-0305, CAP-0372, CAP-0373, CAP-0494, CAP-0495 |
| CB-017 | Runs start from frozen build and verified binaries | 7 | CAP-0271, CAP-0272, CAP-0274, CAP-0293, CAP-0321 |
| CB-018 | Quiet-window scheduling and pause gate | 4 | CAP-0270, CAP-0290, CAP-0291, CAP-0322 |
| CB-019 | Run driver logs, liveness and outcomes | 7 | CAP-0293, CAP-0295, CAP-0304, CAP-0488, CAP-0489, CAP-0494, CAP-0495 |
| CB-020 | Reference leakage screening | 5 | CAP-0080, CAP-0372, CAP-0406, CAP-0511, CAP-0521 |
| CB-021 | No-peek isolation of outcomes and registered inputs | 8 | CAP-0290, CAP-0304, CAP-0305, CAP-0323, CAP-0538 |
| CB-022 | Discovery lab shortlist and warnings | 5 | CAP-0510, CAP-0512 |
| CB-023 | Lab promotion review records | 3 | CAP-0305, CAP-0306, CAP-0319 |
| CB-024 | Reproduction and determinism arms | 7 | CAP-0291, CAP-0292, CAP-0370, CAP-0378, CAP-0382 |
| CB-025 | Regenerated corpus selection and reruns | 5 | CAP-0282, CAP-0290, CAP-0296, CAP-0372 |
| CB-026 | Equivalence compare and tolerance keys | 6 | CAP-0380, CAP-0394, CAP-0397, CAP-0515 |
| CB-027 | Experiment design extensions | 3 | CAP-0349, CAP-0368, CAP-0403 |
| CB-028 | Published result schema, manifests and error taxonomy | 3 | CAP-0349, CAP-0368, CAP-0496 |
| CC-001 | extends PG-10: album palette signature and cross-track motif links check | 1 | CAP-0114 |
| CC-002 | extends PG-47: untouched cells keep their notes after a local edit (merged CE-035, CE-037: same locality ask) | 7 | CAP-0410, CAP-0534, R8-069 |
| CC-003 | extends PG-34: warn when a track register cannot host its engine | 3 | CAP-0411 |
| CC-004 | extends PG-38: pitched engines are seed-sensitive or reported insensitive | 2 | CAP-0180, CAP-0181 |
| CC-005 | MGL plan header fields: style, genre, declared constraints and compact form | 6 | CAP-0105, CAP-0108, CAP-0408 |
| CC-006 | Offline brief parsing: preset mapping, fallback, readings, blends and duration | 8 | CAP-0109, CAP-0111, CAP-0190, CAP-0413 |
| CC-007 | Planner prompt: tempo, key and metre only as the person set them | 4 | CAP-0002, CAP-0409, CAP-0412, CAP-0581 |
| CC-008 | MGL compile and validate diagnostics for no-op, unrealised and malformed input | 7 | CAP-0106, CAP-0107, CAP-0411, CAP-0414, CAP-0551 |
| CC-009 | MGL voicing, follow and section overrides realised in notes | 5 | CAP-0106, CAP-0193, CAP-0411, CAP-0453 |
| CC-010 | Section energy realised as density, register and texture | 6 | CAP-0161, CAP-0447, CAP-0449, R8-343 |
| CC-011 | Bar-level and infill controls: attributes, density, repetition and mood | 4 | CAP-0108, CAP-0143, CAP-0162 |
| CC-012 | Section transitions: devices, window length and on/off switch | 6 | CAP-0115, CAP-0185, CAP-0412, CAP-0418, CAP-0419, CAP-0545 |
| CC-013 | Expression, automation and humanised timing | 7 | CAP-0142, CAP-0180, CAP-0477, CAP-0525, CAP-0535 |
| CC-014 | Orchestration and register diagnostics | 6 | CAP-0147, CAP-0156, CAP-0415, CAP-0453, CAP-0537, CAP-0540 |
| CC-015 | Role and instrument pitch ranges: one source and instrument-aware gate | 3 | CAP-0219, CAP-0433, CAP-0539 |
| CC-016 | Deterministic lock-safe repair of hard violations | 6 | CAP-0408, CAP-0440, CAP-0445, CAP-0506 |
| CC-017 | Failure and realisation reports | 3 | CAP-0171, CAP-0415, CAP-0431 |
| CC-018 | In-app repair turns carry full diagnostics | 8 | CAP-0141, CAP-0408, CAP-0409, CAP-0440, CAP-0446, R8-324 |
| CC-019 | AI song spec and album bible guards and prompt kit | 4 | CAP-0412, CAP-0417, R8-313 |
| CC-020 | Rerun a failed multi-step run from the suspicious step | 1 | CAP-0495 |
| CC-021 | Window failure and stop behaviour in result.json | 4 | CAP-0492, CAP-0493, CAP-0496 |
| CC-022 | Theme reuse across sections | 5 | CAP-0150, CAP-0181, CAP-0447 |
| CC-023 | Theme tagging and form return | 3 | CAP-0415, CAP-0449, CAP-0531 |
| CC-024 | Motif transforms: diatonic, re-metered, pickup, metre- and key-aware mutation | 7 | CAP-0106, CAP-0110, CAP-0151, CAP-0153, CAP-0168, R8-068 |
| CC-025 | Melody-chord fit, meter-aware beats and cadence checks | 7 | CAP-0117, CAP-0151, CAP-0180, CAP-0454, CAP-0455, CAP-0460 |
| CC-026 | Engine note hygiene and seed-driven pitch choice | 3 | CAP-0192, CAP-0521, CAP-0529 |
| CC-027 | Accompaniment from existing parts: harmonize and conditioned drums | 3 | CAP-0146, CAP-0477 |
| CC-028 | Song-level transformations: clips to song, restyle, lyrics | 3 | CAP-0133, CAP-0151, CAP-0223 |
| CC-029 | Tuning tables and microtonal realisation | 3 | CAP-0119, CAP-0499 |
| CC-030 | Techno drum strategy hi-hat fix | 2 | CAP-0186 |
| CC-031 | Strategy catalog and genre recipe quality | 6 | CAP-0127, CAP-0129, CAP-0130, CAP-0184, CAP-0420, CAP-0514 |
| CC-032 | Form templates: final-chorus key change and fuller sonata form | 2 | CAP-0142 |
| CC-033 | Plan-to-realisation consistency: engines, instruments, roles and defaults | 5 | CAP-0414, CAP-0448, CAP-0451, CAP-0462, CAP-0536 |
| CC-034 | Research register and citation integrity checks | 5 | CAP-0362, CAP-0363, CAP-0387, CAP-0389, CAP-0398 |
| CC-035 | Evidence counting and validation report correctness | 7 | CAP-0351, CAP-0364, CAP-0374, CAP-0388, CAP-0404, CAP-0414 |
| CC-036 | Billed scholarly API calls survive console encoding errors | 1 | RP-254 |
| CC-037 | rejected by the owner: owner chose FC-039 (record only, not a feature) | 1 | CAP-0409 |
| CD-001 | Export songs as format-0 and production MIDI | 2 | CAP-0172, CAP-0173 |
| CD-002 | Export songs as LilyPond and ABC | 1 | CAP-0173 |
| CD-003 | Open songs in a DAW via project file or plug-in | 2 | CAP-0102 |
| CD-004 | Re-import externally edited MIDI as a candidate or revision | 2 | CAP-0102, CAP-0133 |
| CD-005 | Export options: missing output folder and muted tracks | 2 | CAP-0172, CAP-0174 |
| CD-006 | Carry plan fields through SMF export and re-import | 5 | CAP-0173, CAP-0177, CAP-0502 |
| CD-007 | Keep every note through MIDI export | 4 | CAP-0501, CAP-0529, R8-340 |
| CD-008 | Per-file export-loss report | 4 | CAP-0173, CAP-0175, CAP-0177, CAP-0179 |
| CD-009 | Check MusicXML export structure before writing | 2 | CAP-0174, CAP-0498 |
| CD-010 | Lenient MIDI import of malformed and format-0 files | 2 | CAP-0220, CAP-0221 |
| CD-011 | Import MIDI structure: sections, chord map and track map | 2 | CAP-0220, CAP-0541 |
| CD-012 | Transcribe performance MIDI into a clean score | 1 | CAP-0194 |
| CD-013 | Import MusicXML into a song | 3 | CAP-0220, CAP-0224 |
| CD-014 | Import ABC and JSON note lists | 1 | CAP-0220 |
| CD-015 | DAW export guidance and checklist | 3 | CAP-0100, CAP-0101, CAP-0503 |
| CD-016 | Library-specific keyswitch articulation profiles | 1 | CAP-0191 |
| CD-017 | Guided export assistant from the CLI | 2 | CAP-0173, CAP-0299 |
| CD-018 | Offline audio preview with the user's FluidSynth | 1 | CAP-0121 |
| CD-019 | Fractal animation driven by the song | 1 | CAP-0119 |
| CD-020 | VisualCore adapter from score features | 2 | CAP-0122 |
| CD-021 | Qualified-file check of exported songs | 1 | CAP-0511 |
| CD-022 | Classify round-trip losses by synchronization | 1 | CAP-0401 |
| CD-023 | Record note-level authorship | 7 | CAP-0200, CAP-0546, MG-1044 |
| CD-024 | Tamper-evident revision history | 7 | CAP-0484, CAP-0542 |
| CD-025 | Inspect and export provenance | 3 | CAP-0224, CAP-0331, CAP-0392 |
| CD-026 | Reference and licence declarations | 3 | CAP-0229, CAP-0270, CAP-0519 |
| CD-027 | Rename originality screening to reference-overlap screening | 3 | CAP-0263, CAP-0523, CAP-0524 |
| CD-028 | Screen melodies for near-copies and memorised themes | 5 | CAP-0522 |
| CD-029 | Scan plans for listed artist and song names | 1 | CAP-0413 |
| CD-030 | Pin and verify the served Claude model | 3 | CAP-0496, CAP-0549, MG-1155 |
| CD-031 | Check run calls against frozen config and registration | 4 | CAP-0291, CAP-0296, CAP-0328 |
| CD-032 | Count provider failure after a valid plan separately | 1 | CAP-0495 |
| CD-033 | Run outcome classes and per-cell summary | 3 | CAP-0067, CAP-0491, CAP-0508 |
| CD-034 | Refuse synthetic and copied rows as real evidence | 6 | CAP-0490, CAP-0492 |
| CD-035 | Paid block end check | 2 | CAP-0047, CAP-0295 |
| CD-036 | Song index, backup and integrity check | 3 | CAP-0167, CAP-0331, CAP-0495 |
| CD-037 | Back up evidence without secrets or large files | 1 | CAP-0310 |
| CD-038 | Split and route oversized evidence bundles | 5 | CAP-0298, CAP-0491 |
| CD-039 | Sign evidence bundles with the owner key | 2 | CAP-0292 |
| CD-040 | Hash manifests for study files and corpora | 4 | CAP-0286, CAP-0372, CAP-0434, CAP-0487 |
| CD-041 | Record build and command in lab output | 2 | CAP-0515 |
| CD-042 | Cite gate runs and governed report hashes in the ledger | 2 | CAP-0487, CAP-0520 |
| CD-043 | Declare repeatability per artifact | 2 | CAP-0452, CAP-0491 |
| CD-044 | Independent checkers of engine output | 2 | CAP-0530, CAP-0554 |
| CD-045 | Holdout-safe repository search helper | 1 | CAP-0340 |
| CD-046 | extends PG-01: AI-involvement, provenance and licence marks in exports | 14 | CAP-0177, CAP-0502, CAP-0503, R8-449 |
| CD-047 | extends PG-05: export losses checked by independent readers | 6 | CAP-0178, CAP-0179, CAP-0371, CAP-0503 |
| CD-048 | extends PG-04: local and provider model configuration records | 7 | CAP-0046, CAP-0081, CAP-0295, CAP-0494 |
| CD-049 | extends PG-42: dynamics in MusicXML export | 1 | CAP-0501 |
| CD-050 | extends PG-43/PG-44: tempo, key and chord details in MusicXML | 2 | CAP-0502 |
| CD-051 | extends PG-31: keep rejected plan text and repair diagnostics | 1 | CAP-0493 |
| CD-052 | extends PG-12: model and app version per revision | 2 | CAP-0547 |
| CE-001 | Metre, duration and tempo options for generate | 8 | CAP-0006, CAP-0105, CAP-0232, CAP-0268, CAP-0333, CAP-0414 |
| CE-002 | Offline brief reading for genre, tempo and title | 6 | CAP-0106, CAP-0109, CAP-0110, CAP-0132, CAP-0261 |
| CE-003 | Plan fidelity diagnostics against brief and spec | 5 | CAP-0112, CAP-0410, CAP-0415, CAP-0450 |
| CE-004 | MGL language extensions: genre, expression and typed parameters | 4 | CAP-0103, CAP-0105, CAP-0412 |
| CE-005 | Plan selection, repair and failure records | 6 | CAP-0106, CAP-0110, CAP-0409, CAP-0440, CAP-0494 |
| CE-006 | Role tool loop: subsets, options and verifier gating | 7 | CAP-0214, CAP-0217, CAP-0405, CAP-0536, CAP-0537, CAP-0540 |
| CE-007 | Headless candidate, variation and undo actions | 4 | CAP-0276, CAP-0277, CAP-0331, CAP-0438 |
| CE-008 | CLI-GUI parity for export, render and song creation | 6 | CAP-0266, CAP-0293, CAP-0299, CAP-0342, CAP-0492, CAP-0542 |
| CE-009 | MCP server discovery and lifecycle robustness | 5 | CAP-0403, CAP-0404, CAP-0469, CAP-0514 |
| CE-010 | CLI option and error handling | 4 | CAP-0232, CAP-0235, CAP-0269, CAP-0333 |
| CE-011 | Promote and merge draft branches from CLI and MCP | 2 | CAP-0228, CAP-0254 |
| CE-012 | Album creation from the CLI | 2 | CAP-0113, CAP-0265 |
| CE-013 | Real providers from the studio CLI | 7 | CAP-0043, CAP-0045, CAP-0138, CAP-0393 |
| CE-014 | Budgeted Claude runs and campaigns from the CLI | 2 | CAP-0036, CAP-0127 |
| CE-015 | Backup, restore and older-project opening | 6 | CAP-0104, CAP-0232, CAP-0329, CAP-0337 |
| CE-016 | Portable archive transfer between machines | 13 | CAP-0224, CAP-0328, CAP-0329, CAP-0391, CAP-0548 |
| CE-017 | Workspace durability under crash and power faults | 4 | CAP-0328, CAP-0543 |
| CE-018 | Workspace concurrency, revisions and task completion | 4 | CAP-0228, CAP-0328, CAP-0537, CAP-0543 |
| CE-019 | Reference-addressed track and note edits | 4 | CAP-0414, CAP-0545, CAP-0546 |
| CE-020 | Edit scope enforcement and preservation reporting | 8 | CAP-0089, CAP-0231, CAP-0247, CAP-0544, CAP-0545, R8-346 |
| CE-021 | Whole-song checks after merges | 3 | CAP-0543, CAP-0544 |
| CE-022 | Fuzzing plans and proposals against validator and locks | 3 | CAP-0069, CAP-0304, CAP-0511 |
| CE-023 | Cell edit locality tests | 5 | CAP-0433, MG-1102 |
| CE-024 | Generation failure explanations | 3 | CAP-0247, CAP-0248 |
| CE-025 | Ranking transparency and steering | 4 | CAP-0126, CAP-0187, CAP-0237 |
| CE-026 | Version history and draft comparison in the studio | 2 | CAP-0230, CAP-0248 |
| CE-027 | Edit scope and snap controls | 3 | CAP-0183, CAP-0199, CAP-0209 |
| CE-028 | Review before AI changes apply | 2 | CAP-0107, CAP-0242 |
| CE-029 | Album and autonomous loop screens | 2 | CAP-0113, CAP-0218 |
| CE-030 | Live accompaniment from MIDI input | 1 | CAP-0180 |
| CE-031 | Soundfonts from non-ASCII paths | 1 | CAP-0120 |
| CE-032 | iOS app over mg_core | 1 | CAP-0131 |
| CE-033 | Role routing table editing in the studio | 1 | CAP-0015 |
| CE-034 | extends PG-30: grammar-constrained MGL plan generation | 2 | CAP-0060 |
| CE-036 | extends PG-02: locks on every mutation entry point | 1 | CAP-0543 |
| CE-038 | extends PG-15: three-way rebase of stale disjoint proposals | 1 | CAP-0534 |
| CE-039 | extends PG-16: branch merge under interleaved editing | 1 | CAP-0391 |
| CF-001 | Spend ledger: billed vs booked reconciliation | 7 | CAP-0050, CAP-0051, CAP-0052 |
| CF-002 | Paid driver: refusal handling, resume and key switching | 9 | CAP-0035, CAP-0048, CAP-0049, CAP-0067, CAP-0068, CAP-0087 |
| CF-003 | Prompt caching and batch route for long stages | 3 | CAP-0044, CAP-0051, CAP-0082 |
| CF-004 | Cost records and per-song cost reports | 7 | CAP-0051, CAP-0052, CAP-0090, CAP-0092 |
| CF-005 | Dry-run spend pricing | 4 | CAP-0033, CAP-0062, CAP-0093 |
| CF-006 | Preflight token estimate and reservation guards | 4 | CAP-0026, CAP-0088, CAP-0089, R8-080 |
| CF-007 | Per-role output limits | 5 | CAP-0027, CAP-0088 |
| CF-008 | Token-cap enforcement in role loops | 5 | CAP-0064, CAP-0077, CAP-0085, CAP-0089 |
| CF-009 | Budget screen: billed vs booked | 1 | CAP-0028 |
| CF-010 | Study-driven generation defaults | 3 | CAP-0094 |
| CF-011 | Provider request limits and truncation reporting | 5 | CAP-0007, CAP-0059, CAP-0074, CAP-0075 |
| CF-012 | Provider call timing records | 3 | CAP-0046, CAP-0070, CAP-0071 |
| CF-013 | Offline egress proof | 6 | CAP-0039, CAP-0057, CAP-0075, CAP-0081 |
| CF-014 | Host allowlist and redirect refusal | 3 | CAP-0072, CAP-0078, CAP-0079 |
| CF-015 | Outbound payload minimisation and local-first routing | 4 | CAP-0042, CAP-0073, CAP-0078, CAP-0079 |
| CF-016 | extends PG-58: payload audit against declared policy | 1 | CAP-0078 |
| CF-017 | extends PG-30: grammar-constrained local MGL decoding | 2 | CAP-0060 |
| CF-018 | Uncertain provider call resend policy | 4 | CAP-0078, CAP-0081, R8-297 |
| CF-019 | Provider failure and refusal classification | 4 | CAP-0066, CAP-0080, CAP-0084 |
| CF-020 | Driver outage decision and rate pacing | 6 | CAP-0065, CAP-0077 |
| CF-021 | Request scheduler rate-limit pacing | 1 | CAP-0083 |
| CF-022 | Consent offers after local failure or outage | 2 | CAP-0005, CAP-0032 |
| CF-023 | Send consent: rights and neutral design | 4 | CAP-0004, CAP-0034 |
| CF-024 | API key ring in GUI and connect | 2 | CAP-0015 |
| CF-025 | Provider capability probe and model labels | 3 | CAP-0068, CAP-0075 |
| CF-026 | Secret sweep and record anonymisation | 4 | CAP-0038, CAP-0043, CAP-0274 |
| CF-027 | Threat model mitigations t01 and t20 | 1 | R8-065 |
| CF-028 | Analyser facts as estimates in prompts | 1 | CAP-0059 |
| CF-029 | Line-ending rules for hashed files | 6 | CAP-0432, CAP-0434 |
| CF-030 | Cross-build reproduction checks in CI | 6 | CAP-0303, CAP-0373, CAP-0433, MG-772 |
| CF-031 | Deterministic exports without dates | 1 | CAP-0498 |
| CF-032 | Extension isolation and manifests on macOS and Linux | 2 | CAP-0278, CAP-0447 |
| CF-033 | Product port to Linux and macOS | 1 | CAP-0274 |
| CF-034 | Build job limits and shared compiler cache | 3 | CAP-0270, CAP-0272, CAP-0279 |
| CF-035 | Architecture dependency rules | 3 | CAP-0331, CAP-0433, CAP-0434 |
| CF-036 | Windows installer and licence register | 2 | CAP-0131, CAP-0271 |
| CF-037 | Gate and evidence records | 3 | CAP-0274, CAP-0309, CAP-0514 |
| CF-038 | Songwriter guide best-MIDI tips | 5 | CAP-0251, CAP-0252, CAP-0399 |
| CF-039 | User docs scope and omission statements | 4 | CAP-0253, CAP-0346, CAP-0420, CAP-0503 |
| CF-040 | User docs feature behaviour notes | 6 | CAP-0318, CAP-0344, CAP-0346, CAP-0562 |
| CF-041 | Stale doc statements and link checks | 5 | CAP-0263, CAP-0344, CAP-0560 |
| CF-042 | Claim wording in code and model reference | 6 | CAP-0259, CAP-0539, CAP-0561 |
| CF-043 | Repository front matter and platform statements | 8 | CAP-0340, CAP-0344, CAP-0345 |
| CF-044 | ADR numbering and status | 4 | CAP-0324, CAP-0331, CAP-0344 |
| CF-045 | Research ledger v2 and checker | 5 | CAP-0383, CAP-0517 |
| CF-046 | mg_ledger command checks | 3 | CAP-0307, CAP-0308, CAP-0518 |
| CF-047 | Governance record consistency checks | 6 | CAP-0302, CAP-0389, CAP-0411, CAP-0561, R8-385 |
| CF-048 | Manuscript and plan generator checks | 5 | CAP-0259, CAP-0263, CAP-0387, CAP-0473 |
| CF-049 | Runbook rule cards and doc headers | 4 | CAP-0340, CAP-0341, CAP-0344 |
| CF-050 | End-user flow test coverage | 1 | CAP-0559 |
| CF-051 | Versioned documentation library (parked until next release candidate) | 1 | CAP-0340 |
