#!/bin/sh
# Extracts the S5a helper source of the full-song runner at commit 3190b5597, verbatim (line ranges of that blob).
# Usage: sh extract.sh > reference_3190b5597.inc (run from the repository root).
git show 3190b5597:tests/tools/real_validation.cpp | tr -d '\r' > /tmp/rv3190.cpp
sed -n '3236p;3238,3239p;3270,3274p;3308,3311p;3360,3422p;3485,3497p;3770,3790p;3804,3813p' /tmp/rv3190.cpp
