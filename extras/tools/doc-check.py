#!/usr/bin/env python3
"""Check the table of contents and the relative links of docs pages, or print a page's table of contents.

Usage: python3 extras/tools/doc-check.py [<tree> | <docs dir>] [Page.md ...]   check the pages; exit 1 when one has a problem
       python3 extras/tools/doc-check.py --links [<tree>] [<page> ...]          check only the links of the other pages
       python3 extras/tools/doc-check.py --toc <docs dir>/Page.md [--h3]        print a table of contents for the page

A first argument that is a folder is a working tree of the library when it holds a docs/ folder, and its
docs/ is checked; any other folder is taken as the docs folder itself. Without one, docs/ of the
repository that holds this script. Without pages, every .md file of the docs folder is checked.

Anchors follow GitHub: the heading text without markup, lower case, every character that is not a
letter, a digit, a space, a hyphen or an underscore dropped, spaces to hyphens; a second heading
with the same anchor gets -1, the third -2. Headings inside code fences do not count.
A page is also checked for: one H1, a "Table of Contents" that lists every H2 in page order,
"See Also" as the last H2, and non-ASCII characters. ALLOWED lists the problems a page has on purpose,
each with its reason: they are printed as allowed and do not count, and an entry that is no longer
found is reported. An entry is keyed by the page's path from the tree, the folder that holds the docs
folder. The last line, "problems:", counts every problem that is not allowed.

--links checks the relative links of the pages that neither the docs check nor readme-check.py reads:
every .md file at the root of the tree but CHANGELOG.md, which is history, every .md file under
.github/ and every README.md under extras/, without the hidden folders below them, such as the .build
a Patchbay window leaves beside a bench. The file of a link has to exist and its anchor has to stand
in it, as above, and a fragment on a folder is a broken anchor; no shape rule applies. Pages given
after the tree are paths from the tree. The last line, "broken:", counts the broken links.
"""
import os
import re
import sys

# The working tree this script is part of: extras/tools/ is two folders below its root
REPOSITORY = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))

# Problems a page has on purpose: (path from the tree, problem as printed) -> the reason
ALLOWED = {
    ('docs/README.md', 'has no "Table of Contents"'): 'the entry page of docs/, not a class page',
    ('docs/Compatibility.md', '"See Also" is not the last H2'): 'a page of reference tables; it links the pages it builds on in place',
    ('docs/Troubleshooting.md', '"See Also" is not the last H2'): 'it ends with Asking for Help; each section links its pages in place',
}

FENCE = re.compile(r'^\s*(```|~~~)')
HEADING = re.compile(r'^(#{1,6})\s+(.*?)\s*#*\s*$')
LINK = re.compile(r'(?<!\!)\[([^\]]*)\]\(([^)\s]+)\)')


def strip_markup(text):
    text = re.sub(r'\[([^\]]*)\]\([^)]*\)', r'\1', text)  # links keep their text
    text = text.replace('`', '').replace('*', '')
    return text


def anchor_of(text):
    text = strip_markup(text).strip().lower()
    text = ''.join(c for c in text if c.isalnum() or c in ' -_')
    return text.replace(' ', '-')


def headings(path):
    """[(level, text, anchor, line number)] of a page, code fences skipped."""
    out, seen, fenced = [], {}, False
    with open(path, encoding='utf-8') as f:
        for number, line in enumerate(f, 1):
            if FENCE.match(line):
                fenced = not fenced
                continue
            if fenced:
                continue
            m = HEADING.match(line)
            if not m:
                continue
            base = anchor_of(m.group(2))
            count = seen.get(base, 0)
            seen[base] = count + 1
            out.append((len(m.group(1)), m.group(2), base if count == 0 else '%s-%d' % (base, count), number))
    return out


def links(path):
    """[(text, target, line number)] of a page, code fences and inline code skipped."""
    out, fenced = [], False
    with open(path, encoding='utf-8') as f:
        for number, line in enumerate(f, 1):
            if FENCE.match(line):
                fenced = not fenced
                continue
            if fenced:
                continue
            line = re.sub(r'`[^`]*`', lambda m: m.group(0) if '](' in m.group(0) else '', line)
            for m in LINK.finditer(line):
                out.append((m.group(1), m.group(2), number))
    return out


def toc(path, with_h3):
    for level, text, anchor, _ in headings(path):
        if text == 'Table of Contents' or level == 1 or level > (3 if with_h3 else 2):
            continue
        label = strip_markup(text)
        print('%s- [%s](#%s)' % ('  ' * (level - 2), label, anchor))


