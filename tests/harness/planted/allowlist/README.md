# Planted allow-list registrations (MG-966)

Read only by the self-test of `governance.r7_test_oracle_allowlist`; never built, never part of the real scan. Each
folder holds one `registration.cmake` and its sources, and each must be reported with the kind named below.

| folder | defect | expected kind |
|---|---|---|
| subject_header | the source includes the header of the function it checks | subject |
| unlisted_link | target_link_libraries adds a product library not on ALLOW_LINKS | link |
| helper_indirect | a local helper header includes the subject header | subject |
| missing_lists | registration without ALLOW_INCLUDES / ALLOW_LINKS | lists |
| product_symbol | a `mg::` name used without a header of that area listed | symbol |
| unlisted_include | a product header that is not on ALLOW_INCLUDES | include |
