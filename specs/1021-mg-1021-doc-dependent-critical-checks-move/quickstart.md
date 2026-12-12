# Quickstart: MG-1021

Build mg_repo_check through the token, then (test token): `ctest --preset agent-ninja-release -R
"^(governance\.ia_catalogue|governance\.ia_catalogue_negative|docs\.ia_catalogue_view|governance\.r8_dispositions.*|governance\.r6_repo_check_batch_parity)$" -j 4 --timeout 900`.
