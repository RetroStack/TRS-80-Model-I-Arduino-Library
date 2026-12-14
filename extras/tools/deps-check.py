#!/usr/bin/env python3
"""Check that every place naming the versions of the libraries the sketches compile with names the same ones,
and that the docs name the versions of the core and the tools that CI builds with.

Usage: python3 extras/tools/deps-check.py [<tree>]                          the places below
       python3 extras/tools/deps-check.py [<tree>] --installed <lib list>   also what arduino-cli installed

<tree> is a working tree of the library, taken when the first argument is a folder; without one, the
repository that holds this script. Every finding is one line; the exit status is 1 when there is one.
The last line ends with "findings:" and their number. A call with another argument prints this text and
exits 2.

The list LIBRARIES of .github/workflows/build.yml holds the pins and the order of installation; it is
compared with:
  - depends= of library.properties: every entry has a floor, (>=version), that is the pin, and every
    pinned package has an entry, except those in NOT_IN_DEPENDS;
  - lib_deps of platformio.ini: every pinned package at its pin, nothing else, and in the reverse order;
  - the table under "## Dependencies" of docs/Compatibility.md: a row for every pinned package, with
    the pin under "CI builds with" and "<floor> or later" or "Not named" under what depends= asks for.
  - the table under "## Board and Core" of docs/Compatibility.md: its rows "Arduino AVR core", "Build
    tool" and "Arduino Lint" name, under "What CI builds with", the AVR_CORE_VERSION and the
    ARDUINO_CLI_VERSION of the env block of the workflow and the version: of its arduino-lint-action
    step. Other pages link that table rather than repeat a version.
The list itself has to end with Adafruit GFX Library, Adafruit BusIO and SD, in this order. Each install
also fetches what the package depends on, at its newest release, and replaces a copy installed before:
the drivers depend on GFX and BusIO and GFX on BusIO, so these are installed after them. Which driver
pulls in which other one changes with their releases; --installed, which the compile jobs run, is what
shows that the order keeps every pin. PlatformIO keeps a library that is installed already, so its
order is the other way round.
--installed takes the output of "arduino-cli lib list --json" instead of the places above and reports a
pinned package that is not installed at its pin.
"""
import json
import os
import re
import sys

# The working tree this script is part of: extras/tools/ is two folders below its root
REPOSITORY = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))

# Pinned packages that depends= leaves out on purpose: package -> the reason
NOT_IN_DEPENDS = {
    'Adafruit BusIO': 'a dependency of Adafruit GFX Library, which brings it',
}
LAST = ['Adafruit GFX Library', 'Adafruit BusIO', 'SD']


def pins_of_workflow(path):
    """[(package, version)] of the LIBRARIES list, in its order."""
    pins, inside, name = [], False, None
    for line in open(path, encoding='utf-8'):
        if re.match(r'^  LIBRARIES:\s*\|', line):
            inside = True
            continue
        if inside and line.strip() and not line.startswith('    '):
            break
        if inside:
            m = re.match(r'^\s*-\s*name:\s*(.+?)\s*$', line)
            if m:
                name = m.group(1)
            m = re.match(r'^\s*version:\s*(.+?)\s*$', line)
            if m and name:
                pins.append((name, m.group(1)))
                name = None
    return pins


def toolchain_of_workflow(path):
    """{row of the Board and Core table: (version, where the workflow sets it)}; a version the workflow
    does not set is None."""
    lines = open(path, encoding='utf-8').read().split('\n')
    found = {}
    for i, line in enumerate(lines):
        m = re.match(r'^  (AVR_CORE_VERSION|ARDUINO_CLI_VERSION):\s*"?([^"\s]+)"?\s*$', line)
        if m:
            found[m.group(1)] = m.group(2)
        if re.search(r'\buses:\s*arduino/arduino-lint-action@', line):
            # The version: of the step: the lines below it that are indented further than its uses:
            indent = len(line) - len(line.lstrip(' -'))
            for following in lines[i + 1:]:
                if following.strip() and (len(following) - len(following.lstrip()) < indent or following.lstrip().startswith('-')):
                    break
                m = re.match(r'^\s+version:\s*"?([^"\s]+)"?\s*$', following)
                if m:
                    found['lint'] = m.group(1)
                    break
    return {
        'Arduino AVR core': (found.get('AVR_CORE_VERSION'), 'AVR_CORE_VERSION'),
        'Build tool': (found.get('ARDUINO_CLI_VERSION'), 'ARDUINO_CLI_VERSION'),
        'Arduino Lint': (found.get('lint'), 'the version: of the arduino-lint-action step'),
    }


