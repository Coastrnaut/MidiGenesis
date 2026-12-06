# MG-814 (R6-197) docs.r6_operator_walkthrough_no_settings: the desktop-app walkthrough asks for no install step
# (package managers, `claude mcp add`, `/plugin install`), no `.claude/` settings or hook edit and no permission flag.
# A line that states a negation ("no", "not", "nothing", "never", "without") is the rule, not a step, and is skipped.
# Planted copies: an install command and a settings edit are reported. `cmake -P` with -DPYTHON -DREPO -DWORK [-DDOC].
include("${CMAKE_CURRENT_LIST_DIR}/walkthrough_common.cmake")
mg_wt_clean(settings)
mg_wt_plant(install "" "\n```sh\npip install mido\n```\n" settings install)
mg_wt_plant(settings "" "\nAdd your permissions to .claude/settings.local.json first.\n" settings settings)
mg_op_report(r6_operator_walkthrough_no_settings "${MG_WT_SUMMARY}, 0 findings; 2/2 planted defects reported")
