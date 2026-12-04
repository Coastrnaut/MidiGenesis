# MG-837 (R6-261) evidence: mg_ledger round trip and validate differential

Revision: `4b313f38d2eb6202c3fe5151cd97e371a0e7b6aa` (branch feat/mg-837-mg-ledger-validate, main fed79d96 merged). Offline; 0 outbound connections, 0 USD.

## Commands and results

| Command | Exit | Log | Log sha256 |
|---|---|---|---|
| `ctest --preset windows-msvc-release -N -R "^(governance\.r6_ledger_cpp_roundtrip\|governance\.r6_ledger_cpp_validate_diff\|governance\.r6_ledger_cpp_negative)"` | 0 | Total Tests: 3 | - |
| `ctest --preset windows-msvc-release -R "^(governance\.r6_pin_manifest\|governance\.r6_ledger_cpp_)" -j 8 --output-on-failure` (below normal) | 0 | named-tests.log (4/4 passed) | `a6330af60e83e963acf4eec4127bb902a54c1ac691247f7b2451e9318d1fb733` |
| `ctest --preset windows-msvc-release -j 8` (below normal, after the final merge of main) | 0 | full-release.log (1295/1295 passed) | `b4c01667180c8280b7d5db86e3883c4d48a8c777308fef15e151cc2465e80ba9` |
| core-release build and tests | - | skipped (B6, the gate covers them) | - |

## Validate timing (SC-004), real ledger, this machine

| Tool | Git answer cache off (`MG_LEDGER_GIT_CACHE=0`) | Cache warm |
|---|---|---|
| `mg_ledger --root . validate` | 2.59 s | 1.14 s |
| `python -I scripts/ledger.py validate` | 1.55 s | 0.69 s |

The first run after a fresh checkout (git object cache cold) took 35.8 s for mg_ledger and 28 s for ledger.py
(research.md). The whole diff test (40 cases, both tools) took 110.6 s alone and 137 s beside the other tests;
its CTest timeout is 600 s.

## Round trip

| Input | Bytes | Input sha256 | Written sha256 | Verdict |
|---|---|---|---|---|
| real | 3421063 | `dd00910e2e27018a3f152bfe7b050a33cfd566da8d08c28c57bf09cd71c335a5` | `dd00910e2e27018a3f152bfe7b050a33cfd566da8d08c28c57bf09cd71c335a5` | SAME |
| round4 | 2422812 | `e4dda9e607ce6145526cbe976f92d1d33683bafc10bfa41299e28611e4ea4443` | `e4dda9e607ce6145526cbe976f92d1d33683bafc10bfa41299e28611e4ea4443` | SAME |
| round5 | 2549688 | `1a47ce85faaab98f8565765cffce204eeaae437e5f81c8a99a8985ea03f19d5f` | `1a47ce85faaab98f8565765cffce204eeaae437e5f81c8a99a8985ea03f19d5f` | SAME |
| round6 | 2686394 | `3c1fcb961d701c2c56595b50a83f0f385546ad79b049bd6f07b12e5c6cdf290b` | `3c1fcb961d701c2c56595b50a83f0f385546ad79b049bd6f07b12e5c6cdf290b` | SAME |
| corpus | 692 | `8215dac0953eaf2884a9bdff8ccea26e231e1ab1f530d59b0735abc48004f346` | `8215dac0953eaf2884a9bdff8ccea26e231e1ab1f530d59b0735abc48004f346` | SAME |


## Differential run: `validate`

ledger.py vs mg_ledger on separate scratch copies; stdout compared line for line, ledger copies by SHA-256. Revision `4b313f38d2eb6202c3fe5151cd97e371a0e7b6aa`.

