# Quickstart: MG-1959

```console
midigenesis mgl validate tests/fixtures/mgl/mg1959/style_lofi.mgl --brief tests/fixtures/mgl/mg1959/brief_lofi.json
# exit 0
midigenesis mgl validate tests/fixtures/mgl/mg1959/style_metal.mgl --brief tests/fixtures/mgl/mg1959/brief_lofi.json
# exit 5, error mgl.sem.brief_style_mismatch
midigenesis mgl validate tests/fixtures/mgl/mg1959/genre_rock.mgl --brief tests/fixtures/mgl/mg1959/brief_lofi.json
# exit 5, error mgl.sem.brief_genre_mismatch
ctest --preset agent-ninja-release -R "^mgl\.genre_style_field$"
```
