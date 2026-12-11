# Data model: RP-201

## ST scenario row (output line)
pT, pP, r, rhoT, rhoP, mT, mP | d | d*_ST | d*_ST - d | c_T, c_P (exact) | d*_b103 | diff = |d*_ST - d*_b103| | SE_b103 |
z = diff/SE | G1_exact (c_T <= 0.10 and c_P <= 0.10) | G1_b103 | lemma_ok (|d*-d| <= max(c_T, c_P)) | within_0.005

## Summary block
rows; lemma_ok count; G1 rows (exact) and max |d* - d| among them; G1 class mismatches; within 0.005 count; rows over
0.005 with SE and z; max z; integration self-check results.

## B1 item (closure table row)
| Field | Rule |
|---|---|
| # | 1-5 (steer §8 order) |
| Item | name |
| Evidence path | committed file |
| Commit | commit of that file (filled by the research lead at commit time if new) |
| sha256 | of the file bytes |
| Reviewer role | RT (1, 3), ST (2 written by ST; RT reviews the re-run), RT/PM (4), RT (5) |
| Reviewer | non-writer only |
| Status | OPEN / CLOSED / FAIL |
| Missing piece | required when OPEN |

State: OPEN -> CLOSED (receipt hash + non-writer PASS) or FAIL (expected value not met, or lemma violated).
