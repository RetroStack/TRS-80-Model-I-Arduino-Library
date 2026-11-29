# Releasing

The steps that turn the state of `main` into a release of the library. A step marked **(owner)** needs a right or a decision that only the owner of the repository has: a push to `main`, a tag, and everything about the Arduino Library Manager.

## The State Today

- The library is not in the index of the Arduino Library Manager.
- The repository has two tags, `0.92-alpha` and `1.3.2`. No later version was tagged.
- `src/M1Version.h` and `library.properties` say which version the source is.

## Checklist

1. **Decide the version number (owner).** The repository has no written rule for which part to raise. `CHANGELOG.md` shows the practice so far: 2.1.0 is a minor step and has a `### Breaking` section.
2. **Write the version in two places.**
   - `src/M1Version.h`: `M1_VERSION_MAJOR`, `M1_VERSION_MINOR` and `M1_VERSION_REVISION`. `M1_VERSION` and `Model1.getVersion()` follow from them.
   - `library.properties`: the `version=` line.

   The native test `test_version` compares the two and fails when they differ.
3. **Finish the entry in `CHANGELOG.md`.** One entry per release, directly below the title of the file and above the entry before it. Between releases the entry is headed `## Unreleased` and collects the bullets of the changes as they land; this step gives it its heading:

   ```
   ## 2.1.0 - 22 November 2026 - Second Sweep: Correctness, Completion and Usability
   ```

   That is the version, the date of the release as day, month and year, and a title, with ` - ` between them. Below the heading come a few sentences on what the release is, and then the sections that apply, in this order: `### Breaking`, `### Fixed`, `### Added`, `### Changed`. Each bullet under Breaking says what a sketch has to change. The bullets under Fixed and Added start with their area in bold, as in `- **Files:** ...`.
4. **Bring the indexes up to date.**
   - `Code-Structure.md` lists every file, class and public name.
   - `keywords.txt` has every public name, with one tab between the name and `KEYWORD1`, `KEYWORD2` or `LITERAL1`.
   - The page of each changed class in `docs/`.
   - `depends=` in `library.properties`, `LIBRARIES` in `.github/workflows/build.yml`, `lib_deps` in `platformio.ini` and the tables in [docs/Compatibility.md](docs/Compatibility.md), when the version of a dependency changed. `python3 extras/tools/deps-check.py` compares them.
5. **Run the native tests**, plain and under the sanitizers:

   ```sh
   make -C extras/test
   make -C extras/test SANITIZE=1
   ```

6. **Compile the examples against the working copy**, as [CONTRIBUTING.md](CONTRIBUTING.md) describes. `--library .` matters: without it a copy of the library in the Arduino `libraries` folder is built instead.
7. **Commit**, with a subject such as `release: 2.1.0`.
8. **Push `main` and wait for CI (owner).** `.github/workflows/build.yml` runs on a push to `main`: Arduino Lint, the native tests, the docs checkers, every example and one sketch per display provider. Nothing runs before the push.
9. **Tag the commit and push the tag (owner).** The tag is the bare version, as the earlier tags are (`1.3.2`):

   ```sh
   git tag 2.1.0
   git push origin 2.1.0
   ```

   The tag has to be on a commit whose `library.properties` has that version.
10. **Bring `README.md` up to date.** Its installation section says that the versions after 1.3.2 have no tag and that the library is not in the Library Manager. Change it when either is no longer true.

## Registering with the Arduino Library Manager

This has not been done. The procedure belongs to Arduino and can change; <https://github.com/arduino/library-registry> describes it and is the reference. As it stands, all steps are the owner's:

1. **Settle the name first (owner).** The index identifies a library by the `name=` line of `library.properties`, which is `TRS-80 Model1` today. A release cannot change it once the library is in the index. When the lint job was set up, Arduino Lint had two warnings about this name: it contains a space (rule LP015), and `src/` has no header of that name (rule LS008). Warnings do not fail the job.
2. **Get the lint job green (owner).** The job runs Arduino Lint with `library-manager: submit`, which applies the rules for a library that is about to be submitted.
3. **Tag a release (owner)**, as in the checklist. The index takes its versions from the tags of the repository.
4. **Submit the repository (owner).** Open a pull request against `arduino/library-registry` that adds the URL of this repository, `https://github.com/RetroStack/TRS-80-Model-I-Arduino-Library`, to its `repositories.txt`. The checks of that repository decide whether it is accepted.
5. **After the library is in the index:**
   - Change `library-manager: submit` to `library-manager: update` in `.github/workflows/build.yml`. The comment there says why it is `submit` until then: `update` fails every library that is not in the index yet (rule LP018).
   - Rewrite the installation section of `README.md`: an install through the Library Manager then works, and it offers the libraries named in `depends=` with it.
   - From then on a new tag is a new version in the index. A version that is in the index is not replaced: a correction needs a new version number.