def main(args):
    tree = args.pop(0) if args and os.path.isdir(args[0]) else REPOSITORY
    installed = None
    if args[:1] == ['--installed'] and len(args) == 2:
        installed = args[1]
    elif args:
        print(__doc__)
        return 2
    findings = []
    pins = pins_of_workflow(os.path.join(tree, '.github', 'workflows', 'build.yml'))
    pinned = dict(pins)
    if not pins:
        findings.append('.github/workflows/build.yml: no LIBRARIES list with a version')
    elif [name for name, _ in pins[-len(LAST):]] != LAST:
        findings.append('.github/workflows/build.yml: LIBRARIES does not end with ' + ', '.join(LAST))
    if installed:
        listed = json.load(open(installed, encoding='utf-8')).get('installed_libraries', [])
        versions = {e['library']['name']: e['library'].get('version') for e in listed}
        for name, version in pins:
            if versions.get(name) != version:
                findings.append('installed: %s %s, pinned %s' % (name, versions.get(name, 'missing'), version))
        return report(pins, findings)

    text = open(os.path.join(tree, 'library.properties'), encoding='utf-8').read()
    depends = {}
    m = re.search(r'^depends=(.*)$', text, re.M)
    for entry in (m.group(1).split(',') if m and m.group(1).strip() else []):
        if not entry.strip():
            findings.append('library.properties: depends= has an empty entry, such as a comma too many')
            continue
        e = re.match(r'^\s*(.+?)\s*(?:\(>=\s*([^)\s]+)\s*\))?\s*$', entry)
        depends[e.group(1)] = e.group(2)
        if e.group(1) not in pinned:
            findings.append('library.properties: depends= names %s, which CI does not pin' % e.group(1))
        elif e.group(2) is None:
            findings.append('library.properties: %s has no (>=version), CI pins %s' % (e.group(1), pinned[e.group(1)]))
        elif e.group(2) != pinned[e.group(1)]:
            findings.append('library.properties: %s (>=%s), CI pins %s' % (e.group(1), e.group(2), pinned[e.group(1)]))
    for name in pinned:
        if name not in depends and name not in NOT_IN_DEPENDS:
            findings.append('library.properties: depends= does not name %s' % name)
        elif name in depends and name in NOT_IN_DEPENDS:
            findings.append('library.properties: depends= names %s, take it off NOT_IN_DEPENDS' % name)

    lib_deps, order, inside = {}, [], False
    for line in open(os.path.join(tree, 'platformio.ini'), encoding='utf-8'):
        if re.match(r'^lib_deps\s*=', line):
            inside = True
        elif inside and re.match(r'^\s+\S', line):
            m = re.match(r'^\s+[^/\s]+/(.+?)@(\S+)\s*$', line)
            if m:
                lib_deps[m.group(1)] = m.group(2)
                order.append(m.group(1))
            else:
                findings.append('platformio.ini: lib_deps entry without owner/name@version: ' + line.strip())
        elif inside:
            break
    for name in sorted(set(lib_deps) | set(pinned)):
        if name not in pinned:
            findings.append('platformio.ini: lib_deps pins %s, which CI does not' % name)
        elif name not in lib_deps:
            findings.append('platformio.ini: lib_deps does not pin %s' % name)
        elif lib_deps[name] != pinned[name]:
            findings.append('platformio.ini: lib_deps pins %s at %s, CI at %s' % (name, lib_deps[name], pinned[name]))
    if sorted(order) == sorted(pinned) and order != [name for name, _ in reversed(pins)]:
        findings.append('platformio.ini: lib_deps is not in the reverse order of LIBRARIES')

    rows, section = {}, False
    for line in open(os.path.join(tree, 'docs', 'Compatibility.md'), encoding='utf-8'):
        if line.startswith('## '):
            section = line.strip() == '## Dependencies'
        cells = [c.strip() for c in line.strip().strip('|').split('|')] if section and line.startswith('|') else []
        if len(cells) >= 3 and not set(cells[0]) <= set('-: ') and cells[0] != 'Library Manager package':
            rows[cells[0]] = (cells[1], cells[2])
    for name in sorted(set(rows) | set(pinned)):
        if name not in pinned:
            findings.append('docs/Compatibility.md: a row for %s, which CI does not pin' % name)
            continue
        if name not in rows:
            findings.append('docs/Compatibility.md: no row for %s' % name)
            continue
        asks = '%s or later' % depends[name] if depends.get(name) else 'Not named'
        if rows[name] != (pinned[name], asks):
            findings.append('docs/Compatibility.md: %s has %s and "%s", expected %s and "%s"' % ((name,) + rows[name] + (pinned[name], asks)))

    tools = toolchain_of_workflow(os.path.join(tree, '.github', 'workflows', 'build.yml'))
    rows, section = {}, False
    for line in open(os.path.join(tree, 'docs', 'Compatibility.md'), encoding='utf-8'):
        if line.startswith('## '):
            section = line.strip() == '## Board and Core'
        cells = [c.strip() for c in line.strip().strip('|').split('|')] if section and line.startswith('|') else []
        if len(cells) >= 2:
            rows[cells[0]] = cells[1]
    for row, (version, where) in tools.items():
        if version is None:
            findings.append('.github/workflows/build.yml: no %s' % where)
        elif row not in rows:
            findings.append('docs/Compatibility.md: Board and Core has no row "%s"' % row)
        elif not re.search(r'(?<![\w.])' + re.escape(version) + r'(?![\w.])', rows[row]):
            findings.append('docs/Compatibility.md: Board and Core row "%s" has "%s", the workflow sets %s in %s' % (row, rows[row], version, where))

    return report(pins, findings)


def report(pins, findings):
    for finding in findings:
        print(finding)
    print('%d pinned packages; findings: %d' % (len(pins), len(findings)))
    return 1 if findings else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