def check(docs, pages):
    broken = 0
    cache = {}

    def anchors(p):
        if p not in cache:
            cache[p] = {a for _, _, a, _ in headings(p)}
        return cache[p]

    for page in pages:
        path = os.path.join(docs, page)
        key = os.path.relpath(path, os.path.dirname(os.path.abspath(docs))).replace(os.sep, '/')
        hs = headings(path)
        problems = []

        # Every link: the file exists, and so does the anchor in it
        toc_targets = []
        in_toc = False
        toc_start, toc_end = 0, 0
        has_toc = any(level <= 2 and text == 'Table of Contents' for level, text, _, _ in hs)
        for level, text, anchor, number in hs:
            if level <= 2:
                if in_toc:
                    toc_end = number
                in_toc = (text == 'Table of Contents')
                if in_toc:
                    toc_start, toc_end = number, 10 ** 9
        for text, target, number in links(path):
            if re.match(r'^[a-z]+:', target):
                continue  # http:, https:, mailto:
            file_part, _, frag = target.partition('#')
            dest = path if file_part == '' else os.path.normpath(os.path.join(os.path.dirname(path), file_part))
            if not os.path.exists(dest):
                problems.append('line %d: [%s](%s): no such file' % (number, text, target))
                continue
            if frag and dest.endswith('.md') and frag not in anchors(dest):
                problems.append('line %d: [%s](%s): no such anchor' % (number, text, target))
            if file_part == '' and has_toc:
                if toc_start < number < toc_end:
                    toc_targets.append(frag)

        # Shape of the page
        h1 = [h for h in hs if h[0] == 1]
        if len(h1) != 1 or hs[0][0] != 1:
            problems.append('needs exactly one H1, as its first heading')
        h2 = [h for h in hs if h[0] == 2]
        names = [h[1] for h in h2]
        if 'Table of Contents' not in names:
            problems.append('has no "Table of Contents"')
        else:
            if names[0] != 'Table of Contents':
                problems.append('"Table of Contents" is not the first H2')
            listed = [a for a in toc_targets if a in {h[2] for h in h2}]
            expected = [h[2] for h in h2 if h[1] != 'Table of Contents']
            if listed != expected:
                missing = [a for a in expected if a not in listed]
                problems.append('the table of contents does not list every H2 in page order' + (': missing ' + ', '.join(missing) if missing else ''))
        if not names or names[-1] != 'See Also':
            problems.append('"See Also" is not the last H2')
        with open(path, encoding='utf-8') as f:
            for number, line in enumerate(f, 1):
                if any(ord(c) > 126 or (ord(c) < 32 and c not in '\n\t') for c in line):
                    problems.append('line %d: non-ASCII character' % number)

        allowed = [p for p in problems if (key, p) in ALLOWED]
        problems = [p for p in problems if (key, p) not in ALLOWED]
        problems += ['allowed but not found, take it off the list: ' + p
                     for allowed_page, p in ALLOWED if allowed_page == key and p not in allowed]

        n_links = len(links(path))
        print('%-28s %3d links, %3d in the table of contents: %s' % (page, n_links, len(toc_targets), 'ok' if not problems else '%d problem(s)' % len(problems)))
        for p in allowed:
            print('    allowed: %s [%s]' % (p, ALLOWED[(key, p)]))
        for p in problems:
            print('    ' + p)
        broken += len(problems)
    print('problems: %d' % broken)
    return broken


def link_pages(tree):
    """The pages --links checks without a list: paths from the tree."""
    pages = sorted(name for name in os.listdir(tree)
                   if name.endswith('.md') and name != 'CHANGELOG.md' and os.path.isfile(os.path.join(tree, name)))
    for top, wanted in (('.github', lambda name: name.endswith('.md')), ('extras', lambda name: name == 'README.md')):
        for root, dirs, names in os.walk(os.path.join(tree, top)):
            dirs[:] = sorted(d for d in dirs if not d.startswith('.'))
            pages += sorted(os.path.relpath(os.path.join(root, name), tree).replace(os.sep, '/')
                            for name in names if wanted(name))
    return pages


def check_links(tree, pages):
    broken = 0
    cache = {}

    def anchors(p):
        if p not in cache:
            cache[p] = {a for _, _, a, _ in headings(p)}
        return cache[p]

    for page in pages:
        path = os.path.join(tree, page)
        found = links(path)
        problems = []
        for text, target, number in found:
            if re.match(r'^[a-z]+:', target):
                continue  # http:, https:, mailto:
            file_part, _, frag = target.partition('#')
            dest = path if file_part == '' else os.path.normpath(os.path.join(os.path.dirname(path), file_part))
            if not os.path.exists(dest):
                problems.append('line %d: [%s](%s): no such file' % (number, text, target))
            elif frag and (os.path.isdir(dest) or (dest.endswith('.md') and frag not in anchors(dest))):
                problems.append('line %d: [%s](%s): no such anchor' % (number, text, target))
        print('%-36s %3d links: %s' % (page, len(found), 'ok' if not problems else '%d problem(s)' % len(problems)))
        for p in problems:
            print('    ' + p)
        broken += len(problems)
    print('broken: %d' % broken)
    return broken


if __name__ == '__main__':
    args = sys.argv[1:]
    if args and args[0] == '--toc' and len(args) >= 2:
        toc(args[1], '--h3' in args)
    elif args and args[0] == '--links':
        args.pop(0)
        tree = args.pop(0) if args and os.path.isdir(args[0]) else REPOSITORY
        sys.exit(1 if check_links(tree, args or link_pages(tree)) else 0)
    elif args and args[0].startswith('-'):
        print(__doc__)
        sys.exit(2)
    else:
        docs = os.path.join(REPOSITORY, 'docs')
        if args and os.path.isdir(args[0]):
            folder = args.pop(0)
            docs = os.path.join(folder, 'docs') if os.path.isdir(os.path.join(folder, 'docs')) else folder
        pages = args or sorted(name for name in os.listdir(docs) if name.endswith('.md'))
        sys.exit(1 if check(docs, pages) else 0)
