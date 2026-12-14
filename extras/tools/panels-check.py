#!/usr/bin/env python3
"""Check the list of display providers: the panel-selection blocks of the example sketches, the provider
job of the workflow and the provider tables of the docs, against the providers of src/.

Usage: python3 extras/tools/panels-check.py [<tree>]

<tree> is a working tree of the library, taken when the first argument is a folder; without one, the
repository that holds this script. Every finding is one line; the last line ends with "findings:" and
their number, and the exit status is 1 when there is one. A call with another argument prints this text
and exits 2.

The providers are the headers src/Display_*.h, each named after its class.

A sketch that draws on the shield's display starts with a block that lists every display provider, one of
them active, from the line "// For ST7789 240x320 displays" to the declaration of the Display_SH1106
provider. The block is copied into each sketch rather than included, so that a sketch reads on its own.
This script takes the block from every .ino, .h and .cpp file under examples/ and reports each copy that
differs from the one most copies have, with its first differing line. Change the block in all sketches
at once, with one scripted replacement. The block that most copies have has to name every provider
once, in a line "Display_X displayProvider;", with or without "// " in front.

The provider job of .github/workflows/build.yml compiles a sketch for each entry of its "provider:"
matrix; it has to list every provider but those of NOT_IN_CI, and nothing else. In docs/, the tables
"Display Providers" and "Fitting a Panel" of Compatibility.md and "Available Providers" of
DisplayProvider.md have a row for every provider, its class in the first column, and the column "In the
CI provider job" says Yes exactly for the entries of the matrix.
"""
import collections
import glob
import os
import re
import sys

# The working tree this script is part of: extras/tools/ is two folders below its root
REPOSITORY = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))

FIRST = '// For ST7789 240x320 displays'
LAST = 'Display_SH1106 displayProvider;'
DECLARATION = re.compile(r'^(?://\s*)?(Display_\w+)\s+displayProvider\s*;')
ROW = re.compile(r'^\|\s*`(Display_\w+)`\s*\|')

# Providers the provider job leaves out on purpose: provider -> the reason, as the workflow comment says
NOT_IN_CI = {
    'Display_ILI9325': 'the library that supplies its driver header is not published, so the job cannot install it',
}

# The provider tables of the docs: (page, heading of the section that holds the table)
TABLES = (
    ('docs/Compatibility.md', 'Display Providers'),
    ('docs/Compatibility.md', 'Fitting a Panel'),
    ('docs/DisplayProvider.md', 'Available Providers'),
)
CI_COLUMN = 'In the CI provider job'


def block_of(path):
    """(line number, [lines]) of the block in a file, (line number, None) for a block without its end,
    or None when the file has no block."""
    lines = open(path, encoding='utf-8').read().split('\n')
    for i, line in enumerate(lines):
        if line.startswith(FIRST):
            for j in range(i, len(lines)):
                if lines[j].lstrip('/ ') == LAST:
                    return i + 1, lines[i:j + 1]
            return i + 1, None
    return None


def matrix_of_workflow(path):
    """(line, [provider]) of the provider: list of the matrix in the workflow; (0, []) without one."""
    lines = open(path, encoding='utf-8').read().split('\n')
    for i, line in enumerate(lines):
        if re.match(r'^\s+provider:\s*$', line):
            entries = []
            for following in lines[i + 1:]:
                m = re.match(r'^\s+-\s*(\S+)\s*$', following)
                if m:
                    entries.append(m.group(1))
                elif following.strip() and not following.lstrip().startswith('#'):
                    break
            return i + 1, entries
    return 0, []


def table_rows(path, heading):
    """{provider: [(line, {column: cell})]} of the table in the section under the heading."""
    rows, columns, inside = {}, None, False
    for number, line in enumerate(open(path, encoding='utf-8'), 1):
        if line.startswith('## '):
            inside = line[3:].strip() == heading
            columns = None
            continue
        if not inside or not line.startswith('|'):
            continue
        cells = [c.strip() for c in line.strip().strip('|').split('|')]
        if columns is None:
            columns = cells
            continue
        m = ROW.match(line)
        if m:
            rows.setdefault(m.group(1), []).append((number, dict(zip(columns, cells))))
    return rows


