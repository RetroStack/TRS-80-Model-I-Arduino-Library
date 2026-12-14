## What Changes and Why

<!-- What is different after this pull request, and the reason. Link the issue if there is one. -->

## Tested On

<!-- Nothing in CI runs on a Model I, a shield or a panel. Say what you ran this on: board, shield revision, display provider and panel, Model I revision. Say as plainly what you could not test. If you ran one of the open hardware checks in `extras/bench/README.md`, name it and fill in its Result there. -->

## Does a Sketch Have to Change?

<!-- No, or what a sketch written for the last release has to change. Such a change gets its bullet under ### Breaking in CHANGELOG.md. -->

## Checklist

- [ ] The native tests pass, plain and under the sanitizers: `make -C extras/test` and `make -C extras/test SANITIZE=1`
- [ ] A change meant to keep behaviour, such as a refactor, leaves the draw-call trace as it was: `make -C extras/test trace` before and after, and the diff of the two is empty (see [The Draw-Call Trace](https://github.com/RetroStack/TRS-80-Model-I-Arduino-Library/blob/main/extras/test/README.md#the-draw-call-trace))
- [ ] The examples that use the changed code compile for `arduino:avr:mega` against this working copy (`--library`, see `CONTRIBUTING.md`)
- [ ] Public names added, renamed or removed are updated in `Code-Structure.md` and in `keywords.txt` (one tab between the name and its type)
- [ ] The page of the class in `docs/` is updated
- [ ] The six checkers in `extras/tools/` pass: `index-check.py`, `sig-check.py`, `doc-check.py` (also with `--links`), `readme-check.py`, `deps-check.py` and `panels-check.py`, run with `python3` from the root (see `CONTRIBUTING.md`)
- [ ] A new example folder has its `README.md` and its `<Sketch>.wbench`
- [ ] A change to logging leaves the sketches without a logger free of log code: `extras/ci/no-logger-cost.sh` passes on the examples (see `CONTRIBUTING.md`)
- [ ] A function that takes text has all three forms: `const char *`, `String`, and a form ending in `F` for `F()` strings
- [ ] No debug output is left in
- [ ] A change a user can notice has its bullet in the entry at the top of `CHANGELOG.md` (see `CONTRIBUTING.md`)
