# Quickstart: MG-702

```powershell
midigenesis_ws studio album create --project P --file tests/r6/album_arc/fixtures/rising6.json --json
midigenesis_ws studio album arc --project P --order-profile rise-v1 --json   # outcome scored, score 0, 720 orders
midigenesis_ws studio album arc --project P --json                           # outcome no_profile_chosen, exit 0
ctest --preset windows-msvc-release -R "^(cli\.r6_studio_album_arc|governance\.r6_order_profiles_frozen)"
```
