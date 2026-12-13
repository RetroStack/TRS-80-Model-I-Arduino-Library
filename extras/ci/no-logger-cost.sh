#!/usr/bin/env bash
# Fails when a sketch that makes no logger object carries log code of the
# library, which CONTRIBUTING.md says such a sketch pays nothing for. It reads
# the ELF files of compiled sketches:
#   bash extras/ci/no-logger-cost.sh <sketch.elf>...
# A sketch with the virtual table of one of the library's loggers makes a
# logger object and is left alone. Every other one fails when
#   - its flash image holds a log line of the library, a format such as
#     "ContentScreen[%s]: notify(): ..." or "Model1: %S(): %S",
#   - it links a function that only a line that is logged needs: a member
#     of ILogger that formats one, hasAllocFailureLogStack() or
#     heapStackGap(), or
#   - it calls canLogAllocFailure() or Screen::_logAllocFailure(). Their
#     bodies fold to a return without a logger, and the link may keep such a
#     stub, which is no failure; a call to it keeps its arguments, the text
#     of the line among them.
# One residue is allowed by name: ILogger::_anyCreated, the byte behind
# ILogger::isSet(), which a sketch large enough to be compiled in parts
# keeps although no instruction reads it. A section of its own would let
# the link drop it, but stops the compiler from folding isSet() to false,
# and every log line of the library would stay.
#
# The compile-examples job of .github/workflows/build.yml runs it on the ELF
# files that extras/ci/own-warnings.sh keeps in OWN_WARNINGS_ELF_DIR. Outside
# of CI:
#   OWN_WARNINGS_ELF_DIR=/tmp/elf SKETCH_ROOT=examples bash extras/ci/own-warnings.sh
#   bash extras/ci/no-logger-cost.sh /tmp/elf/*.elf
# The tools of avr-gcc come from AVR_TOOLS, the bin folder of avr-gcc, or
# else from the newest avr-gcc of the Arduino data folder.
set -eo pipefail

if [ "$#" -eq 0 ]; then
  echo "::error::No ELF file given"
  exit 1
fi

tools="$AVR_TOOLS"
if [ -z "$tools" ]; then
  for data in "$ARDUINO_DIRECTORIES_DATA" "$HOME/.arduino15" "$HOME/Library/Arduino15"; do
    if [ -n "$data" ] && [ -d "$data/packages/arduino/tools/avr-gcc" ]; then
      tools="$(ls -d "$data"/packages/arduino/tools/avr-gcc/*/bin | sort | tail -n 1)"
      break
    fi
  done
fi
for tool in avr-nm avr-objcopy avr-objdump avr-strings; do
  if [ ! -x "$tools/$tool" ]; then
    echo "::error::No $tool in '$tools'; AVR_TOOLS names the bin folder of avr-gcc"
    exit 1
  fi
done

temp="$(mktemp -d)"
trap 'rm -rf "$temp"' EXIT

# The loggers of the library: a sketch with the virtual table of one makes a
# logger object
loggers='^vtable for (SerialLogger|SDCardLogger|CompositeLogger|FormatLogger|LoggerScreen::LoggerAdapter)$'
# The start of a log line of the library: the class, or utils, the name of
# the screen in brackets where it has one, and the function
format='^(%S|[A-Z][A-Za-z0-9]*|utils)(\[%s\])?: (%S|[A-Za-z_~][A-Za-z0-9_]*)\(\)'
# What only a line that is logged needs
symbols='^(ILogger::(infoF|warnF|errF|debugF|_formatFlash|_format)|hasAllocFailureLogStack|heapStackGap)\('
calls='(call|jmp|rcall|rjmp)[[:space:]]+[^<]*<(canLogAllocFailure\(ILogger\*\)|Screen::_logAllocFailure\()'

failed=0
checked=0
for elf in "$@"; do
  name="$(basename "$elf" .elf)"
  name="${name%.ino}"
  "$tools/avr-nm" -C "$elf" | sed -E 's/^[0-9a-f]+ [A-Za-z] //' > "$temp/symbols"
  if grep -qE "$loggers" "$temp/symbols"; then
    continue
  fi
  checked=$((checked + 1))
  found=""
  "$tools/avr-objcopy" -O binary -j .text -j .data "$elf" "$temp/image"
  texts="$("$tools/avr-strings" -a -n 8 "$temp/image" | grep -E "$format" | sort -u || true)"
  [ -n "$texts" ] && found="$found$(sed 's/^/  log text: /' <<< "$texts")"$'\n'
  linked="$(grep -E "$symbols" "$temp/symbols" | sort -u || true)"
  [ -n "$linked" ] && found="$found$(sed 's/^/  linked: /' <<< "$linked")"$'\n'
  called="$("$tools/avr-objdump" -d -C -j .text "$elf" | grep -oE "$calls" | sed -E 's/.*<//' | sort -u || true)"
  [ -n "$called" ] && found="$found$(sed 's/^/  called: /' <<< "$called")"$'\n'
  if [ -n "$found" ]; then
    echo "::error::$name makes no logger object and carries log code of the library"
    printf '%s' "$found"
    failed=1
  fi
done

if [ "$checked" -eq 0 ]; then
  echo "::error::None of the $# ELF files is of a sketch without a logger"
  exit 1
fi
if [ "$failed" -ne 0 ]; then
  exit 1
fi
echo "No log code of the library in the $checked sketches without a logger, of $# checked."
