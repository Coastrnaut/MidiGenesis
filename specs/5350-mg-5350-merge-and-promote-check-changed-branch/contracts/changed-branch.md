# Contract: what the person reads

BRANCH is the active branch, PLACES the changed places (at most 12, one a line, then "and N more") in the words of MG-5308.

| When | Text |
|---|---|
| Merge, changed branch (question, title "Merge from branch", No is the default) | "Branch BRANCH changed since this window last showed it:" PLACES "The merge goes into the branch as it is now. Your yes is for this version of the branch only." "Merge anyway?" |
| Merge, after No (text of the merge window) | "Not merged: branch BRANCH changed and you said no. Nothing was merged." and, when it is so, "The studio shows the branch as it is now." |
| Merge, prepared again with other rows or changes, or from a newer version of the source (before today's text) | "Branch BRANCH has a new version, so the merge was prepared again. Nothing was merged: look at it, then press Merge." |
| Promote candidate, changed branch (above today's question) | "Branch BRANCH changed since this window last showed it:" PLACES "Your yes is for this version of the branch only." |
| Promote candidate, after No with a changed branch (status line) | "Not promoted: branch BRANCH changed and you said no. Nothing was promoted." and, when it is so, "The window shows the branch as it is now." |

Rules:

1. No version is stored between the press and a yes, but for a pending edit of the person.
2. A question names only what changed since the version seen: the one shown (for a merge: at the first Prepare merge), or the one of the last yes.
3. With the same content none of these texts comes.
4. A call of Promote candidate that names the way ("stage") and so skips today's question still asks when the branch changed.
5. A song open for reading only gets today's refusal and no question about a change.
