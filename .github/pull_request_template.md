## What Changes and Why

<!-- What is different after this pull request, and the reason. Link the issue if there is one. -->

## Tested On

<!-- Nothing in CI runs on a Model 1, a shield or a panel. Say what you ran this on: board, shield revision, display provider and panel, Model 1 revision. Say as plainly what you could not test. If you ran one of the open hardware checks in `extras/bench/README.md`, name it and fill in its Result there. -->

## Checklist

- [ ] The native tests pass: `make -C extras/test`
- [ ] The examples that use the changed code compile for `arduino:avr:mega` against this working copy (`--library`, see `CONTRIBUTING.md`)
- [ ] Public names added, renamed or removed are updated in `Code-Structure.md` and in `keywords.txt` (one tab between the name and its type)
- [ ] The page of the class in `docs/` is updated
- [ ] The docs checkers pass: `index-check.py`, `sig-check.py`, `doc-check.py` and `readme-check.py` in `extras/tools/`, run with `python3` from the root (see `CONTRIBUTING.md`)
- [ ] A function that takes text has all three forms: `const char *`, `String`, and a form ending in `F` for `F()` strings
- [ ] No debug output is left in
- [ ] `CHANGELOG.md` records the change
