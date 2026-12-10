# Assertion map: mg_repo_check ia-catalogue (MG-1021, R8F03-AC02)

| Rule | Asserts | Input before | Input after | Class after |
|------|---------|--------------|-------------|-------------|
| orphan | every inventory/GUI/tab id is covered | catalogue, inventory.json, GUI scan, src tab tables | same | critical |
| owner | controls/shortcuts belong to a covered owner | catalogue, inventory.json | same | critical |
| duplicate | an id is listed once | catalogue | same | critical |
| missing | required fields present and valid | catalogue | same | critical |
| home | home type/target valid | catalogue | same | critical |
| group | panels group set and known | catalogue | same | critical |
| view_only | primary items not homed only in View/Panels/palette | catalogue | same | critical |
| help | help text present, short, no object ids | catalogue | same | critical |
| feature | moved_by names a Round 4 feature | catalogue + **round4-plan.md headings (prose)** | catalogue + **ledger round4/round5 counts and feature ids (typed)** | critical |
| stale_md | docs view equals the rendering | catalogue + **ia-catalogue.md (docs view)** | same, only with `--docs-view` | docs view (docs.ia_catalogue_view) |
| input | every input file readable and valid | catalogue, inventory, plan, sources | catalogue, inventory, **ledger**, sources | critical |
| reachable | items moved by built features are reachable | catalogue | same | critical |

Field-reason mutant: `menu:File.moved_by = "MG-999"` gives `DEFECT feature menu:File: moved_by 'MG-999' is not a Round 4
feature recorded in .autonomy/ledger.json`. Editorial renames that pass: plan headings reworded, plan removed, docs view
renamed (`ia-catalogue.md` to another name).
