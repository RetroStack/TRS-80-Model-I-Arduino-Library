# Releasing

The steps that turn the state of `main` into a release of the library. A step marked **(owner)** needs a right or a decision that only the owner of the repository has: a push to `main`, a tag, and everything about the Arduino Library Manager.

## The State Today

- The library is not in the index of the Arduino Library Manager.
- Which versions have a tag is in the [Installation](README.md#installation) section of `README.md`.
- A release is committed on `main` and pushed; its tag is a later step of the owner's.
- `src/M1Version.h` and `library.properties` say which version the source is.

## Checklist

1. **Decide the version number (owner).** A version is major.minor.revision. Raise the revision for fixes and for additions that leave every sketch working as it did, the minor when a sketch may have to change, which is when the entry has a `### Breaking` section, and the major for a rewrite or a change of that size. The parts after the raised one go back to 0. 2.1.0 was a minor step: its entry has a `### Breaking` section.
2. **Write the version in each of these places.**
   - `src/M1Version.h`: `M1_VERSION_MAJOR`, `M1_VERSION_MINOR` and `M1_VERSION_REVISION`. `M1_VERSION`, `M1_VERSION_STRING`, `Model1.getVersion()` and the version in the start-up line of `M1Shield.begin()` follow from them; there is nothing more to edit by hand in the source.
   - `library.properties`: the `version=` line.
   - The `placeholder:` of the Library version field in every issue form of `.github/ISSUE_TEMPLATE/`; `config.yml` is not a form and has none.

   The native test `test_version` compares the others with `library.properties` and fails when one differs, naming the file. It also fails when the first heading of `CHANGELOG.md` is neither `## Unreleased` nor the heading of this version that step 3 writes.
3. **Finish the entry in `CHANGELOG.md`.** One entry per release, directly below the title of the file and above the entry before it. Between releases the entry is headed `## Unreleased` and collects the bullets of the changes as they land; this step gives it its heading:

   ```
   ## 2.1.0 - 22 November 2026 - Second Sweep: Correctness, Completion and Usability
   ```

   That is the version, the date of the release as day, month and year, and a title, with ` - ` between them. Below the heading come a few sentences on what the release is, and then the sections that apply, in this order: `### Breaking`, `### Fixed`, `### Added`, `### Changed`, and `### Docs` for corrections of the pages alone, which 2.5.0 has. A bullet under Breaking is a change that can stop a sketch from compiling or make it behave differently; where a sketch has to change, it says how. The bullets under Fixed and Added start with their area in bold, as in `- **Files:** ...`.

   [docs/Migration.md](docs/Migration.md) follows the entry. When the entry has a `### Breaking` section, Migration has a section of this release, with its line in the table of contents and a row in Where to Start: between releases it is headed `## Unreleased`, and this step gives it the version as its heading. A release without a Breaking section adds its version to the last row of Where to Start instead, as 2.2.1 and 2.4.1 share a row with the release before them.
4. **Bring the indexes up to date.**
   - `Code-Structure.md` lists every file, class and public name.
   - `keywords.txt` has every public name, with one tab between the name and `KEYWORD1`, `KEYWORD2` or `LITERAL1`.
   - The page of each changed class in `docs/`.
   - `depends=` in `library.properties`, `LIBRARIES` in `.github/workflows/build.yml`, `lib_deps` in `platformio.ini` and the tables in [docs/Compatibility.md](docs/Compatibility.md), when the version of a dependency changed, and the Board and Core table of Compatibility when the workflow changed the version of the core, `arduino-cli` or Arduino Lint. `python3 extras/tools/deps-check.py` compares them.
5. **Run the native tests**, plain, under the sanitizers and at `-O2` with GCC's overflow and format warnings as errors, as the native-tests job runs them:

   ```sh
   make -C extras/test
   make -C extras/test SANITIZE=1
   make -C extras/test CXX=g++-14 CXXFLAGS="-O2 -Wall -Wextra -Werror=array-bounds -Werror=stringop-overflow -Werror=format-overflow -Werror=format-security"
   ```

   Another GCC, such as `g++-15`, does for `g++-14`, but not `g++` on macOS, which is Apple clang and does not know these warnings.

   Where Arduino Lint is installed, run it as the lint job does: `arduino-lint --library-manager submit`.
6. **Compile the examples against the working copy and run the checkers**, as [CONTRIBUTING.md](CONTRIBUTING.md) describes, with `extras/ci/no-logger-cost.sh` on the ELF files of the examples. `--library .` matters: without it a copy of the library in the Arduino `libraries` folder is built instead.
7. **Bring `README.md` up to date.** Its installation section says which versions have a tag and whether the library is in the Library Manager. It names only the tags that exist: this release gets its tag after the push, and step 12 adds it.
8. **Commit on `main`**, with a subject such as `release: 2.1.0`, as 2.2.0 to 2.4.1 were.
9. **Push `main` (owner).** `.github/workflows/build.yml` runs on the push: Arduino Lint, the native tests, the docs checkers, every example and one sketch per display provider; the log of the compile job compares the flash and SRAM of every example with the commit before. A job that fails is fixed with a commit on `main` and another push, until every job of a run passes.

   ```sh
   git push origin main
   ```

10. **Tag the release commit and push the tag (owner)**, once every job of the run on `main` has passed. This can come later than the push; until then the release is its commit on `main`. The tag is the bare version, as the earlier tags are (`1.3.2`):

    ```sh
    git tag 2.1.0 <the release commit>
    git push origin 2.1.0
    ```

    The tag has to be on a commit whose `library.properties` has that version: the release commit, also when later commits are on `main` by then.
11. **Publish a GitHub Release from the tag (owner).** Its notes start with the `### Breaking` sections of every changelog entry since the last GitHub Release, so that whoever updates reads first what a sketch has to change, and link `CHANGELOG.md` for the rest:

    ```sh
    gh release create 2.1.0 --verify-tag --title "2.1.0" --notes-file notes.md
    ```

12. **Bring the tag statements up to date (owner).** The installation section of `README.md` says which versions have a tag, and `SECURITY.md` names `main` and the newest tag as the supported line, and the newest tag as it stands today. Change both to the tag just made, in a commit on `main`. `docs/Migration.md` and The State Today above point to the README and need no change.

## Registering with the Arduino Library Manager

This has not been done. The procedure belongs to Arduino and can change; <https://github.com/arduino/library-registry> describes it and is the reference. As it stands, all steps are the owner's:

1. **Settle the name first (owner).** The index identifies a library by the `name=` line of `library.properties`, which is `TRS-80 Model1` today. A release cannot change it once the library is in the index. When the lint job was set up, Arduino Lint had two warnings about this name: it contains a space (rule LP015), and `src/` has no header of that name (rule LS008). Warnings do not fail the job.
2. **Get the lint job green (owner).** The job runs Arduino Lint with `library-manager: submit`, which applies the rules for a library that is about to be submitted.
3. **Tag a release (owner)**, as in the checklist. The index takes its versions from the tags of the repository. Only 2.1.0 and later can be taken: the tags `0.92-alpha`, whose `library.properties` says 0.9.1, and `1.3.2` hold a `.development` file, which marks a library as not ready, and the checks of the index refuse such a tag.
4. **Submit the repository (owner).** Open a pull request against `arduino/library-registry` that adds the URL of this repository, `https://github.com/RetroStack/TRS-80-Model-I-Arduino-Library`, to its `repositories.txt`. The checks of that repository decide whether it is accepted.
5. **After the library is in the index:**
   - Change `library-manager: submit` to `library-manager: update` in `.github/workflows/build.yml`. The comment there says why it is `submit` until then: `update` fails every library that is not in the index yet (rule LP018).
   - Rewrite the installation section of `README.md`: an install through the Library Manager then works, and it offers the libraries named in `depends=` with it.
   - From then on a new tag is a new version in the index. A version that is in the index is not replaced: a correction needs a new version number.