| Case | ledger.py exit | mg_ledger exit | stdout lines (py / cpp) | First difference | Copy sha256 after run | Verdict |
|---|---|---|---|---|---|---|
| 00-real | 0 | 0 | 1 / 1 | - | `dd00910e2e27018a3f152bfe7b050a33cfd566da8d08c28c57bf09cd71c335a5` | SAME |
| 01-blocked-no-blocker | 1 | 1 | 3 / 3 | - | `90af73f4a6d6deb006a0efa2504bc28b1f60ee2e7ce84961c92ef8b0c2e7851f` | SAME |
| 02-skipped-dependency | 1 | 1 | 2 / 2 | - | `8b6d2a024276d5b51bd4ee24a2e3d2a5589984309e265a2195a0ba24bf00c065` | SAME |
| 03-fake-pass | 1 | 1 | 3 / 3 | - | `c8f0e5fcde6f4cb017e2e53bf3b9eba209cc0cf49997fca10f7c917fbc715a44` | SAME |
| 04-mock-only | 1 | 1 | 2 / 2 | - | `0e8344045ae7e2d11ef11d731e6c9672b8a4ba31694a0201c77e8423afd354a2` | SAME |
| 05-failed-check | 1 | 1 | 2 / 2 | - | `891bfe13e1fd14b34d09c66db040789b39e7c317d7fb00816b643107c92c3247` | SAME |
| 06-missing-log | 1 | 1 | 2 / 2 | - | `b5306e08a641fb385b98e9f65adfa04761961cf9c0410680e873009bbbc49ea6` | SAME |
| 07-tampered-hash | 1 | 1 | 2 / 2 | - | `b28519018f71439afcdb540e1daeef47d72c60a3eb9ca2118ecfbbf2b48c1722` | SAME |
| 08-unknown-source | 1 | 1 | 3 / 3 | - | `cd41a424a4ebbfc870360bbe0687440d2d99bf9f104163f4f443a9680fbb037b` | SAME |
| 09-real-validation-mock | 1 | 1 | 2 / 2 | - | `ba8f305526d039854d90a57ba8c7fead048f8363496e832c69bc2a36609860ad` | SAME |
| 10-missing-id | 1 | 1 | 3 / 3 | - | `f1a9cf04167aab41009522fd8be12767f4132d9deeeeac3308ca6320e6d02f72` | SAME |
| 11-plan-predecessors | 1 | 1 | 2 / 2 | - | `6c9b60e8ef167c44bd61ac6bda40a1c77561bf2897f383e2dcc09e8821639b2f` | SAME |
| 12-invalid-state | 1 | 1 | 3 / 3 | - | `60d686e91675df74b0c1dc4173a4c28a93e6928507b8d26e6a90200e8b0dd954` | SAME |
| 13-invalid-real-state | 1 | 1 | 2 / 2 | - | `81322ec04c27cd2c52890e70e5b468bc1c263fbe8cfb3f85549258658b86bdd7` | SAME |
| 14-invalid-current | 1 | 1 | 2 / 2 | - | `957cd3f70ad41c8cf1194be65e143acb298690601da63b72e321874e0de3a908` | SAME |
| 15-check-not-in-manifest | 1 | 1 | 2 / 2 | - | `bce40e2ee6fd1d7ef80e51c42124f8f79c976d921e57e9af7af5a73202bea566` | SAME |
| 16-manifest-revision | 1 | 1 | 2 / 2 | - | `117f28464c390fd0646d5af17d39237bb9187175f5d287c1204163d6d5e05a3f` | SAME |
| 17-dirty-manifest | 1 | 1 | 2 / 2 | - | `684450dac2fb9ea75f7cfab0e40fb02fb6e4fb1f531fe34cb2354a63ee7c83ce` | SAME |
| 18-missing-manifest | 1 | 1 | 9 / 9 | - | `1355bfe4c543b48617357a3cb7db6d205875ef635c0dc26998a1c6e075d8470f` | SAME |
| 19-unreadable-manifest | 1 | 1 | 9 / 9 | - | `e47fc94ee8bcf79b81ceeb11342ceb7531acfe90ed10d385857ba31d07e735c3` | SAME |
| 20-missing-plan | 1 | 1 | 2 / 2 | - | `d5c0e8610d647c329982a574141848b29b23d403c696a7b6a752e9efe343830b` | SAME |
| 21-unchecked-task | 1 | 1 | 2 / 2 | - | `ade676413e421880fd615c2afbc82afc3b9f7391fbc318dad2dd5c830dd17765` | SAME |
| 22-unchecked-checklist | 1 | 1 | 2 / 2 | - | `3839f0ddc0d99d36cf0f58708dc157920f3758a1ecd84a1dadc4e9922f16053d` | SAME |
| 23-open-clarification | 1 | 1 | 2 / 2 | - | `3570ddf95c33ceaaaf8cf467068dd31e9373396ff899b157af2c82ab1ace9ae2` | SAME |
| 24-unknown-predecessor | 1 | 1 | 3 / 3 | - | `74fbdd904c4bb6970ee09eb6a741381583610da6a7f0b92192d72d9ebcbe3d7e` | SAME |
| 25-later-predecessor | 1 | 1 | 3 / 3 | - | `c5bf701163b3e3ccb5dc1f60373208808416e961b1bbad7eade89a77cfc5d25a` | SAME |
| 26-differing-predecessor | 1 | 1 | 2 / 2 | - | `3cf753d4cdda35a10241cc418a45d762716af6b894fc8abbb02fe0584cb44817` | SAME |
| 27-blocked-real-no-note | 1 | 1 | 2 / 2 | - | `417eae756abf61ec2f31ce95d99656e3c11bca5d0d18aa8c9bee30c7afc2620d` | SAME |
| 28-stale-no-note | 1 | 1 | 3 / 3 | - | `52184a9169267aadcad567348c1dbd57dcdc5c50c7157551a4a9dd6d7470d590` | SAME |
| 29-stale-other-note | 1 | 1 | 3 / 3 | - | `08f81996ba091228178ae541d209008c3cb7cdeed5f860ca215c668e72f15369` | SAME |
| 30-stale-edited-note | 1 | 1 | 3 / 3 | - | `e9d617ab6c2b60925b46ae4ada28ea65c4e9281c5dc41c53f57924e52aa1b315` | SAME |
| 31-stale-matching-note | 1 | 1 | 3 / 3 | - | `dfb5025fcd67dcab5474192b013469af1484b40331c644be6ca137fe8a137573` | SAME |
| 32-amendment-missing | 1 | 1 | 2 / 2 | - | `12fa6406986d785ba09e46abf11397fee5fcd3e6073ff0ee6dc8ec0aa3a63930` | SAME |
| 33-python-values | 1 | 1 | 4 / 4 | - | `84498d2fa5f91de280c372e83bf9b7320bdfcb4abe2876ead35fcfe7d4146f67` | SAME |
| 34-crash-no-state | 1 | 1 | 0 / 0 | - | `3660128264b2e4908945d06cd2d0f8f89388e4b9f7c9661212feab097bc59f1a` | SAME |
| 35-crash-real-validation | 1 | 1 | 0 / 0 | - | `135a2ab2dd85fd00fa60ee85b63b85e183006b914705eacd60bf5609b01de936` | SAME |
| 36-divergence-valid | 0 | 0 | 1 / 1 | - | `0b960cb7df94f4aaecf9a26ef8dc7421458aedc2aee557752368554f2a70e061` | SAME |
| 37-plan-path-override | 1 | 1 | 2 / 2 | - | `dd00910e2e27018a3f152bfe7b050a33cfd566da8d08c28c57bf09cd71c335a5` | SAME |
| 38-id-map-override | 0 | 0 | 1 / 1 | - | `dd00910e2e27018a3f152bfe7b050a33cfd566da8d08c28c57bf09cd71c335a5` | SAME |
| 39-stale-id-set-changed | 1 | 1 | 3 / 3 | - | `4cbc5b37997ce00f434310b58ed56a66d241fa60b54db7d791433d70c7590bcb` | SAME |

