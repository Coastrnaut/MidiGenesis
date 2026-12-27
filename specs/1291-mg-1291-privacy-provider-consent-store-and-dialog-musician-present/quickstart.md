# Quickstart: MG-1291
`ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(backlog\.mg_1291\.ac01_switch_disclosure_cloud_offer|core\.online_offer|core\.r6_online_offer_withdraw|core\.shell_start_screen)$"`
Expected: the new check prints `mg1291_disclosure_offer_check: OK`; the existing online-offer checks unchanged.
