# Quickstart: MG-2112

ctest --preset agent-ninja-release -R "backlog.cap_0497" --timeout 900
Expect: ac01 and ac03 print "export_locked_bend: OK"; ac02 runs test_fault_corruption olderVerifiedRevisionExports (PASS).
