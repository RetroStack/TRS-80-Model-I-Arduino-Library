#!/usr/bin/env python3
"""Checks for the example READMEs: links, ASCII, section shape, code excerpts; and a README and bench per sketch.
Usage: python3 extras/tools/readme-check.py [<tree>] [<README> ...]   (paths relative to the tree)

<tree> is taken when the first argument is a folder; without one, the repository that holds this
script. A README has one H1 that ends in "Example" or "Examples", and its H2 sections are those of
ORDER, in that order, each at most once, with all of REQUIRED among them; Controls, The Code and
Sample Output may be left out, and no other H2 may stand. Every character is ASCII. Without READMEs, every README.md under examples/ is checked, and so is every folder under
examples/ that holds a .ino: it has to hold a README.md and <folder>.wbench, the Patchbay bench of the
sketch, beside <folder>.ino.
A cpp block is an excerpt: its lines stand in a .ino, .h or .cpp file in the README's folder or below,
one after the other, each with the same indentation added (none included); an empty line of the block
stands for an empty line of the source.
Links, anchors and code fences follow doc-check.py, which this script loads from its own folder: a
repeated heading's anchor gets -1, -2, a fragment is checked in a .md file only, a fragment on a
folder is a broken anchor, and a link to a file of the repository on GitHub is checked as one into the
tree.
ALLOWED lists the reports a README has on purpose, each with its reason: they are printed as allowed
and do not count, and an entry that is no longer reported is. A README given that does not exist is
reported as NO FILE. The last line ends with "findings:" and the number of reports that are not
allowed. A call with an option prints this text and exits 2."""
import importlib.util, os, re, sys

# doc-check.py, loaded by its path; no byte code is written beside it
sys.dont_write_bytecode = True
_spec = importlib.util.spec_from_file_location('doc_check', os.path.join(os.path.dirname(os.path.abspath(__file__)), 'doc-check.py'))
doc_check = importlib.util.module_from_spec(_spec)
_spec.loader.exec_module(doc_check)

# The working tree this script is part of: extras/tools/ is two folders below its root
REPOSITORY = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))

# Reports a README has on purpose: (README, kind of report) -> the reason
ALLOWED = {
    ('examples/README.md', 'H1'): 'the index of all examples; its title is "Examples" alone',
    ('examples/UI/RenderTargets/ComprehensiveRenderTargets/README.md', 'SHAPE'): 'the wiring of the optional second panel has a section of its own',
    ('examples/UI/README.md', 'NOT-VERBATIM'): 'the frame every UI sketch shares, shown as a sketch of its own',
    ('examples/UI/LoggerScreen/README.md', 'NOT-VERBATIM'): 'the asLogger() pattern, which no sketch of the folder uses',
}

def walk(top):
    """os.walk without hidden folders, such as the .build a Patchbay window leaves beside
    a bench: it holds copies of the sketch and its README."""
    for root, dirs, names in os.walk(top):
        dirs[:] = [d for d in dirs if not d.startswith('.')]
        yield root, dirs, names

ORDER = ["What You'll Learn", "What It Does", "Controls", "Hardware Requirements", "The Code", "Sample Output", "See Also"]
REQUIRED = ["What You'll Learn", "What It Does", "Hardware Requirements", "See Also"]


def excerpt_of(block, src_lines):
    """True when the block stands in the source lines with one indentation added to every line."""
    first = next((k for k, b in enumerate(block) if b), None)
    if first is None:
        return True
    for i in range(len(src_lines) - len(block) + 1):
        s = src_lines[i + first]
        if not s.endswith(block[first]):
            continue
        indent = s[:len(s) - len(block[first])]
        if indent.strip():
            continue
        if all(s == (indent + b if b else '') for s, b in zip(src_lines[i:i + len(block)], block)):
            return True
    return False


