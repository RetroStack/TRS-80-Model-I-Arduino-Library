#!/usr/bin/env python3
"""Check that the panel-selection blocks of the example sketches are the same everywhere.

Usage: python3 extras/tools/panels-check.py [<tree>]

<tree> is a working tree of the library, taken when the first argument is a folder; without one, the
repository that holds this script.

A sketch that draws on the shield's display starts with a block that lists every display provider, one of
them active, from the line "// For ST7789 240x320 displays" to the declaration of the Display_SH1106
provider. The block is copied into each sketch rather than included, so that a sketch reads on its own.
This script takes the block from every .ino, .h and .cpp file under examples/ and reports each copy that
differs from the one most copies have, with its first differing line. Change the block in all sketches
at once, with one scripted replacement. The exit status is 1 when a copy differs or a block has no end.
"""
import collections
import os
import sys

# The working tree this script is part of: extras/tools/ is two folders below its root
REPOSITORY = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))

FIRST = '// For ST7789 240x320 displays'
LAST = 'Display_SH1106 displayProvider;'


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


def main(args):
    tree = args.pop(0) if args and os.path.isdir(args[0]) else REPOSITORY
    if args:
        print(__doc__)
        return 2
    blocks, findings = {}, []
    for root, dirs, names in os.walk(os.path.join(tree, 'examples')):
        # Not into hidden folders, such as the .build an Arduino Workbench window leaves beside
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
    for finding in findings:
        print(finding)
    print('%d panel-selection blocks, %d lines each in most; findings: %d' % (len(blocks), len(common), len(findings)))
    return 1 if findings else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
