# the tests that are expected to fail still print error messages to logs which is confusing

- STATUS: OPEN
- PRIORITY: 100
- TAGS: bug,scope

```console
$ ./nob -test
...
[INFO] created directory `build//test/`
[INFO] copying build//tatr -> build//test/tatr
[INFO] CMD: ./tatr ls ':bug and'
[ERROR] command exited with exit code 1

Compilation finished at Wed Dec 16 13:28:50, duration 2.13 s
```

Tests pass successfully, yet that error message is confusing. It's
comming from `cmd_run()` logging errors unconditionally.
