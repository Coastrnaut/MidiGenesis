# Data model: MG-3441

Slot branch classification (BRANCH against BASE):

| Class | Condition | Prepare does |
|---|---|---|
| new | no `refs/heads/BRANCH` | create at BASE, check out |
| contained | every commit of BRANCH is in BASE | check out at its own commit |
| unmerged | n >= 1 commits not in BASE | refuse (exit non-zero, names BRANCH and n) unless RESET_BRANCH=ON, then reset to BASE |
