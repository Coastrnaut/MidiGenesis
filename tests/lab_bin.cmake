# Build proposal B5: research binary drop (scripts/lab_bin_drop.py). Included from tests/CMakeLists.txt. The check runs
# on fake executables in a temporary git repo; it never touches the real build tree or out/.
if(Python3_EXECUTABLE)
    add_test(NAME governance.lab_bin_drop COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_lab_bin_drop.py")
    set_tests_properties(governance.lab_bin_drop PROPERTIES TIMEOUT 300)
endif()
