// MG-1210: test program `cli_bridge_server --pipe NAME` (mg_qt_tests). The paid-run client reaches the same entry point
// as `mg_real_run tool-bridge --pipe NAME` once MG-1215 wires the subcommand.
#include "mg_test_main.h"

#include "bridge_server.h"

MG_TEST_MAIN_ARGS(cli_bridge_server, int argc, char** argv) { return mg::clibridge::toolBridgeMain(argc, argv); }
