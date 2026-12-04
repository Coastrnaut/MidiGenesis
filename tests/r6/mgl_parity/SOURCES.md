# MG-831 parity corpus: sources

Byte-exact copies of the RP-178 area-4 audit inputs (`out/rp178/area4/err/` of the research worktree; audit report
`docs/lab/eng-support/bug-audit/area-4-mgl.md`, commit e8071f7c). The plans were written for the audit (typical mistakes,
encodings and limits); they contain no copied music. Left out: `huge_themes.mgl` (2.6 MB limit plan, above the MCP source
bound of 262144 characters and the repository size budget; the parity test generates its own oversize source instead).
`.gitattributes` keeps these files `-text` (CRLF, CR-only, BOM, UTF-16 and binary inputs stay byte-exact).

| file | bytes | sha256 |
|---|---|---|
| bad_chord.mgl | 120 | 583407eaad88e17b6396c63da6dce5ab9008d2f411529f57585cc7670eb4c68a |
| bad_chord2.mgl | 112 | 99b2142cf67ed184e70450234a62259d9fcdbdd92fb5d658633c38ff51195dba |
| bad_duration_1_3.mgl | 106 | 88db40f0d3444fdbe68728970cf72c25f266399f9298fdf8a772d8a4b51ddbfb |
| bad_duration_decimal.mgl | 107 | 68e15daed01c1d084c851729dd233f345729c8b08de1f80e9696edd139d9dda4 |
| bad_duration_zero.mgl | 106 | f67fe43188378f6fbcb25dd2e3783afc01094474a3709d621362ff9365a6bccb |
| bad_key.mgl | 35 | fec0cf44171f0efdecfaa503028a61db5e79ec027828873660cbbcfc7e8a5d57 |
| bad_meter.mgl | 46 | 485160039f40238883806b452a5869329483ab26f969550e4e2259d06ec53019 |
| bom.mgl | 112 | d0c7c6db6b74e80cdd22c13171f62e71c5de40ba9c852e327a08fc24f0ee3fd3 |
| bom_err.mgl | 71 | f1191e6d2bf42763739490a6ab90badc1b23ae76743d46390f9da4458de1bdfb |
| channel_range.mgl | 134 | 68454f329dcaf34cedb11c84d88bfc6feec2c8d928c062d3d748246fdebd175f |
| cr_only.mgl | 68 | 8a15c43374b53b9a43e0c8a5510a8ef904af54a16d28560c85d550ebfa4ddf6d |
| crlf.mgl | 114 | 016f52ffe9e940700e5a85a88bfb01f0237efbadc5b105d9e2bd0b0285aa0c8a |
| crlf_err.mgl | 72 | 7b74ffc21f6ddddb408771341d09fdfde0251c71a12b3c99b78df4e96d778fde |
| deep_nest.mgl | 377 | 426c0477470d9601eb9fca6fbcedf404a79329b35ff1517b2b47b8cafc7e0807 |
| dup_section.mgl | 126 | 904b46dad7ae2a903ea4ee49767826b890332b286431f0337fe12c197301c8ff |
| dup_theme.mgl | 153 | e173f5990c54114cf509ac90d66e764e81cc28b62becb1f7f9b3588c00c635ae |
| dup_track.mgl | 151 | 13542d2117284ad61ca6e9d49852f801ba81a5d522409b4af0c0254e6a324d2e |
| empty.mgl | 0 | e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855 |
| empty_bar.mgl | 107 | d9f182d6e67a512268c15a3c8d3eac79866f72ac704eed364fcbd88f26d42ed1 |
| enharmonic.mgl | 131 | 16356f4103393012ea9fe72523d8dc28a38e7f8b24fc1e7971a0d052dfcdd059 |
| header_only.mgl | 6 | 1c35ed011fba4a135e6f46098f18984fff9607ad2f1c1ef92545225b2b2fb3f6 |
| huge_sections.mgl | 41644 | 49c447279b0879bdb289969fa5ddc33031ac00ceaf90ad5fe5831bb4902f6369 |
| junk_binary.mgl | 2560 | e392378f849d67bbb1a7bbec84f1098ae3faa751049c009a850130ce6073d91a |
| lock_out_of_range.mgl | 125 | 6b8d7bee4324ec8b11d90d4558bae55970daa438b154baf56b4ff1c12a6ed377 |
| long_name.mgl | 87 | cc23cfc98ef29a3031dc84bb3040346078d6875a6320e88c1ea43ce9fd226f5c |
| lowercase_header.mgl | 35 | 16fe58d14ca0d4fcda4904938108d28363e5889df8185afb97cdf7582015d5ab |
| lowercase_kw.mgl | 48 | e32b61b02fffd1b65d632e033bea7a7b7eb9349136360b8434001589826bad9c |
| missing_bar_count.mgl | 63 | 8b4dad90e633678bac1cfc272dc4ba125787e43b1c6282288bd4b27aef6e1f8a |
| missing_bars_word.mgl | 60 | 937015311d2c0a66a10f2ab9bc13d26e1da98d92031f40a7c9b4353ce2ed5f2a |
| nest8.mgl | 153 | d1f5378ee7e092c87e282adaa4141b3ab556b3afadf5a83152e28eb99e2595be |
| ok.mgl | 122 | ba645d63f115d320f28a3ebf76c52b51e8e9ad4e6241fce22f7b7fb38411520e |
| param_int.mgl | 129 | d08aa49815507394c2584c440d6e1fcfdb73c114ae94016ada41803e91811c17 |
| param_unknown.mgl | 127 | 00d65ae9568a29557ee5eb744fd3427f30527e4c5c713491bb5606121141f66b |
| patch_past_end.mgl | 166 | dc639f1fdc2f334ab4914c601108c335d8c201bf1c5242fec3470f2d150754f5 |
| patch_unknown_track.mgl | 147 | 3c626b1a91bf4e9cabeeb0256264fcf9c50dbd82633e76dd54ad22cc58bd8dfe |
| pickup_patch.mgl | 127 | 1e741f04f98f3cb96a4dc6dccf29fe5f2713a45254299e008a878bb0b05d287d |
| register_bad.mgl | 127 | bfd86246289c8fe6cfc314d8af25759f93652ccf4056296727948a282a99de0e |
| repeat_huge.mgl | 127 | 9d19e00976fe165951fa2c31fc643b80e19e38598ce5d572bfbe7c47ab07be6c |
| rhythm_count_mismatch.mgl | 102 | 3f354915dfc3325f9b608b18f246cfde4cad00e37f6fa70ed12d77a9016ec82c |
| section_many_bars.mgl | 114 | 7f15edd8e7cba90a0994f79de7e89dd2f8e131b781cb83994e651cc916865076 |
| section_unknown_harmony.mgl | 126 | 9a3a0a6cdf8370be840bea2846c7dffea4d6b14fd86aecb2a29f18688752fc66 |
| tab_err.mgl | 69 | 6c739b11c3b7f0a4a04e42d554d81c389762584d4309f083136558b21b083567 |
| tab_indent.mgl | 114 | b972252d72ea3e39d5614fbb7ca76265879347c70656725232ced7d175a123c7 |
| tempo0.mgl | 85 | fc8400e4fcc2ad43580b85d897dcf4d61ed9a921e8fae84bf3e7b2726627441e |
| tempo_huge_zero_bars.mgl | 90 | 7145a11d8cbcc91aae856ba1a4d962cc0e7ca99b112f6d2f733b33f7f7c8b030 |
| unclosed.mgl | 107 | 19d146f89d3c1d46578185a10c45ba5af2a956f9f4e7d69ad29e0dc02896e6ff |
| undef_from.mgl | 110 | 8ff603a485a7f6bfd6f4a7d2136a08a3392ba1d1d73ea0d3f465ef0c22965cd1 |
| undef_phrase_ref.mgl | 130 | a34a7838d5b20ad0719907a48efb5f0eb8f63f551af79648a8ecaf16f88513f0 |
| undef_theme.mgl | 69 | 88e34fef4bd9fd7be212cf498424faa896d87ba864912c60b3579c200b31c3c5 |
| unicode_comment.mgl | 133 | 7dadc84441586c4169cf781cd717d57b48a0e710b2d16649f5fc412da0b2082b |
| unicode_flat.mgl | 116 | 24b6f9190f8c5f721ff484eafc60360430bb1e463d461030ccf9ebb58d93fd88 |
| unicode_sharp.mgl | 115 | 064b4c96e4d571af487bee9632518fe4a87cddadc5842e82aed9d30f249a50fd |
| unicode_title.mgl | 133 | 2dc55d04aa2301b56bf73c53addb463b2a428d7ee40232f205f379146dc56807 |
| unknown_engine.mgl | 110 | fd68cd706c4dfaa0d9ab6662b807299d7455fa1d3615d22b8761cd3998f1afc0 |
| unknown_instrument.mgl | 128 | 311bb8e929ccde457d0bb01ffab02e50f8ee7f5fbb76bbc8b1832f6fddaec78d |
| unknown_role.mgl | 112 | e9a73e9e261e2d745a76805948eea68ecf9ab52dfcde49cac3362e333bad022b |
| unknown_section_ref.mgl | 146 | 15c0fb1f5049f4bb56572cfef49a90e1518ca2cfb1b24d2f9ce933ff73b6befc |
| utf16.mgl | 52 | 814b9664e6800901356eb68aed44ed11fc6ba16273034629bed37e90c2bb7060 |
| version2.mgl | 23 | 38ade01dcb1f76ffb20048f237c3dc954bb0a9ed3163d74be821ae8b03f76ab6 |
| whitespace.mgl | 6 | 1ee7eea2c47462b34ee214c016afd453a12dcfa64a7c3ae3be440ecdb7734646 |
