# Data model: MG-3614 · F07 overlap and gaps

## Overlap row (tests/catalog/overlap.tsv, tab-separated, header first)
- id: census ID (unique, 292 rows)
- class: profile | action | selector | other
- primary_category: distinct function | shared code, distinct parameters | defect fixed (F05) | distinct, claim corrected
  (F05) | suspected equivalent profile (needs differential proof)
- flags: "; "-joined from generator, direct-edit profile, direct-edit profile (attack motion), filter (policy selector),
  direct edit (policy action)
- shared_code_with, close_output_pairs(<0.75), same_profile_effect_on_4_lanes: ", "-joined IDs (pairs with distance)
- gaps: "; "-joined from "profile changes nothing on the four synthetic lanes", "untested claim"
- recommendation: keep | consolidate: no (no differential proof)
