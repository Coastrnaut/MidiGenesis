# Quickstart: MG-1020

Build through the token, then (test token): `ctest --preset agent-ninja-release -R
"^(cli\.r8_install_tree_offline|repo_check\..*289.*|.*no_python_tooling.*)$" -j 4 --timeout 900`. Expected: all pass.