def main(args):
    tree = args.pop(0) if args and os.path.isdir(args[0]) else REPOSITORY
    if any(a.startswith('-') for a in args):
        print(__doc__)
        return 2
    files = args or sorted(os.path.relpath(os.path.join(root, 'README.md'), tree)
                           for root, _, names in walk(os.path.join(tree, 'examples')) if 'README.md' in names)
    bad = 0
    blocks_total = 0
    allowed_seen = set()

    def report(rel, kind, text):
        nonlocal bad
        if (rel, kind) in ALLOWED:
            allowed_seen.add((rel, kind))
            print(f'allowed: {text} [{ALLOWED[(rel, kind)]}]')
            return
        print(text)
        bad += 1

    for rel in files:
        path = os.path.join(tree, rel)
        if not os.path.isfile(path):
            report(rel, 'NO FILE', f'NO FILE {rel}')
            continue
        here = os.path.dirname(path)
        raw = open(path, 'rb').read()
        for n, line in enumerate(raw.split(b'\n'), 1):
            if any(b > 126 or (b < 32 and b != 9) for b in line):
                report(rel, 'NON-ASCII', f'NON-ASCII {rel}:{n}')
        text = raw.decode('utf-8')
        lines = text.split('\n')
        fenced, lang, block, h1, h2 = False, '', [], [], []
        cpp_blocks = []
        for n, line in enumerate(lines, 1):
            if doc_check.FENCE.match(line):
                if not fenced:
                    fenced, lang, block = True, line.lstrip()[3:].strip(), []
                    indent = len(line) - len(line.lstrip(' '))
                else:
                    fenced = False
                    if lang == 'cpp':
                        cpp_blocks.append((n, block))
                continue
            if fenced:
                block.append(line[min(indent, len(line) - len(line.lstrip(' '))):].rstrip())
                continue
            if line.startswith('# '):
                h1.append(line[2:].strip())
            elif line.startswith('## '):
                h2.append(line[3:].strip())
        for kind, n, _, target in doc_check.link_problems(path, tree):
            kind = 'BROKEN' if kind == 'file' else 'BROKEN ANCHOR'
            report(rel, kind, f'{kind} {rel}:{n} -> {target}')
        if fenced:
            report(rel, 'UNCLOSED FENCE', f'UNCLOSED FENCE {rel}')
        if len(h1) != 1 or not re.match(r'^\S.* Examples?$', h1[0]):
            report(rel, 'H1', f'H1 {rel}: {h1}')
        unknown = [h for h in h2 if h not in ORDER]
        positions = [ORDER.index(h) for h in h2 if h in ORDER]
        if unknown or positions != sorted(positions) or len(set(h2)) != len(h2) or any(r not in h2 for r in REQUIRED):
            report(rel, 'SHAPE', f'SHAPE {rel}: {h2}')
        # sources a code block may be taken from
        sources = []
        for root, _, names in walk(here):
            for name in names:
                if name.endswith(('.ino', '.h', '.cpp')):
                    sources.append(os.path.join(root, name))
        for n, block in cpp_blocks:
            blocks_total += 1
            found = any(excerpt_of(block, [l.rstrip() for l in open(src, encoding='utf-8').read().split('\n')])
                        for src in sources)
            if not found:
                report(rel, 'NOT-VERBATIM', f'NOT-VERBATIM {rel}: cpp block ending at line {n}')
    sketches = 0
    if not args:
        for root, _, names in walk(os.path.join(tree, 'examples')):
            if not any(name.endswith('.ino') for name in names):
                continue
            sketches += 1
            rel = os.path.relpath(root, tree).replace(os.sep, '/')
            if 'README.md' not in names:
                report(rel, 'NO README', f'NO README {rel}')
            bench = os.path.basename(root) + '.wbench'
            if bench not in names:
                report(rel, 'NO BENCH', f'NO BENCH {rel}: {bench}')
    for rel, kind in ALLOWED:
        if rel in files and (rel, kind) not in allowed_seen:
            print(f'allowed but not reported, take it off the list: {rel} {kind}')
            bad += 1
    print(f'{len(files)} files, {sketches} sketch folders, {blocks_total} cpp blocks; findings: {bad}')
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