def check_providers(tree, providers, common, where, findings):
    """The provider list of the block most copies have, the workflow and the docs tables, against src/."""
    if common:
        named = collections.Counter(m.group(1) for m in (DECLARATION.match(line.strip()) for line in common) if m)
        for provider in providers:
            if named[provider] == 0:
                findings.append('%s: the block of most sketches does not name %s' % (where, provider))
            elif named[provider] > 1:
                findings.append('%s: the block of most sketches names %s %d times' % (where, provider, named[provider]))
        for name in sorted(set(named) - set(providers)):
            findings.append('%s: the block of most sketches names %s, which src/ has no header for' % (where, name))

    workflow = os.path.join('.github', 'workflows', 'build.yml')
    line, matrix = matrix_of_workflow(os.path.join(tree, workflow))
    if not line:
        findings.append('%s: no provider: list in a matrix' % workflow)
    for provider in providers:
        if provider not in matrix and provider not in NOT_IN_CI:
            findings.append('%s:%d: the provider job does not compile %s' % (workflow, line, provider))
        elif provider in matrix and provider in NOT_IN_CI:
            findings.append('%s:%d: the provider job compiles %s; take it off NOT_IN_CI' % (workflow, line, provider))
    for entry in sorted(set(matrix)):
        if entry not in providers:
            findings.append('%s:%d: the provider job names %s, which src/ has no header for' % (workflow, line, entry))
        elif matrix.count(entry) > 1:
            findings.append('%s:%d: the provider job names %s %d times' % (workflow, line, entry, matrix.count(entry)))
    for provider in sorted(NOT_IN_CI):
        if provider not in providers:
            findings.append('panels-check.py: NOT_IN_CI names %s, which src/ has no header for; take it off the list' % provider)

    for page, heading in TABLES:
        rows = table_rows(os.path.join(tree, page), heading)
        if not rows:
            findings.append('%s: no provider table under "## %s"' % (page, heading))
            continue
        for provider in providers:
            if provider not in rows:
                findings.append('%s: the table under "## %s" has no row for %s' % (page, heading, provider))
            elif len(rows[provider]) > 1:
                findings.append('%s:%d: the table under "## %s" has %s twice' % (page, rows[provider][1][0], heading, provider))
        for name in sorted(set(rows) - set(providers)):
            findings.append('%s:%d: the table under "## %s" has a row for %s, which src/ has no header for' % (page, rows[name][0][0], heading, name))
        for provider, found in sorted(rows.items()):
            number, cells = found[0]
            if CI_COLUMN in cells and provider in providers:
                expected = 'Yes' if provider in matrix else 'No'
                if cells[CI_COLUMN] != expected:
                    findings.append('%s:%d: "%s" says %s for %s, the workflow: %s' % (page, number, CI_COLUMN, cells[CI_COLUMN], provider, expected))


def main(args):
    tree = args.pop(0) if args and os.path.isdir(args[0]) else REPOSITORY
    if args:
        print(__doc__)
        return 2
    blocks, findings = {}, []
    for root, dirs, names in os.walk(os.path.join(tree, 'examples')):
        # Not into hidden folders, such as the .build a Patchbay window leaves beside
        # a bench: it holds copies of the sketch
        dirs[:] = [d for d in dirs if not d.startswith('.')]
        for name in sorted(names):
            if name.endswith(('.ino', '.h', '.cpp')):
                path = os.path.join(root, name)
                found = block_of(path)
                if not found:
                    continue
                shown = os.path.relpath(path, tree)
                if found[1] is None:
                    findings.append('%s:%d: the block does not end with %s' % (shown, found[0], LAST))
                else:
                    blocks[shown] = found
    counts = collections.Counter(tuple(lines) for _, lines in blocks.values())
    common = list(counts.most_common(1)[0][0]) if counts else []
    for shown in sorted(blocks):
        start, lines = blocks[shown]
        if lines == common:
            continue
        k = next((k for k in range(max(len(lines), len(common)))
                  if k >= len(lines) or k >= len(common) or lines[k] != common[k]), 0)
        has = lines[k] if k < len(lines) else '(end of the block)'
        should = common[k] if k < len(common) else '(end of the block)'
        findings.append('%s:%d: differs from the block of %d sketches: "%s" where they have "%s"'
                        % (shown, start + k, counts[tuple(common)], has.strip(), should.strip()))
    providers = sorted(os.path.splitext(os.path.basename(path))[0] for path in glob.glob(os.path.join(tree, 'src', 'Display_*.h')))
    where = next(('%s:%d' % (shown, blocks[shown][0]) for shown in sorted(blocks) if blocks[shown][1] == common), 'examples')
    check_providers(tree, providers, common, where, findings)
    for finding in findings:
        print(finding)
    print('%d panel-selection blocks, %d lines each in most; %d providers; findings: %d'
          % (len(blocks), len(common), len(providers), len(findings)))
    return 1 if findings else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
