# Quickstart: Owner validation guide points to the moved DAW page

```sh
git diff --numstat origin/main -- docs/lab/owner/owner-validation.md   # 1 1
git ls-files docs/lab/reference/guides/daw-compatibility.md            # prints the path
git grep -c "docs/guides/daw-compatibility" -- docs/lab/owner/owner-validation.md   # no hit, exit 1
```
