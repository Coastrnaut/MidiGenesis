# Quickstart: verify MG-3635

Through the build and test tokens (CLAUDE.md slot rules), Release only:

```
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmd //c "start /belownormal /wait /b cmake --build --preset agent-ninja-release --target test_experiment_monitor -j 8 & call exit %^errorlevel%"
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -DPOOL=test -- cmd //c "start /belownormal /wait /b ctest --preset agent-ninja-release -R ^test_experiment_monitor$ & call exit %^errorlevel%"
```

Expected: all test functions pass offscreen (QT_QPA_PLATFORM=offscreen is set by the test registration).
By hand: `midigenesis_studio --monitor <experiment folder>`.
