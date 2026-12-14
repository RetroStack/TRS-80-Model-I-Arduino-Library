#!/usr/bin/env bash
# Builds five sketches that must not build against this working tree, and
# fails unless each build ends with the error that names its fix:
#   four sketches for the Mega that call an SD function without including
#   SDCard.h, Model1.dumpMemoryToSD(), video.captureToSD(),
#   M1Shield.isSDCardInserted() and M1Shield.getSDCardStatus(), one each, so
#   that every stub of the library is reached by a build of its own: the link
#   error names sketch_needs_include_SDCard_h_for_the_SD_card();
#   a sketch that includes Model1.h, for the Uno: the #error of
#   src/port_config.h names the Mega 2560.
#
# The compile-examples job of .github/workflows/build.yml runs it after
# extras/ci/own-warnings.sh, whose checked arduino-cli it uses, with the core
# and the libraries compile-sketches installed. Outside of CI it uses the
# arduino-cli on the PATH, or the one ARDUINO_CLI names, with the core and
# the libraries installed for it:
#   bash extras/ci/must-fail.sh
set -eo pipefail

root="${GITHUB_WORKSPACE:-$(cd "$(dirname "$0")/../.." && pwd -P)}"
cd "$root"
temp="$(mktemp -d)"
trap 'rm -rf "$temp"' EXIT

if [ "$GITHUB_ACTIONS" = "true" ]; then
  cli="$RUNNER_TEMP/arduino-cli"
  if [ ! -x "$cli" ]; then
    echo "::error::No arduino-cli in $RUNNER_TEMP; extras/ci/own-warnings.sh fetches and checks it first"
    exit 1
  fi
  export ARDUINO_DIRECTORIES_DATA="$HOME/.arduino15"
  export ARDUINO_DIRECTORIES_USER="$HOME/Arduino"
else
  cli="${ARDUINO_CLI:-arduino-cli}"
fi

# sketch <name> <source>: writes <name>/<name>.ino in the temporary folder
sketch() {
  mkdir -p "$temp/$1"
  printf '%s\n' "$2" > "$temp/$1/$1.ino"
}

failed=0
# expect <name> <fqbn> <text>: the build has to fail, against this tree, with
# <text> in its output
expect() {
  local log="$temp/$1.log"
  if "$cli" compile --fqbn "$2" --library "$root" --verbose \
      --build-path "$temp/build-$1" "$temp/$1" > "$log" 2>&1; then
    cat "$log"
    echo "::error::$1 builds for $2; it has to fail with \"$3\""
    failed=1
  elif ! grep -qF "$root/src/" "$log"; then
    cat "$log"
    echo "::error::$1 was not built against this checkout"
    failed=1
  elif ! grep -qF "$3" "$log"; then
    cat "$log"
    echo "::error::$1 fails for $2 without \"$3\""
    failed=1
  else
    echo "$1 fails for $2 with \"$3\", as it has to."
  fi
}

sketch DumpWithoutSD '#include <Model1.h>

void setup()
{
    Model1.dumpMemoryToSD(0x3C00, 16, "X.BIN");
}

void loop()
{
}'

sketch CaptureWithoutSD '#include <Model1.h>
#include <Video.h>

Video video;

void setup()
{
    video.captureToSD("X.TXT");
}

void loop()
{
}'

sketch CardWithoutSD '#include <Display_ST7789_320x240.h>
#include <M1Shield.h>

Display_ST7789_320x240 displayProvider;

void setup()
{
    M1Shield.begin(displayProvider);
    M1Shield.isSDCardInserted();
}

void loop()
{
}'

sketch StatusWithoutSD '#include <Display_ST7789_320x240.h>
#include <M1Shield.h>

Display_ST7789_320x240 displayProvider;

void setup()
{
    M1Shield.begin(displayProvider);
    M1Shield.getSDCardStatus();
}

void loop()
{
}'

sketch OtherBoard '#include <Model1.h>

void setup()
{
}

void loop()
{
}'

expect DumpWithoutSD arduino:avr:mega sketch_needs_include_SDCard_h_for_the_SD_card
expect CaptureWithoutSD arduino:avr:mega sketch_needs_include_SDCard_h_for_the_SD_card
expect CardWithoutSD arduino:avr:mega sketch_needs_include_SDCard_h_for_the_SD_card
expect StatusWithoutSD arduino:avr:mega sketch_needs_include_SDCard_h_for_the_SD_card
expect OtherBoard arduino:avr:uno "requires an Arduino Mega 2560"
exit "$failed"
