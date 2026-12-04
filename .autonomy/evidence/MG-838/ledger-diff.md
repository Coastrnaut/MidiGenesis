# MG-838 differential reports (ledger.py vs mg_ledger)

Revision: 5887546efd3f5aec3719415ac1a999bd497c0ed1 (main merged at d526a434f).

## Differential run: `record`

ledger.py vs mg_ledger on separate scratch copies; stdout compared line for line, ledger copies by SHA-256. Revision `5887546efd3f5aec3719415ac1a999bd497c0ed1`.

| Case | ledger.py exit | mg_ledger exit | stdout lines (py / cpp) | First difference | Copy sha256 after run | Verdict |
|---|---|---|---|---|---|---|
| 01-record-pending | 0 | 0 | 1 / 1 | - | `c75d782b4b062566320dbb5c43493017f3656c82e874e568b6ec24c0f9bc2a23` | SAME |
| 02-record-again-tests | 0 | 0 | 1 / 1 | - | `a747fd375e0948bce3cac4e8c88b873a3215f581db1276f8c47e26bee591e488` | SAME |
| 03-record-replace | 0 | 0 | 1 / 1 | - | `736fdac9db935b878d38650dfb9d1e3ab82ac0397aa3960a5708a7a4555a1135` | SAME |
| 04-record-started | 0 | 0 | 1 / 1 | - | `5cdc1fc9685e2872614d75fd916428d4e2931578563db2c644f73842ba5e0d0c` | SAME |
| 05-record-bom | 0 | 0 | 1 / 1 | - | `3e4a9e9ad883e0a280421ad49fe03184d8c7d0a3d20c6be31229785df7475ad7` | SAME |
| 06-record-unknown-feature | 1 | 1 | 0 / 0 | - | `6afa4200b27336c76c7438128bb249477793047845c89a46fd97b9cfc736732d` | SAME |
| 07-record-missing-manifest | 1 | 1 | 0 / 0 | - | `6afa4200b27336c76c7438128bb249477793047845c89a46fd97b9cfc736732d` | SAME |
| 08-record-manifest-no-steps | 1 | 1 | 0 / 0 | - | `6afa4200b27336c76c7438128bb249477793047845c89a46fd97b9cfc736732d` | SAME |
| 09-record-manifest-outside | 1 | 1 | 0 / 0 | - | `6afa4200b27336c76c7438128bb249477793047845c89a46fd97b9cfc736732d` | SAME |
| 10-extend-check-round4 | 0 | 0 | 1 / 1 | - | `6afa4200b27336c76c7438128bb249477793047845c89a46fd97b9cfc736732d` | SAME |
| 11-extend-check-round5 | 0 | 0 | 1 / 1 | - | `6afa4200b27336c76c7438128bb249477793047845c89a46fd97b9cfc736732d` | SAME |
| 12-extend-check-round6 | 0 | 0 | 1 / 1 | - | `6afa4200b27336c76c7438128bb249477793047845c89a46fd97b9cfc736732d` | SAME |
| 13-extend-write-manifest | 0 | 0 | 1 / 1 | - | `6afa4200b27336c76c7438128bb249477793047845c89a46fd97b9cfc736732d` | SAME |
| 14-extend-declared | 1 | 1 | 2 / 2 | - | `6afa4200b27336c76c7438128bb249477793047845c89a46fd97b9cfc736732d` | SAME |
| 15-extend-round4-dry-run | 1 | 1 | 2 / 2 | - | `6afa4200b27336c76c7438128bb249477793047845c89a46fd97b9cfc736732d` | SAME |
| 16-extend-round7 | 2 | 2 | 0 / 0 | - | `6afa4200b27336c76c7438128bb249477793047845c89a46fd97b9cfc736732d` | SAME |
| 17-extend-append | 0 | 0 | 2 / 2 | - | `6df15c3f3b08f7087cbb598392b24f934b96f1cd99618efdc2d9c7aa304d4a4d` | SAME |
| 18-extend-dry-run | 0 | 0 | 1 / 1 | - | `6908d3371dc7fa65783fa73d5e8f94001635b143d057d1582d3cd547885a2afa` | SAME |
| 19-extend-bad-manifest | 1 | 1 | 2 / 2 | - | `6908d3371dc7fa65783fa73d5e8f94001635b143d057d1582d3cd547885a2afa` | SAME |
| 20-extend-bad-baseline | 1 | 1 | 2 / 2 | - | `6908d3371dc7fa65783fa73d5e8f94001635b143d057d1582d3cd547885a2afa` | SAME |


## Differential run: `set`

ledger.py vs mg_ledger on separate scratch copies; stdout compared line for line, ledger copies by SHA-256. Revision `5887546efd3f5aec3719415ac1a999bd497c0ed1`.

