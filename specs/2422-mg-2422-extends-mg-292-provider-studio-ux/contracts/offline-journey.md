# Contract: offline journey (MG-2422)

Qt-free, network-free (mg_core). No CLI or MCP name.

- `const std::vector<JourneyStep>& offlineJourney()` -> the 8 steps of data-model.md, in order.
- `JourneyVerdict checkJourney(const std::vector<JourneyStep>&, const IaCatalogue&, const std::vector<StartItem>&,
  int maxActions = 16)` -> the first failure in step order, else ok with the action count.
- `bool isKeyboardPath(std::string_view keys)` -> research R2.

| Code | When |
|------|------|
| `journey.unknown_path` | a step's catalogue id or start item id does not exist |
| `journey.no_keyboard_path` | the resolved keys text is a pointer path or "none" |
| `journey.unnamed` | empty spoken name |
| `journey.silent` | empty announcement |
| `journey.key_clash` | a step's Alt access key equals a menu-bar access key |
| `journey.too_long` | the counted actions exceed maxActions |

Guarantee: on the shipped catalogue the verdict is ok; on the MG-292-era provider studio entry it is
`journey.no_keyboard_path` at `open_provider_studio`.
