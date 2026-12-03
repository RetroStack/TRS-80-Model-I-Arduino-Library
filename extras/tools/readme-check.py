#!/usr/bin/env python3
"""Checks for the example READMEs: links, ASCII, section shape, code excerpts.
Usage: python3 extras/tools/readme-check.py [<tree>] [<README> ...]   (paths relative to the tree)

<tree> is taken when the first argument is a folder; without one, the repository that holds this
script. Without READMEs, every README.md under examples/ is checked.
A cpp block is an excerpt: its lines stand in a .ino, .h or .cpp file in the README's folder or below,
one after the other, each with the same indentation added (none included); an empty line of the block
stands for an empty line of the source.
ALLOWED lists the reports a README has on purpose, each with its reason: they are printed as allowed
and do not count, and an entry that is no longer reported is."""
import os, re, sys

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
    """os.walk without hidden folders, such as the .build an Arduino Workbench window leaves beside
    a bench: it holds copies of the sketch and its README."""
    for root, dirs, names in os.walk(top):
        dirs[:] = [d for d in dirs if not d.startswith('.')]
        yield root, dirs, names

args = sys.argv[1:]
tree = args.pop(0) if args and os.path.isdir(args[0]) else REPOSITORY
files = args or sorted(os.path.relpath(os.path.join(root, 'README.md'), tree)
                       for root, _, names in walk(os.path.join(tree, 'examples')) if 'README.md' in names)
ORDER = ["What You'll Learn", "What It Does", "Controls", "Hardware Requirements", "The Code", "Sample Output", "See Also"]
REQUIRED = ["What You'll Learn", "What It Does", "Hardware Requirements", "See Also"]
LINK = re.compile(r'(?<!\!)\[([^\]]*)\]\(([^)\s]+)\)')
bad = 0
blocks_total = 0
allowed_seen = set()


def report(rel, kind, text):
    global bad
    if (rel, kind) in ALLOWED:
        allowed_seen.add((rel, kind))
        print(f'allowed: {text} [{ALLOWED[(rel, kind)]}]')
        return
    print(text)
    bad += 1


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


def anchor_of(text):
    text = re.sub(r'\[([^\]]*)\]\([^)]*\)', r'\1', text).replace('`', '').replace('*', '').replace('\\', '')
    text = text.strip().lower()
    return ''.join(c for c in text if c.isalnum() or c in ' -_').replace(' ', '-')

def anchors(path):
    out, fenced = set(), False
    for line in open(path, encoding='utf-8'):
        if line.lstrip().startswith('```'):
            fenced = not fenced
            continue
        m = re.match(r'^(#{1,6})\s+(.*?)\s*$', line)
        if m and not fenced:
            out.add(anchor_of(m.group(2)))
    return out

for rel in files:
    path = os.path.join(tree, rel)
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
        if line.startswith('```'):
            if not fenced:
                fenced, lang, block = True, line[3:].strip(), []
            else:
                fenced = False
                if lang == 'cpp':
                    cpp_blocks.append((n, block))
            continue
        if fenced:
            block.append(line.rstrip())
            continue
        if line.startswith('# '):
            h1.append(line[2:].strip())
        elif line.startswith('## '):
            h2.append(line[3:].strip())
        for m in LINK.finditer(line):
            target = m.group(2)
            if re.match(r'^[a-z]+:', target):
                continue
            file_part, _, frag = target.partition('#')
            dest = os.path.normpath(os.path.join(here, file_part)) if file_part else path
            if not os.path.exists(dest):
                report(rel, 'BROKEN', f'BROKEN {rel}:{n} -> {target}')
            elif frag and frag not in anchors(dest):
                report(rel, 'BROKEN ANCHOR', f'BROKEN ANCHOR {rel}:{n} -> {target}')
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
    is_sketch = any(f.endswith('.ino') for f in os.listdir(here))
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
for rel, kind in ALLOWED:
    if rel in files and (rel, kind) not in allowed_seen:
        print(f'allowed but not reported, take it off the list: {rel} {kind}')
        bad += 1
print(f'{len(files)} files, {blocks_total} cpp blocks, {bad} problems')
sys.exit(1 if bad else 0)
