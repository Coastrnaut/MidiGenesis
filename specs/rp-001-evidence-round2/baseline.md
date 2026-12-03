# Baseline snapshot (T003), 2026-12-03

Source: docs/lab/paper/validation-report.md and ledger.json baselines at commit 168771da.

- Reasons: 80; counted links 201 (target 240) from 151 works; 126 indirect; 1 blocked (C04-R4).
- Reasons with >=3 counted links: 43; with 2: 36; with 0: 1.
- Reasons with no direct link: 35.
- **Discrepancy**: docs/lab/paper/argument-map.md states 37 reasons with 2 links and 29 with no direct link; the
  ledger baselines give 36 and 35 (likely worker- vs reviewer-assigned directness, and C04-R4 counted with 0).
  Reconcile in T043 from claim-evidence-matrix.csv before reporting SC-002.
- Priority: P1 51, P2 29.

| RP | Reason | Priority | Verified | Direct |
|---|---|---|---|---|
| RP-038 | C01-R1 | P2 | 3 | 1 |
| RP-039 | C01-R2 | P2 | 3 | 1 |
| RP-040 | C01-R3 | P1 | 2 | 0 |
| RP-041 | C01-R4 | P1 | 3 | 0 |
| RP-042 | C02-R1 | P1 | 2 | 0 |
| RP-043 | C02-R2 | P1 | 2 | 1 |
| RP-044 | C02-R3 | P2 | 3 | 1 |
| RP-045 | C02-R4 | P1 | 3 | 0 |
| RP-046 | C03-R1 | P2 | 3 | 3 |
| RP-047 | C03-R2 | P2 | 3 | 1 |
| RP-048 | C03-R3 | P1 | 2 | 1 |
| RP-049 | C03-R4 | P1 | 3 | 0 |
| RP-050 | C04-R1 | P1 | 3 | 0 |
| RP-051 | C04-R2 | P1 | 2 | 0 |
| RP-052 | C04-R3 | P2 | 3 | 1 |
| RP-053 | C04-R4 | P1 | 0 | 0 |
| RP-054 | C05-R1 | P2 | 3 | 1 |
| RP-055 | C05-R2 | P1 | 2 | 1 |
| RP-056 | C05-R3 | P2 | 3 | 2 |
| RP-057 | C05-R4 | P2 | 3 | 2 |
| RP-058 | C06-R1 | P2 | 3 | 2 |
| RP-059 | C06-R2 | P1 | 2 | 0 |
| RP-060 | C06-R3 | P1 | 2 | 2 |
| RP-061 | C06-R4 | P2 | 3 | 1 |
| RP-062 | C07-R1 | P1 | 3 | 0 |
| RP-063 | C07-R2 | P1 | 3 | 0 |
| RP-064 | C07-R3 | P1 | 3 | 0 |
| RP-065 | C07-R4 | P1 | 2 | 0 |
| RP-066 | C08-R1 | P2 | 3 | 3 |
| RP-067 | C08-R2 | P2 | 3 | 1 |
| RP-068 | C08-R3 | P2 | 3 | 2 |
| RP-069 | C08-R4 | P2 | 3 | 3 |
| RP-070 | C09-R1 | P1 | 3 | 0 |
| RP-071 | C09-R2 | P1 | 2 | 0 |
| RP-072 | C09-R3 | P1 | 2 | 0 |
| RP-073 | C09-R4 | P1 | 2 | 0 |
| RP-074 | C10-R1 | P1 | 3 | 0 |
| RP-075 | C10-R2 | P1 | 3 | 0 |
| RP-076 | C10-R3 | P1 | 3 | 0 |
| RP-077 | C10-R4 | P1 | 2 | 0 |
| RP-078 | C11-R1 | P1 | 2 | 2 |
| RP-079 | C11-R2 | P1 | 2 | 1 |
| RP-080 | C11-R3 | P2 | 3 | 2 |
| RP-081 | C11-R4 | P2 | 3 | 1 |
| RP-082 | C12-R1 | P1 | 3 | 0 |
| RP-083 | C12-R2 | P1 | 2 | 0 |
| RP-084 | C12-R3 | P1 | 3 | 0 |
| RP-085 | C12-R4 | P1 | 2 | 0 |
| RP-086 | C13-R1 | P1 | 2 | 2 |
| RP-087 | C13-R2 | P1 | 2 | 2 |
| RP-088 | C13-R3 | P1 | 2 | 1 |
| RP-089 | C13-R4 | P1 | 2 | 0 |
| RP-090 | C14-R1 | P1 | 2 | 0 |
| RP-091 | C14-R2 | P2 | 3 | 1 |
| RP-092 | C14-R3 | P1 | 2 | 0 |
| RP-093 | C14-R4 | P1 | 2 | 0 |
| RP-094 | C15-R1 | P2 | 3 | 2 |
| RP-095 | C15-R2 | P2 | 3 | 3 |
| RP-096 | C15-R3 | P2 | 3 | 3 |
| RP-097 | C15-R4 | P2 | 3 | 1 |
| RP-098 | C16-R1 | P1 | 2 | 2 |
| RP-099 | C16-R2 | P1 | 2 | 0 |
| RP-100 | C16-R3 | P2 | 3 | 2 |
| RP-101 | C16-R4 | P2 | 3 | 1 |
| RP-102 | C17-R1 | P1 | 3 | 0 |
| RP-103 | C17-R2 | P1 | 2 | 1 |
| RP-104 | C17-R3 | P1 | 2 | 0 |
| RP-105 | C17-R4 | P1 | 2 | 1 |
| RP-106 | C18-R1 | P1 | 2 | 0 |
| RP-107 | C18-R2 | P2 | 3 | 1 |
| RP-108 | C18-R3 | P2 | 3 | 1 |
| RP-109 | C18-R4 | P1 | 2 | 2 |
| RP-110 | C19-R1 | P1 | 2 | 0 |
| RP-111 | C19-R2 | P2 | 3 | 3 |
| RP-112 | C19-R3 | P1 | 2 | 0 |
| RP-113 | C19-R4 | P1 | 2 | 1 |
| RP-114 | C20-R1 | P2 | 3 | 3 |
| RP-115 | C20-R2 | P1 | 2 | 2 |
| RP-116 | C20-R3 | P2 | 3 | 3 |
| RP-117 | C20-R4 | P1 | 2 | 1 |
