# mg_job_run (chore C6): runs one command in a kill-on-close job object so a killed build token wrapper leaves no orphaned
# ctest or cmake behind (see main.cpp). Never installed. MG-987: the runner lives in the platform seam (mg_platform,
# mg::platform::runOwnedTree); it links nothing but mg_platform, the C/C++ runtime and kernel32.
add_executable(mg_job_run main.cpp)
target_link_libraries(mg_job_run PRIVATE mg_platform)
mg_apply_flags(mg_job_run)
