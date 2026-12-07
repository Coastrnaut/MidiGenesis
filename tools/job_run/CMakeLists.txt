# mg_job_run (chore C6): runs one command in a kill-on-close job object so a killed build token wrapper leaves no orphaned
# ctest or cmake behind (see main.cpp). Never installed. Links nothing but the C/C++ runtime and kernel32.
add_executable(mg_job_run main.cpp)
mg_apply_flags(mg_job_run)