| Case | ledger.py exit | mg_ledger exit | stdout lines (py / cpp) | First difference | Copy sha256 after run | Verdict |
|---|---|---|---|---|---|---|
| 01-in-progress | 0 | 0 | 1 / 1 | - | `768c3b627bac497915316658b4703e6623fb406a7b617628611a98500b78c886` | SAME |
| 02-blocked-options | 0 | 0 | 1 / 1 | - | `b6bb1ca62ea743695a2c5ce7515973d7a8967e9b0568771d0d781e0a844c25ba` | SAME |
| 03-fake-pass | 1 | 1 | 39 / 39 | - | `33cf49e183b1c4a4b96ee9b6461c29a04557d24382ef889c9f5a06c8eead580c` | SAME |
| 04-unticked-checklist | 1 | 1 | 1 / 1 | - | `ed4d5e4c9956e7216ed94aff485cfbb205487903f2fce7e069d2a9b8edc9d952` | SAME |
| 05-no-reopen | 1 | 1 | 1 / 1 | - | `6afa4200b27336c76c7438128bb249477793047845c89a46fd97b9cfc736732d` | SAME |
| 06-reopen-owner | 0 | 0 | 1 / 1 | - | `131411fc1cc794078b08fc39b6d4f37ea11c8a931fea95835d7893de729f4099` | SAME |
| 07-pass-note | 0 | 0 | 1 / 1 | - | `5d0624e6b6e565539467d684ee6a6b146b6019ec94ad42232031b45bdfae9eb2` | SAME |
| 08-invalid-state | 1 | 1 | 0 / 0 | - | `6afa4200b27336c76c7438128bb249477793047845c89a46fd97b9cfc736732d` | SAME |
| 09-unknown-feature | 1 | 1 | 0 / 0 | - | `6afa4200b27336c76c7438128bb249477793047845c89a46fd97b9cfc736732d` | SAME |
| 10-wording-ok | 0 | 0 | 1 / 1 | - | `4f1adfa13b7d254c4e135e2fc5121790e72c4fe6ba1fdb2f2056e3748bae50fb` | SAME |
| 11-wording-no-revision | 1 | 1 | 1 / 1 | - | `33cf49e183b1c4a4b96ee9b6461c29a04557d24382ef889c9f5a06c8eead580c` | SAME |
| 12-wording-absolute-spec | 1 | 1 | 1 / 1 | - | `1a8797b06a589508addd35b118c75561fe07a557890b2d61dc3aa70e900875e9` | SAME |
| 13-wording-empty-note | 1 | 1 | 0 / 0 | - | `6afa4200b27336c76c7438128bb249477793047845c89a46fd97b9cfc736732d` | SAME |
| 14-wording-spec-missing | 1 | 1 | 1 / 1 | - | `343f3102447d24e2d0d2ab556c54e4406e1c87dd3b9d73b8bd0df0e7b308b806` | SAME |
| 15-wording-id-set-changed | 1 | 1 | 1 / 1 | - | `4a453ce08c021a274080c29f4ef9e0b754fd9c461de4a4fc0b1971238c10b33f` | SAME |


## Differential run: `lint`

ledger.py vs mg_ledger on separate scratch copies; stdout compared line for line, ledger copies by SHA-256. Revision `5887546efd3f5aec3719415ac1a999bd497c0ed1`.

| Case | ledger.py exit | mg_ledger exit | stdout lines (py / cpp) | First difference | Copy sha256 after run | Verdict |
|---|---|---|---|---|---|---|
| 01-real-before | 0 | 0 | 1 / 1 | - | `f08cdf6453fd8529c0a3a457b24db06eb9b58421011a942ce194f30783a9cc87` | SAME |
| 02-real-base | 0 | 0 | 1 / 1 | - | `f08cdf6453fd8529c0a3a457b24db06eb9b58421011a942ce194f30783a9cc87` | SAME |
| 03-transitions-no-frozen | 1 | 1 | 4 / 4 | - | `442d5aa55ce96ca6259a7d8a0482a3d52a444cce175ac16accf2de924424bde3` | SAME |
| 04-transitions-frozen | 1 | 1 | 4 / 4 | - | `442d5aa55ce96ca6259a7d8a0482a3d52a444cce175ac16accf2de924424bde3` | SAME |
| 05-transitions-from-137 | 1 | 1 | 4 / 4 | - | `442d5aa55ce96ca6259a7d8a0482a3d52a444cce175ac16accf2de924424bde3` | SAME |
| 06-frozen-drift | 1 | 1 | 13 / 13 | - | `fb73a0eda91e3117d5a47922ab7c25b28f8da5e521a27c15fe560d496557192a` | SAME |
| 07-before-missing | 2 | 2 | 0 / 0 | - | `f08cdf6453fd8529c0a3a457b24db06eb9b58421011a942ce194f30783a9cc87` | SAME |
| 08-before-not-ledger | 2 | 2 | 0 / 0 | - | `f08cdf6453fd8529c0a3a457b24db06eb9b58421011a942ce194f30783a9cc87` | SAME |

