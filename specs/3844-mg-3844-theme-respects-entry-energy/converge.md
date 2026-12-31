# Converge MG-3844
Date: 2026-12-24 · Commit: fc642405e1 · Batch: batch-05 (outside converge, decision 446, dialogue A, A3; 5b)
Outcome: gaps
Reader: outside converge reader, batch 05

(The evidence this feature's spec names, "listed with old and new value in converge.md of this folder" (Clarifications,
FR-005), follows below under "Evidence (kept as written by the feature)", unchanged.)

Entry points. CLI `midigenesis generate`: src/cli/main.cpp:3836 -> :724 cmdGenerate -> :749 `gen::composeSong` ->
src/generators/song.cpp:792 composeSong -> :1331-1378 (after the note ids: theme-track notes of quiet theme sections left
out unless `req.themeBelowEntryEnergy`; report notes adjusted). Studio compose: src/gui/mainwindow.cpp:2136, :2297, :2378
(`gen::composeSong`), the request stored at :2141, :2302, :2383 and by the CLI at main.cpp:825 through
`exporter::requestToJson` (src/export/package.cpp:939 writes `themeEntryEnergy: true` for the new rule). Replay: CLI
`midigenesis reproduce`: main.cpp:3869 -> :1581 cmdReproduce -> :1589 `exporter::reproduce` -> package.cpp:1154 ->
requestFromJson (:986) -> :978 (missing key = earlier route); campaign jobs: src/evolution/campaign.cpp:330.
Gate tests: core.mg3844_theme_entry_energy (#224; tests/core_standalone/theme_entry_energy_check.cpp, registered
tests/core/CMakeLists.txt:879-883) and core.genre_profiles.blocks_and_energy_entry (#223), both tier_gate in
ctest-fc64-names.tsv and Passed in test-product.log.

| ID | Entry-point caller (file:line chain) | Gate test (labels, result) | User-facing promise text (checked by) | Gap |
|----|----|----|----|----|
| FR-001 | generate / studio compose -> song.cpp:1334-1361 (sections below the theme track's minEnergy, `<`, lyric verse kept, 1/8 beat early rule at :1338-1343) | core.mg3844_theme_entry_energy (tier_gate, Passed; 59 default songs, entryProblem at test :70, :136), core.genre_profiles.blocks_and_energy_entry (Passed) | report note "theme not stated in <section>: energy E below the <track> entry energy M (K notes)" (song.cpp:1371): not printed by `generate` (main.cpp:752-770 prints only other notes) and checked by no test | none |
| FR-002 | same; removal runs last (song.cpp:1331-1334), so earlier random choices are untouched | core.mg3844_theme_entry_energy (Passed; new theme notes put into the old song give the same MIDI, test :142) | - | none |
| FR-003 | same | core.mg3844_theme_entry_energy (Passed; metadata and every other track identical with note ids, test :148-154; unchanged songs byte-identical :189) | - | none |
| FR-004 | store: package.cpp:939 via main.cpp:825 and mainwindow.cpp:2141/2302/2383; replay: main.cpp:3869 -> :1589 -> package.cpp:1154 -> :978; campaign.cpp:330; switch `themeBelowEntryEnergy` include/midigenesis/generators/song.h:134 | core.mg3844_theme_entry_energy (Passed; key removed replays old hash, new request stored with the key, old package reproduces "identical canonical MIDI", test :201-228) | `reproduce` prints "identical: identical canonical MIDI" (main.cpp:1590), checked by the test's reason string | none |
| FR-005 | check prints one line per changed profile (test :112-189); evidence below | core.mg3844_theme_entry_energy (Passed; count rule) | - | partial: the evidence lists 17 default songs and the goldens re-recorded up to the gate-2 join (fef55f1646, 2026-12-23 12:31 EST) but not the golden changes made after it (commits d08c6b7c28 censuses of 21 of 132 prompts and 6 of 9 contour leads; 26c7172e37 library_v7; 6bfef70223 and 435f93c435 journeys and compose_route_check pin; d4af551c24 rhythm guide and MusicXML song pins; 9d9f64f4f9 composite report pin moved to the earlier rule with a pin of its own), and its line "Windows is re-recorded here" for analyze_composite_all_report.json no longer matches 9d9f64f4f9 |
| FR-006 | test-only planted note | core.mg3844_theme_entry_energy (Passed; planted note rejected naming its section, test :232-244) | - | none |
| FR-007 | evidence section "Metric (CHART-read) changes in pinned files" names the composite report; no lock-r2 or Music folder in the change | not a test; evidence only | - | none (but see gap 1 for the composite pin wording) |
| SC-001 | as FR-001 | core.mg3844_theme_entry_energy (Passed) | - | none |
| SC-002 | as FR-003/FR-005 (default songs) | core.mg3844_theme_entry_energy (Passed); evidence table of 17 songs | - | none |
| SC-003 | as FR-004, FR-006 | core.mg3844_theme_entry_energy (Passed) | - | none |
| SC-004 | as FR-005 (goldens) | core.mg3844_theme_entry_energy, core.genre_profiles.blocks_and_energy_entry (Passed) | - | partial: not every changed golden is named with old and new hash (gap 1) |

## Gaps
1. FR-005, SC-004: the golden evidence below stops at the gate-2 join; the golden and pin changes of the later MG-3844
   commits (censuses, library_v7, journeys and compose_route_check, rhythm guide and MusicXML pins, the composite report
   pin moved to the earlier rule) are not listed with old and new hash, and the composite-report line is out of date.
Minor, not counted: the per-section report note "theme not stated in ..." is shown nowhere a person reads it and no test
checks its text (the Clarifications describe it; no FR requires it).

---

## Evidence (kept as written by the feature)

# Evidence: MG-3844 theme respects the theme track's entry energy

## Old hashes

I built `mg_core_tests` with `src/generators/song.cpp` before the change and ran `mg_core_tests theme_entry_energy_check`.
Both routes were identical for 59 of 59 default songs, so its hashes are the old ones. After the change, the earlier
route (`themeBelowEntryEnergy = true`) still reproduces each of those 59 hashes.

## New songs only (2026-12-21)

The owner rule of MG-1544 holds: a request built in code (a new song) gets the new rule. A stored request records it as
`themeEntryEnergy: true`. This covers the package manifest request, the song metadata `request` and campaign jobs. A
stored request without that key was written before MG-3844, so it reads back with `themeBelowEntryEnergy = true` and
replays the old notes. `reproduce` has no fallback. `core.mg3844_theme_entry_energy` proves it on progressive_trance:
a request with the key removed regenerates the old hash, a new request regenerates the new hash, and a package
manifest with the key removed reproduces as "identical canonical MIDI". Campaign files follow the same rule: a shorthand job
without the key is a stored request, so the MG-986 campaign pins stay unchanged. The guard check
`core.r6_campaign_guards` builds its request in code. Its short form is all below the Lead entry energy, so it keeps
the earlier route. The targeted rerun (1011 tests) changed no golden beyond those listed below.

## Default songs changed (17 of 59)

Each default song below is the canonical MIDI of `composeSong` for that genre profile's default request, as SHA-256.
Only theme-track notes in the named sections are removed. All other tracks, notes and note ids are unchanged, and the
check proves this.

| Profile | Theme track | Sections | Notes removed | Old MIDI sha256 | New MIDI sha256 |
|---|---|---|---|---|---|
| progressive_trance | lead | breakdown | 6 | c1fb89d06f9bc1d2417accab03a33e65e901e39232a4c53cb9b07f9d58163fb0 | 263814f1b2f2b3762d1725cac5171e0411c53a6c676da20aa553b8ac3c3b607f |
| techno | lead | breakdown | 6 | 38a1138fe3fcded40d6c1da70481950589f434a839318f266571d25f63926570 | 69b141431c21448cf18e14a49619057649ce8e962c71c1ead5bb467f0488d5c3 |
| ambient | lead | emerge,drift | 12 | 171faa0400cf0954ff35180d723744226df8c6db0ac6c9baee12d78fc858b953 | 1c120b504da69bded3eda57270903f806fb14b39a835f537bd7c1642d7709c22 |
| experimental | lead | emerge | 6 | 1466c455c282547e7d46bab34ae532fc7fbde99bc72c9cacf6a8d00aa3d80996 | 5fafd71a2dae7782c33d1658c3b1d22aafc3c5530544fee74228da2106345cb9 |
| drum_and_bass | lead | breakdown | 6 | a80d5f24857a9621f78d0265d3c21cc92ae7cfeac52d524f8fddb51dd7647f48 | 2b073f1b5404935f9d2a3a1821f20332f7771123cc013d7a1053fdee608841e7 |
| halftime_bass | lead | breakdown | 6 | 8aba33f54a7cf03ba860b4e896fdce3b94dacfccd71e70cfa8babfd63552e85f | b04d4b4efc25e0523cf845b4e3746e85c70969e062b92aff9347b7957bbef46c |
| breakbeat | guitar | breakdown | 6 | 672488122ffe231d1d52a2aeb7be9d0e94abe3d626aafe4ad788d2280dc58922 | 6e7a47b4420b1bf8d5659bc7d0466f97ff195037e721e1fb2d09316172dcdbef |
| uk_two_step | lead | intro | 6 | 446515d0aa3e0c1bc6bb3183bbcdd3015e6e62ee164928d3368c348f7dbf4d01 | 9d6dfc95bc5a0e0ab269abd7603e01f6fcd61aca20d8e7a4601f8f958bf828b8 |
| electro | lead | intro | 6 | 7d5a0a0b0d16e7cefed60f22375942d66bb89f3567e91eb3068703755455facb | b0581675de3c51313b4244ba4ceb10b6c721da571c3d84823bc86646bbd9fd01 |
| downtempo | lead | intro | 6 | 3a86446014ec561d2f0a06499a48b0c49d38d0f7547ae4d96d27a5a3ea09d1b1 | a41d1f0f8d0880040764f71fd6f2092273a2d46f31d3024552c028adfe859b6f |
| trip_hop | lead | intro | 6 | ae3d98723d4a67665402da81962309b7084802c7456a33111f3f64838fa962ae | aaee0b249df294259fa5273478e6129be153a14f23b840703e5779524ced94a9 |
| dark_ambient | lead | emerge,dissolve | 12 | 8927a525063ca7a3cc9d6faa3dbdadb3da5389ae7b2421a68041d65d8c3df4e1 | 9019099197f1c0cd00fafd39c9917169922c2ddf02ab8098abd3f34771de3b21 |
| generative_ambient | lead | emerge | 6 | dceb8d43f8048d7e8d22cdfa2e1b922ff3000ec53cdb5d7ecff615967e1cebde | 740c355dae32ae40fe5527bbcfa5b6ded33925f947f2a78c8999d6545e261835 |
| boom_bap | lead | intro | 6 | 64e293bacf128b54e3101585e9bebe34080f63561ad4a946270bfc26e74f3769 | 7e29faba043ec2d16906c6d9b4cd326bfe6469ca94bee4fc109d3266c200919f |
| lofi_hiphop | lead | intro | 6 | 56045a648caa14f6cfbb80eaaf99bce6a030199a04012493a9741e5ff62eac0a | 00dba8f008a5a061eff128fb130c8161f0bd0129697ceaf3dff4313713efa970 |
| trap | lead | intro | 6 | bd8f88956a4831559d915c65003c69a72d08efb15acfa41b0dbbc1d0dfddc0d4 | 5bcbd7a547fb0289b717018ae8a99b4eda270207e705a9d8355cec555f2770b2 |
| industrial_metal | lead | breakdown | 6 | b3dad6f04ad905f5001bda2818c581db7ecb7fa929cf256198b6ab86170a8dce | 728ae8ee64676de1fd9e07525231fef6d5573015a5f699c4ff533e57d75eb374 |

The other 42 default songs are byte-identical.

## Goldens changed

`cli.presets_unchanged_mg3743` (tests/cli/expected/presets_unchanged_mg3743/hashes.txt, `midigenesis generate --preset <id> --seed 1`): 16 of 57 rows re-recorded. They change only through this rule (the same profiles as above; industrial_metal is not in this list).

| Preset | Old sha256 | New sha256 |
|---|---|---|
| progressive_trance | ec6225cd8d59440a7178927db29d86609733a0c8e0c2513fa8d7904b3e8ec7ef | c4fb82931b420afed3cc0ea17f4a0af3d1c59636ddc67070639af8f1ec1e9791 |
| techno | d8ddcb2d7a0325bb11e9953506fb3d8e3a62f5db2a4b4c2f9a2fb712af347f39 | f3a62a14f383ffdbb813b6d32beef0896be412531a6bb3a8ad65c9941b8fde3b |
| ambient | 7b7ba1cd5e86ca3a7ce082a0b041a82fea8b6420e877b9071e77b3c48e92d2bb | 58a9a1751688de6fb5154703c02f1fd9a09d97961f3db9bd5e7c19c4a164ec40 |
| experimental | 900d0a512d1a505f618811b27eeec13cdb3fcd20b1b8d59c585c29a813e66354 | 29a189fb4b95eb4dad47ba91256ebfc306a587583a3d90c23e1244c4755e5c61 |
| drum_and_bass | 092e10f239f8d25737f3d7c1ba68e0771bf10e9b2673dfaaf8c8ee428cda33db | 6f1cb528aac6d8b1fba899ee032ec9fdaaf258e5f233edcf9f13542d8953df88 |
| halftime_bass | 8362719a8fad1ffedbc7086706638e3f8ba6b1c31dda9750a301aa64b04c4477 | a16e3c84defe732e53ae4d2f3b301935667e6739ec84377274c4be933ea17dee |
| breakbeat | 446935840b7eacd9251d8c6bf2bc928c90187a6442473fdd7bc1885bbd1abc3b | 93ab388f7dcfb6a9fb8a9e2bff9d8939ef8b66a4a4fa09b76d046a61258f4867 |
| uk_two_step | 312e04e6598b919b45e5ff5c37408ea0e03ac56e3504ecc66d1a58b5a116b8cd | 9f53ef7bd4f34a8ff88deb554f03f6e0d2be642e418cf229efb3a90d58eec4aa |
| electro | 9c447e6e00f6331a424c9ce77e4a9e086099931881ec750cda88cb2dac71a2dd | 025ccd864aadeb4c66b009b64c71ae2ff4255e8663d5c45427936a40494752fa |
| downtempo | d0259eaca1195013e47274d0f2126b67c7012533263658c073c098d6c15c1a38 | fa14fd439da107e154ae8765f50e81cae6a601cd34b604ce1c9fc4adf9b11eb1 |
| trip_hop | ee1190469b7a2aca02a3af61afc17a73641bbe1461c1c210d9ff05771188ec3c | 1b7229ab37347d0f5770e50c00959ad6e1eb5ae4b688de010e27fcf4090f51fb |
| dark_ambient | 70b4dc8baac4b8a3c9bd1dc19878924028399857b6772615a3f6c244be2af7f3 | 06989b8de973cceb741cf6905c187a0a4451dee648d7887016e7aacf2f29c199 |
| generative_ambient | 10b5478f12a91ce52437b4627d4c110583ee7d3dec2a093c61e80a4038261869 | 55de15b813913f0a273f8c123cd5f2e7def1aea55bc6369c9117845d8f4b3aed |
| boom_bap | 078e7e817f9305dc7115aac9aa2e6428d8fbd26480cf240fac2c73dd379615be | d693ea3a11febe0cd2650066a4f6d3ace980ae91b8922fbdc2dea635aaa1f461 |
| lofi_hiphop | 0ae121b0b2d68d4d5d016900b9b6af95bfd32fbf135755c1d27edc6505b6c4e6 | 0820e1e00ae3ba032f82d6628954b8d036f35950d15068ba4e0798774851a451 |
| trap | 61d1709227c9c459d5363177b510e7b0bde9105d7adaa2a4e9c122aa2c974616 | e4cdee075b1f4a5074c1ad6a9316211a42cd72241c19f403b517a3c77916c864 |

Other goldens re-recorded. Each one changes only through this rule; the other tracks are identical by construction:

| Golden | Item | Old | New |
|---|---|---|---|
| tests/cli/preview_fit.cmake | `generate --seed 4 --bars 8` g3.mid | b0a627c0cf85dc31eb7cff328bf599e369989f76f6152956cd39a8d90e3bcadb | 70336f7384f2bee353893a28c6181802bf0de53ba678b553fc65ee1bb47ae918 |
| tests/journeys/r6/goldens/cli.txt, mcp.txt | compose proposal hash | 58b4b84fb023b5a4a5c1d107883630efa80ff05a293913b376e16aed0e3d1ac3 | 621b47bea0c49d90181c835ab2e05764823417e3505885529076ca9ebfc32b92 |
| same | promote envelope/content hash | c3c0e40ea1e41f82eb96f7b3c2b0f2f93a5c50b8a57e63bb71104658a92e9761 | 2cf7cf4ac06a3b17e5a66743085be2454e27245b30ffa9db40ad575ed21b1226 |
| same | promote score hash | ec895a3e2854656e22cbfd5b7a10710f1f2c7ef22fc4d08ed11eb8a1ae79870e | 84b9a139139a0b3127979c5b3fba85cbef32837c1ab9c61150f266242ee87f6f |
| same | m-compose notes | 6934 | 6928 |
| cli.r6_studio_analyze_composite (fixture a = techno seed 7) | studio analyze report | 3747269a162073bc895abbceb742d708e6166069ff2d572173a2a45a56769528 | 1bc157c82a6166f1bf69eb67b8a554cb96d2aeb0c9133b70e9e5cc6573a1e6cc |
| same | studio analyze --all report (tests/fixtures/r6_registry_report/analyze_composite_all_report.json) | e202d697bc61c1bb9ee8feedc3fe2cbd45fb604363e8e281f175ea1a3e501fac | 54bc490537ad748afeb4b712923e9c9d81b71e06c32dde3884e702187fd39f2c |
| same | legacy analyze | 0875593e7561f22de9a37036d4aa2baa547f754d5217e0e70e09ba6df6c9a4f3 | 883935806df7fef1eff7e8caab465894ffc7114974d0ff8e59bf681bbeed27bb |
| same | legacy analyze --weights jazz | 0ad0c59ec3cf1be09b242f793b1cc29fe5a0e62189e88315aa7a769987df579e | dfd536d563392255cd54a052499153ff22f3cda089edcb0d797bf6be762fdea8 |
| tests/fixtures/mg1127/defaults-identity.json (+ pins-manifest.json entry) | fullsong mock final song hash (plan_only, tool_use) | fa0fce46ebf1bfb3f6c773acf9aabb9ac2aff020ff0c6bb716d2812d4838ebac | 6334836003dd359ea6feb50da04a2557983777c794f30ed9e186944595a54e50 (request digests unchanged) |

### After the gate-2 join (fef55f1646), added 2026-12-31 for T015

Read from the seven commits below and their parents, not from a new run. Every earlier value stays in the repository and is still checked where the text says so.

**Censuses** (d08c6b7c28). `regression.x1_census` reads tests/fixtures/x1_census/hashes_v3.tsv instead of hashes_v2.tsv: 21 of 132 rows differ, all `generate`. `regression.x8_contour_wave_census` reads
tests/fixtures/x8_census/contour_wave_v2.tsv instead of contour_wave_v1.tsv: 6 of 9 rows differ. The earlier tables are kept.

| Table | Row | Old sha256 | New sha256 |
|---|---|---|---|
| x1_census | B04, seed 1 | c3011cef61d15967438ba9eecd1626da3cbb97f3381d21d9d40a60f9a87fbd42 | 555df2872b869720d8452009368aecf83754d647d3aaac716ffc22458ad564d3 |
| x1_census | B04, seed 2 | d4e0686356cea18af6ae392aef7bd4e760dcbe79864af0a95e9446e7ef3fde17 | 591d99c11aa0be7db6e84f10c8736cb23020b9e61f671a2d5a4a256d145b66b5 |
| x1_census | B04, seed 3 | 2937521137c93dc0e80cffaed0a28cedbddb0b27b6fcff45197eefb61c07b21b | 9773d9ff423dacd7723ff8f874e515aae13a22c58deb28b21ee5a2413f4ebffb |
| x1_census | B05, seed 1 | ca330f95a7491882e6e7524a929992ce0bd654d5a7fea4ba179eb584736fb46e | 54bcbcdbd5332b6ed25ba4f0fc4f5104f4ab041ddc36848900faea25f93b8289 |
| x1_census | B05, seed 2 | 53784015ab8aeff9814c52343e96d1d502fc81545dba35d61094a2fe6cb49755 | b89e90d4df522469302b26823fa8ed24e3e59dd06e9082884633dc7daec01a34 |
| x1_census | B05, seed 3 | 7c0a3261615b1ba4e153ae528dff3abc11a31a6c53fb9104fc18e994787e6d09 | eb2e61c1dc08853217a121fc7734a1466136ac14defb46ce47cd88b14f29809e |
| x1_census | B07, seed 1 | 66cbabed8103bb42a71a1c2d635b0c28a4d805859d9503e823e2502d822229fb | 529894a4429e977b1d2c8b259387a8e2ba6c698d694dfe0b96449cc79e181948 |
| x1_census | B07, seed 2 | 4ec671edec070830acb3627aa09fbe6c539d255b3a1d79b7c1709b8e2efee893 | aa705f11f7edf9bd249bcd44c86b18e58c7bb4035dc660a4720314d5c1ba2704 |
| x1_census | B07, seed 3 | 9a80a661f9f2f7123f9cee902ec21996fddeb7fc2c328ce87d83e8e6eaf01317 | c09ba42b1e40e8b111efb04c592ceed700e15d430e62833db830be4c66ab1634 |
| x1_census | B10, seed 1 | 4d698cb88be30e47c0a1723f50ff92c62adf8673e391a1b1d3fafdf663bcb5e5 | 4510fb429daed77e56d3e62281147a1bc0ab2074f1e25448393171e84b30de71 |
| x1_census | B10, seed 2 | 2acc6c0ff06cfd8eae394d2a1e593a82da2e0de719d5cf6e0bcf03e33b35b4b1 | fb03b51f4db4a1d5aee1c2c22235e61eab2fcb2c39167799292b654b8ef0a833 |
| x1_census | B10, seed 3 | 4b8dc204e4fe432fecd5e872130b2a34c8e65dc0681d561ce4921e085bb548da | b162583c18fbade3e4f009c48ce4375593d1e772e5aa01db460085e25a5ad7f5 |
| x1_census | B12, seed 1 | cb907ae59a0e145904830adc74dfff9ec6e89696f5160d2de26cfe3785e31a7b | d9c6cd54724146f094bd016f50a23be0f50aafd845b5371d8d0c6c90d990744f |
| x1_census | B12, seed 2 | 7b7ecfa25ccf775c59f337b2d7025eb765a6ce60d4d23e3c9b83b7bacddb599d | 478d99954067fc690aeec80a2a2c29d01097ae430dfb97ca870fc47b894d37f3 |
| x1_census | B12, seed 3 | fe883c5ec959da06b13a9a86d1ddd0c1286e3d8c2ac8d988395b7b992e3c9685 | 6818ae94188f7ce50f21534add4b6af3c3ce5babeb5982e9e47b3a886cbed523 |
| x1_census | B19, seed 1 | 22d5385924f0a27024d81e1fdc596e50e42a714508680d4f651e32465dc49b64 | e3d54486cdf4dd0b90fd4f525029723fb074806f718a190144d9b7ad0f9db584 |
| x1_census | B19, seed 2 | 1e609746e592e1d84424b94de5cd45015340dba021f59fdbd98c94d5e0931e96 | 6f4a32a1165f6bddf781568fe42d4dbcd6adb44461fa91591d54b65535088144 |
| x1_census | B19, seed 3 | c5c5716b744d95186dfb51bc25ad9e31850ddfec9b028ed972d0dcc38f6c893c | 0a5c3da9c69a82db1016860424a47bcb54ed329fd7b09653f253a80b4b57a771 |
| x1_census | B24, seed 1 | ca3fbe072ee39c95e9c27d4fbfaa7d465e721ca709f6dbaf9d4b20dd5a6a343a | fb4788a24b45dcc190dabc1d466450e422273df713bc3ab510e02ad9ff9b9901 |
| x1_census | B24, seed 2 | cccd6d785708f209159adf43af57dbd7f68931b16cbf501f4abd3fb8404bb959 | c9c3317dbfe19cdf222c99cdd1bc5377be50bf4d58a5479704f71ba17973bc1c |
| x1_census | B24, seed 3 | 3fe32b7a514fa67e17ee04b4c6a55f9b76427661532dc956b306f1f8d556e8a8 | e9d23c534594b45761db6b29f67e91920592fecef25a87e231be54eb709a8529 |
| x8_census | progressive_trance, seed 1 | 2c163fb67bb3c4db0d1fcd1b3879396c8ead181832faa18d80faac3036120844 | 819755fa158f61569f8dd2c921127528ccea27c54f7c372b7fbd9e8cf4695641 |
| x8_census | progressive_trance, seed 2 | 115dd5b182c6b341089cb363ce2442b147fbb18d2b34a50f0a8a9d3fd1b6ad13 | 5ddaa9463696b3c292c825f25535f5500775c77a4f362659f626381646a19e6d |
| x8_census | progressive_trance, seed 3 | e23dbca3191ec906049987f6fa8d7e8167fe84523763f57a84bb123114e1d485 | 9e61a2b7dd4bb070a5a35402ffb7fb2333acf66c9f92aa85f66c3604e942ec45 |
| x8_census | ambient, seed 1 | 723403bdb477c78b16a4c852aacd7ea3a75df8394c5b68d75a85e1105d31ad50 | b072c5094a32bf1fb546db4bd8062732a6fdcdb8ece6a29edf295390d29b66ca |
| x8_census | ambient, seed 2 | 8b9e6bd39bc1b3e14adb939be4e09b79807551119530b8e81d00df239e359140 | 9fab2ed7c3495bf2988d594769492dd8ee8ead2061026caa732365073d945503 |
| x8_census | ambient, seed 3 | 22ca62bafba85af1ad83118441b11bbdcff4a76651cb178ca1907ea6ecece36c | b179f76c995cf7323bada43fbb50bb87ef101c3f2514992b04d6bc148497e332 |

**Library pins** (26c7172e37): tests/fixtures/regression/library_v7.txt is new; library_v6.txt is unchanged and is checked by the earlier rule. Four of its values differ:

| Pin | Old | New |
|---|---|---|
| gen.synthwave_short, midi_sha256 | c9416f7fd85e67da3fe68fe84b829a849c663b0756999498088ab6740a6bc003 | da9b3fd11774b304d4fbea8959d0695fe8153f75a16136e8bc256bf8de53a730 |
| gen.synthwave_short, notes | 1037 | 1031 |
| evo.evolve_small, best_score | 0.652061856 | 0.659803922 |
| evo.evolve_small, best_midi_sha256 | b899306bf0e99157d077afa409660462ecbdab109d31278c15e3f8be6837bd2c | 1301a0e1f661162d591a29995c4b10d2be7e724e814567e314f4addf89930139 |

**Song and report pins** (6bfef70223, 435f93c435, d4af551c24, 9d9f64f4f9):

| Golden | Item | Old | New |
|---|---|---|---|
| tests/journeys/r6/goldens/cli.txt (3 lines), mcp.txt (1 line) | promote envelope and content hash | 0977027fa6bb82d25f4d0218e4116ca0b032031f426421503a2cdf79b5f9729b | bae5f3ba254091715533ec904ac3134189014321478ef42a53c2fa3c25cf83f3 |
| same (1 line each) | promote score hash | 4c6ceea7589a453349f0d5af9322ba275463e7466bf704e67e48a2aee6e225ec | ea9b7f2d7009cdb6c8fe95b5038d03137d1c1126874f8c3b6b2ee76caa61df44 |
| tests/core_standalone/compose_route_check.cpp (new pins, both rules) | journey song, seed 7; lead notes 948 and 942 | 58b4b84fb023b5a4a5c1d107883630efa80ff05a293913b376e16aed0e3d1ac3 | 621b47bea0c49d90181c835ab2e05764823417e3505885529076ca9ebfc32b92 |
| tests/core_standalone/musicxml_fidelity_check.cpp | score of the generated song | 77f53ff827e417b80851bd22251466244e6631643c399a332493f6005f056bfd | 391e17fbfa31bb0bbf9dd709bf941447a8298fb9fe5830c818c0974e1794ac0c |
| tests/core_standalone/rhythm_guide_check.cpp | techno, seed 1 | d8ddcb2d7a0325bb11e9953506fb3d8e3a62f5db2a4b4c2f9a2fb712af347f39 | f3a62a14f383ffdbb813b6d32beef0896be412531a6bb3a8ad65c9941b8fde3b |
| same | techno, seed 7 | 105c8668d12efcb4b9b574634b75588765f13356da144724be38b67b33743878 | 1b960dd22f2c6ea52b7bf320c4146a7456d09b94e646a7555ed0f2cd8ff0e067 |
| same | progressive_trance, seed 1 | ec6225cd8d59440a7178927db29d86609733a0c8e0c2513fa8d7904b3e8ec7ef | c4fb82931b420afed3cc0ea17f4a0af3d1c59636ddc67070639af8f1ec1e9791 |
| same | progressive_trance, seed 7 | c50e980fb64e0d0bf5098f5d52183d063d5f64c59eebc5d0f6ca64bf7bd764f0 | 7ef1957ee7788f8f0d3f412c1ef2457a281e540b58ecb3b231a4e3add9de16ab |
| cli.r6_studio_analyze_composite | `studio analyze --all` of techno seed 7: the earlier rule (pin `_pin_all`), the new rule (pin `_pin_all_new_rule_windows`) | ef8983b51a25ff13915bb94833c6d60a080e3b82805d3eb90a4428fdf94529e4 | 096a9c0e91b6588e191f69cfea3a47c80b093eff52737658267e0f4b9e645402 |

The MusicXML and rhythm guide checks still ask for every old value by the earlier rule. The two promote hashes replace the ones in the table above: other work changed them again before the gate-2 join.
The commit ef0995f3ac changed note counts in documents only (two examples with 6 and 12 theme notes fewer), no pin.

Kept on the earlier route (`themeBelowEntryEnergy = true`) because they are frozen records of one reference song:
tests/support/metric_reference_fixtures.h `reference_trance`, and the AutoCreator reference fixture in tests/unit/test_song.cpp
(the same progressive_trance seed 2026 song). With the new default, that song states its theme in 2 sections, not the 3 that
the AutoCreator fixture asks for. Follow-up proposed to the lead: choose the theme sections among
those at or above the theme track's entry energy, so that three statements remain.

## Metric (CHART-read) changes in pinned files

- The pinned `studio analyze --all` report is unchanged by this feature. Since 9d9f64f4f9 the test reads it from the same song made by the earlier rule, asked for by name, so
  tests/fixtures/r6_registry_report/analyze_composite_all_report.json and the Linux and macOS runtime pin sets keep their values. The report of the new song has a pin of its own,
  on Windows only (`_pin_all_new_rule_windows`). The rows "studio analyze --all report" above and "Windows is re-recorded here" in the table of requirements describe the state
  before that commit. The glibc and macOS values
  of that pin are still to be recorded on those systems.
- The frozen metric baselines (tests/fixtures/metrics/baseline_v1.txt, baseline_v2.txt and the runtime-pins metric
  baselines) are unchanged. Their `reference_trance` fixture (tests/support/metric_reference_fixtures.h) keeps the earlier
  route (`themeBelowEntryEnergy = true`). Measured with the new route, its `longform.theme_recurrence` would go from 0.5
  to 0.333 and about 25 other metric values would move slightly.
- No lock-r2 or Music folder is touched.

## Goldens and pins changed after the gate-2 join (T015, written 2026-12-31)

Read from the diffs of the MG-3844 commits after fef55f1646; nothing was run. Hashes are the first 16 digits of the SHA-256;
the named files hold them in full. The earlier versions of the census and library files stay in the repository.

### d08c6b7c28: censuses

tests/fixtures/x1_census: old in hashes_v2.tsv, new in hashes_v3.tsv. 21 of 132 outputs change (`generate`, brief and seed).

| Brief, seed | Old | New |
|---|---|---|
| B04, 1 | c3011cef61d15967 | 555df2872b869720 |
| B04, 2 | d4e0686356cea18a | 591d99c11aa0be7d |
| B04, 3 | 2937521137c93dc0 | 9773d9ff423dacd7 |
| B05, 1 | ca330f95a7491882 | 54bcbcdbd5332b6e |
| B05, 2 | 53784015ab8aeff9 | b89e90d4df522469 |
| B05, 3 | 7c0a3261615b1ba4 | eb2e61c1dc088532 |
| B07, 1 | 66cbabed8103bb42 | 529894a4429e977b |
| B07, 2 | 4ec671edec070830 | aa705f11f7edf9bd |
| B07, 3 | 9a80a661f9f2f712 | c09ba42b1e40e8b1 |
| B10, 1 | 4d698cb88be30e47 | 4510fb429daed77e |
| B10, 2 | 2acc6c0ff06cfd8e | fb03b51f4db4a1d5 |
| B10, 3 | 4b8dc204e4fe432f | b162583c18fbade3 |
| B12, 1 | cb907ae59a0e1459 | d9c6cd54724146f0 |
| B12, 2 | 7b7ecfa25ccf775c | 478d99954067fc69 |
| B12, 3 | fe883c5ec959da06 | 6818ae94188f7ce5 |
| B19, 1 | 22d5385924f0a270 | e3d54486cdf4dd0b |
| B19, 2 | 1e609746e592e1d8 | 6f4a32a1165f6bdd |
| B19, 3 | c5c5716b744d9518 | 0a5c3da9c69a82db |
| B24, 1 | ca3fbe072ee39c95 | fb4788a24b45dcc1 |
| B24, 2 | cccd6d785708f209 | c9c3317dbfe19cdf |
| B24, 3 | 3fe32b7a514fa67e | e9d23c534594b457 |

tests/fixtures/x8_census: old in contour_wave_v1.tsv, new in contour_wave_v2.tsv. 6 of 9 outputs change.

| Preset, seed | Old | New |
|---|---|---|
| progressive_trance, 1 | 2c163fb67bb3c4db | 819755fa158f6156 |
| progressive_trance, 2 | 115dd5b182c6b341 | 5ddaa9463696b3c2 |
| progressive_trance, 3 | e23dbca3191ec906 | 9e61a2b7dd4bb070 |
| ambient, 1 | 723403bdb477c78b | b072c5094a32bf1f |
| ambient, 2 | 8b9e6bd39bc1b3e1 | 9fab2ed7c3495bf2 |
| ambient, 3 | 22ca62bafba85af1 | b179f76c995cf732 |

### The other commits

| Commit | Golden or pin | Old | New |
|---|---|---|---|
| 26c7172e37 | tests/fixtures/regression: library_v6.txt, now library_v7.txt; gen.synthwave_short midi_sha256 | c9416f7fd85e67da | da9b3fd11774b304 |
| same | gen.synthwave_short notes | 1037 | 1031 |
| same | evo.evolve_small best_midi_sha256 | b899306bf0e99157 | 1301a0e1f661162d |
| same | evo.evolve_small best_score | 0.652061856 | 0.659803922 |
| 6bfef70223 | compose_route_check.cpp, journey song, 948 and 942 lead notes (new pin pair, both kept) | 58b4b84fb023b5a4 | 621b47bea0c49d90 |
| 435f93c435 | tests/journeys/r6/goldens/cli.txt and mcp.txt: promote envelope and content hash | 0977027fa6bb82d2 | bae5f3ba25409171 |
| same | promote score hash | 4c6ceea7589a4533 | ea9b7f2d7009cdb6 |
| d4af551c24 | musicxml_fidelity_check.cpp (both kept) | 77f53ff827e417b8 | 391e17fbfa31bb0b |
| same | rhythm_guide_check.cpp, techno, 1 (both kept, as in the next three rows) | d8ddcb2d7a0325bb | f3a62a14f383ffdb |
| same | techno, 7 | 105c8668d12efcb4 | 1b960dd22f2c6ea5 |
| same | progressive_trance, 1 | ec6225cd8d59440a | c4fb82931b420afe |
| same | progressive_trance, 7 | c50e980fb64e0d0b | 7ef1957ee7788f8f |
| 9d9f64f4f9 | r6_studio_analyze_composite.cmake: the --all report by the earlier rule (`_pin_all`; before, it held the new song's report) | 096a9c0e91b6588e | ef8983b51a25ff13 |
| same | the --all report of the new song (`_pin_all_new_rule_windows`, Windows only; the value `_pin_all` had) | none | 096a9c0e91b6588e |
| same | the file analyze_composite_all_report.json (SHA-256 of the file) | c99443ea4f2dc747 | 51eaceb4dfacef30 |

The journeys' promote hashes in the table further up (2cf7cf4ac06a3b17 and 84b9a139139a0b31) had already been replaced before
the join by c9c5aafa9d (MG-4159 and MG-4120), so the old values here are that commit's. Commits 2d85f483fe and 4945ab88c6
change no pinned value.
