#!/usr/bin/env bash
# Compiles every sketch under SKETCH_ROOT against this working tree and fails
# on a compiler warning reported in a file of the tree. Warnings of the
# Adafruit drivers and of the Arduino core do not count.
#
# Both compile jobs of .github/workflows/build.yml run it, after
# arduino/compile-sketches has installed the core and the libraries; there it
# first fails when a library is not at the version that LIBRARIES in the
# workflow pins. It reads:
#   SKETCH_ROOT          the folder searched for sketches, relative to the tree
#   OWN_WARNINGS_LEVEL   the --warnings level; "default" when it is not set
#   OWN_WARNINGS_ELF_DIR a folder to keep the ELF file of each sketch in, as
#                        <Sketch>.elf, for extras/ci/no-logger-cost.sh; none
#                        is kept when it is not set
# Every compile also passes OWN_WARNINGS_FLAGS below.
#   ARDUINO_CLI_VERSION  the arduino-cli release to download (CI only)
#   ARDUINO_CLI_SHA256   the SHA-256 that release publishes for its
#                        Linux_64bit archive (CI only)
#
# Outside of CI it uses the arduino-cli on the PATH, or the one ARDUINO_CLI
# names, with the core and the libraries installed for it. It first names
# each library that is not at the version LIBRARIES pins, as a warning that
# leaves the result to the compiler warnings alone:
#   SKETCH_ROOT=examples bash extras/ci/own-warnings.sh
set -eo pipefail

: "${SKETCH_ROOT:?names the folder of the sketches}"
OWN_WARNINGS_LEVEL="${OWN_WARNINGS_LEVEL:-default}"
# Three warnings the default level leaves out: a function that ends without
# returning its value, a printf format that does not fit its arguments, and a
# format that is not a literal and has no arguments, such as a file name
# logged as the format. The two format warnings read the format string forms
# of the loggers, which declare their formats; the library's own lines use
# F() formats, which no compiler reads, so a review checks those. avr-gcc 7.3
# has the first two only from -Wall on, where the library is not yet free of
# warnings (the comment of OWN_WARNINGS_LEVEL in .github/workflows/build.yml
# names those known), and -Wformat-security at no level.
OWN_WARNINGS_FLAGS="-Wreturn-type -Wformat -Wformat-security"
root="${GITHUB_WORKSPACE:-$(cd "$(dirname "$0")/../.." && pwd -P)}"
cd "$root"
if [ -n "$RUNNER_TEMP" ]; then
  temp="$RUNNER_TEMP"
else
  temp="$(mktemp -d)"
  trap 'rm -rf "$temp"' EXIT
fi

if [ "$GITHUB_ACTIONS" = "true" ]; then
  # compile-sketches links its arduino-cli from a temporary folder and
  # removes the link when it ends. The core and the libraries it installed
  # stay where they are, so only the same release of the program is fetched
  # again. It is unpacked only when it has the published checksum.
  : "${ARDUINO_CLI_VERSION:?names the arduino-cli release}"
  : "${ARDUINO_CLI_SHA256:?is the published SHA-256 of that release}"
  archive="$temp/arduino-cli_${ARDUINO_CLI_VERSION}_Linux_64bit.tar.gz"
  curl --fail --silent --show-error --location --output "$archive" \
    "https://downloads.arduino.cc/arduino-cli/arduino-cli_${ARDUINO_CLI_VERSION}_Linux_64bit.tar.gz"
  actual="$(sha256sum "$archive" | cut -d ' ' -f 1)"
  if [ "$actual" != "$ARDUINO_CLI_SHA256" ]; then
    echo "::error::The arduino-cli $ARDUINO_CLI_VERSION archive has the SHA-256 $actual, not $ARDUINO_CLI_SHA256"
    exit 1
  fi
  tar -xzf "$archive" -C "$temp" arduino-cli
  cli="$temp/arduino-cli"
  export ARDUINO_DIRECTORIES_DATA="$HOME/.arduino15"
  export ARDUINO_DIRECTORIES_USER="$HOME/Arduino"

  # For its comparison compile-sketches checks another commit out and
  # returns to this one. A compile of anything else proves nothing.
  if [ "$(git rev-parse HEAD)" != "$GITHUB_SHA" ]; then
    echo "::error::The checkout is not at $GITHUB_SHA"
    exit 1
  fi

  # A package installed later can have replaced a pinned one with its
  # newest release; compile-sketches does not say so.
  "$cli" lib list --json > "$temp/libraries.json"
  if ! python3 extras/tools/deps-check.py --installed "$temp/libraries.json"; then
    echo "::error::A library is not installed at the version LIBRARIES pins"
    exit 1
  fi
else
  cli="${ARDUINO_CLI:-arduino-cli}"

  # A library at another version than CI's can warn and size differently.
  if "$cli" lib list --json > "$temp/libraries.json" \
      && ! differences="$(python3 extras/tools/deps-check.py --installed "$temp/libraries.json")"; then
    echo "Warning: not every library is at the version LIBRARIES in .github/workflows/build.yml pins;"
    echo "warnings and sizes can differ from CI's:"
    sed 's/^/  /' <<< "$differences"
  fi
fi

work="$temp/own-warnings"
mkdir -p "$work"
if [ -n "$OWN_WARNINGS_ELF_DIR" ]; then
  mkdir -p "$OWN_WARNINGS_ELF_DIR"
fi
count=0
while IFS= read -r sketch; do
  count=$((count + 1))
  log="$work/$count.log"
  if ! "$cli" compile --fqbn arduino:avr:mega \
      --library "$root" --warnings "$OWN_WARNINGS_LEVEL" \
      --build-property "compiler.cpp.extra_flags=$OWN_WARNINGS_FLAGS" \
      --verbose --build-path "$work/build" --clean "$sketch" > "$log" 2>&1; then
    cat "$log"
    echo "::error::$sketch does not compile"
    exit 1
  fi
  # The log names every file that was compiled. Without one from src/ of
  # this tree, another copy of the library was built.
  if ! grep -qF "$root/src/" "$log"; then
    echo "::error::$sketch was not compiled against this checkout"
    exit 1
  fi
  if [ -n "$OWN_WARNINGS_ELF_DIR" ]; then
    name="$(basename "$sketch")"
    cp "$work/build/$name.ino.elf" "$OWN_WARNINGS_ELF_DIR/$name.elf"
  fi
done < <(find "$SKETCH_ROOT" -name '*.ino' -exec dirname {} \; | sort -u)
if [ "$count" -eq 0 ]; then
  echo "::error::No sketch under $SKETCH_ROOT"
  exit 1
fi

# A warning is this repository's own when the file it is reported in lies
# in the tree. The drivers are in the libraries folder and the core is in
# the data folder, so theirs are left out. A header of src/ warns once per
# sketch that includes it; each is kept once.
own="$(cat "$work"/*.log \
  | awk -v root="$root/" 'index($0, root) == 1 && / warning: / { print substr($0, length(root) + 1) }' \
  | sort -u)"
if [ -n "$own" ]; then
  echo "$own"
  echo "$own" | sed -n -E 's/%/%25/g; s/^([^:]+):([0-9]+):([0-9]+): warning: (.*)$/::error file=\1,line=\2,col=\3::\4/p'
  exit 1
fi
echo "No warning from this repository's own sources at --warnings $OWN_WARNINGS_LEVEL with $OWN_WARNINGS_FLAGS. Sketches compiled: $count."
