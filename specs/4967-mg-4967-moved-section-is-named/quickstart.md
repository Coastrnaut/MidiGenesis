# Quickstart (MG-4967)

1. Build `mg_core_tests`, `mg_studio_tests` and `mg_qt_tests`.
2. `ctest -R "mg4967"`: the rule; accept, list and promote on a stored song; the approval inbox and its panel.
3. With each planted fault (a patch outside the repository) the named test is red; without it, green.
