#!/usr/bin/env python3
"""Check the table of contents and the relative links of docs pages, or print a page's table of contents.

Usage: python3 extras/tools/doc-check.py [<tree> | <docs dir>] [Page.md ...]   check the pages; exit 1 when one has a problem
       python3 extras/tools/doc-check.py --links [<tree>] [<page> ...]          check only the links of the other pages
       python3 extras/tools/doc-check.py --toc <docs dir>/Page.md [--h3]        print a table of contents for the page

A first argument that is a folder is a working tree of the library when it holds a docs/ folder, and its
docs/ is checked; any other folder is taken as the docs folder itself. Without one, docs/ of the
repository that holds this script. Without pages, every .md file of the docs folder is checked.

The file of a relative link has to exist and its anchor has to stand in it; a fragment on a folder is
a broken anchor. A link into this repository on GitHub, .../blob/main/<path>#<anchor> (or tree/main),
is checked as the relative link to <path> in the tree, and .../issues/new?template=<form> as a link
to .github/ISSUE_TEMPLATE/<form>; every other link with a scheme (http:, https:, mailto:, the issues
themselves) is not checked. Anchors follow GitHub: the heading text without markup, lower case, every
character that is not a letter, a digit, a space, a hyphen or an underscore dropped, spaces to
hyphens; a second heading with the same anchor gets -1, the third -2. Headings inside code fences do
not count. link_problems() is this rule for every checker: the docs check, --links and readme-check.py.
A page is also checked for: one H1, a "Table of Contents" that lists every H2 in page order,
"See Also" as the last H2, and non-ASCII characters. When the tree holds extras/sizes/README.md, a
page that quotes the size of an object "as the compiler counts" it is checked against the Objects
table there: OBJECT_SIZES names the classes each such page quotes, and a line of the page that holds
those words has to give the table's number of each; a page with such a line and no entry is reported
as well. Other numbers on those lines are left alone. ALLOWED lists the problems a page has on purpose,
each with its reason: they are printed as allowed and do not count, and an entry that is no longer
found is reported. An entry is keyed by the page's path from the tree, the folder that holds the docs
folder. The last line ends with "findings:" and the number of problems that are not allowed.

--links checks the links of the pages that neither the docs check nor readme-check.py reads: every
.md file at the root of the tree but CHANGELOG.md, which is history, every .md file under .github/,
the issue forms (.github/ISSUE_TEMPLATE/*.yml and *.yaml: the Markdown links in their texts and their
url: values), every README.md under extras/, without the hidden folders below them, such as the .build
a Patchbay window leaves beside a bench, and the READMEs of the hardware, Shield/README.md and
Case/README.md. The links follow the rule above; no shape rule applies. GitHub shows the pull request
template and the issue forms outside the tree, where a relative link leads nowhere, so a relative
link there is reported as well. Pages given after the tree are paths from the tree. The last line
ends with "findings:" and the number of broken links.

A page that does not exist is a finding. A call with another option prints this text and exits 2.
"""
import os
import re
import sys

# The working tree this script is part of: extras/tools/ is two folders below its root
REPOSITORY = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))

# The repository on GitHub: a link to a file of it is checked as a link into the tree
REPOSITORY_URL = 'https://github.com/RetroStack/TRS-80-Model-I-Arduino-Library'
ON_GITHUB = re.compile(re.escape(REPOSITORY_URL) + r'/(?:blob|tree)/main/([^?#]*)(?:#(.*))?$')
ISSUE_FORM = re.compile(re.escape(REPOSITORY_URL) + r'/issues/new\?template=([^&#]+)$')

# The pages GitHub shows outside the tree, in a new issue or pull request: a relative link there leads nowhere
OUTSIDE_TREE = re.compile(r'^\.github/(pull_request_template\.md$|ISSUE_TEMPLATE/)')

# The READMEs of the hardware folders, which --links reads besides the pages it finds
HARDWARE_PAGES = ('Shield/README.md', 'Case/README.md')

# How a kind of link_problems() is printed
PROBLEM_TEXT = {
    'file': 'no such file',
    'anchor': 'no such anchor',
    'relative': 'a relative link, which leads nowhere in an issue or a pull request; link the file on GitHub',
}

# The pages that quote the size of an object, each with the classes it quotes, named as in the Objects
# table of extras/sizes/README.md: a line of the page that holds SIZE_QUOTE gives each one's number
OBJECT_SIZES = {
    'Screen.md': ('Screen',),
    'ContentScreen.md': ('ContentScreen',),
    'MenuScreen.md': ('MenuScreen',),
    'ButtonScreen.md': ('ButtonScreen',),
    'ConsoleScreen.md': ('ConsoleScreen',),
    'LoggerScreen.md': ('LoggerScreen',),
    'FileBrowser.md': ('FileBrowser',),
    'TextFileViewer.md': ('TextFileViewer', 'TextPageIndex'),
    'BinaryFileViewer.md': ('BinaryFileViewer',),
    'M1Shield.md': ('M1ShieldClass',),
    'RenderManager.md': ('RenderManager',),
    'RenderTarget.md': ('RenderManager',),
    'DisplayRenderTarget.md': ('DisplayRenderTarget',),
    'DisplayProvider.md': ('Display_ST7789_320x240', 'Display_SH1106', 'Display_SSD1306'),
    'ILogger.md': ('ILogger',),
    'SerialLogger.md': ('SerialLogger',),
    'SDCardLogger.md': ('SDCardLogger',),
    'CompositeLogger.md': ('CompositeLogger',),
    'Video.md': ('Video',),
    'Keyboard.md': ('Keyboard',),
    'KeyboardChangeIterator.md': ('KeyboardChangeIterator',),
    'ROM.md': ('ROM',),
    'Cassette.md': ('Cassette',),
}
SIZE_QUOTE = 'as the compiler counts'
SIZE_ROW = re.compile(r'^\|\s*`(\w+)`\s*\|\s*(\d+)\s*\|\s*$')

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
    """[(text, target, line number)] of a page, code fences and inline code skipped. Of an issue form
    (.yml, .yaml), the Markdown links of its texts and its url: values, as [url](value)."""
    out, fenced = [], False
    form = path.endswith(('.yml', '.yaml'))
    with open(path, encoding='utf-8') as f:
        for number, line in enumerate(f, 1):
            url = re.match(r'^\s*(?:-\s+)?url:\s*["\']?([^"\'\s]+)', line) if form else None
            if url:
                out.append(('url', url.group(1), number))
                continue
            if FENCE.match(line):
                fenced = not fenced
                continue
            if fenced:
                continue
            line = re.sub(r'`[^`]*`', lambda m: m.group(0) if '](' in m.group(0) else '', line)
            for m in LINK.finditer(line):
                out.append((m.group(1), m.group(2), number))
    return out


_anchors = {}


def anchors(path):
    """The anchors of a page, read once."""
    if path not in _anchors:
        _anchors[path] = {a for _, _, a, _ in headings(path)}
    return _anchors[path]


def destination(path, target, tree):
    """(the file or folder a link leads to, its fragment), or (None, '') for a link that leaves the tree.
    A link to a file of the repository on GitHub leads into the tree, when it is given."""
    on_github = ON_GITHUB.match(target) if tree else None
    if on_github:
        return os.path.normpath(os.path.join(tree, on_github.group(1))), on_github.group(2) or ''
    form = ISSUE_FORM.match(target) if tree else None
    if form:
        return os.path.join(tree, '.github', 'ISSUE_TEMPLATE', form.group(1)), ''
    if re.match(r'^[a-z]+:', target):
        return None, ''
    file_part, _, frag = target.partition('#')
    return (path if file_part == '' else os.path.normpath(os.path.join(os.path.dirname(path), file_part))), frag


def link_problems(path, tree=None, found=None, outside=False):
    """[(kind, line number, text, target)] of the broken links of a page, kind 'file', 'anchor' or
    'relative' (PROBLEM_TEXT says how each is printed).

    tree is the working tree the page belongs to, for the links to the repository on GitHub. found is
    the page's links() when the caller has them already. outside says that GitHub shows the page outside
    the tree, where a relative link is reported."""
    out = []
    for text, target, number in links(path) if found is None else found:
        dest, frag = destination(path, target, tree)
        if dest is None:
            continue
        if outside and not re.match(r'^[a-z]+:', target):
            out.append(('relative', number, text, target))
        elif not os.path.exists(dest):
            out.append(('file', number, text, target))
        elif frag and (os.path.isdir(dest) or (dest.endswith('.md') and frag not in anchors(dest))):
            out.append(('anchor', number, text, target))
    return out


def object_sizes(tree):
    """{class: bytes as text} of the Objects table of extras/sizes/README.md in the tree, or None when the
    tree has no such file."""
    path = os.path.join(tree, 'extras', 'sizes', 'README.md')
    if not os.path.isfile(path):
        return None
    sizes, section = {}, None
    with open(path, encoding='utf-8') as f:
        for line in f:
            heading = HEADING.match(line)
            if heading:
                section = heading.group(2)
                continue
            row = SIZE_ROW.match(line) if section == 'Objects' else None
            if row:
                sizes[row.group(1)] = row.group(2)
    return sizes


def size_problems(page, path, sizes):
    """The problems of a page's quoted object sizes against the table: each class OBJECT_SIZES maps the
    page to has its number, as a whole number, on a line that holds SIZE_QUOTE; a page with such a line
    and no entry is reported, so that a new quote joins the check."""
    with open(path, encoding='utf-8') as f:
        quotes = [line for line in f if SIZE_QUOTE in line]
    if page not in OBJECT_SIZES:
        return ['quotes an object size ("%s") but has no entry in OBJECT_SIZES of this script' % SIZE_QUOTE] if quotes else []
    out = []
    for name in OBJECT_SIZES[page]:
        if name not in sizes:
            out.append('OBJECT_SIZES names %s, which the Objects table of extras/sizes/README.md does not list' % name)
        elif not any(re.search(r'(?<![\w,.])%s(?![\w]|[,.]\d)' % sizes[name], line) for line in quotes):
            out.append('%s is %s bytes in the Objects table of extras/sizes/README.md; no line with "%s" says so'
                       % (name, sizes[name], SIZE_QUOTE))
    return out


def toc(path, with_h3):
    for level, text, anchor, _ in headings(path):
        if text == 'Table of Contents' or level == 1 or level > (3 if with_h3 else 2):
            continue
        label = strip_markup(text)
        print('%s- [%s](#%s)' % ('  ' * (level - 2), label, anchor))


def check(docs, pages):
    broken = 0
    sizes = object_sizes(os.path.dirname(os.path.abspath(docs)))
    for page in pages:
        path = os.path.join(docs, page)
        if not os.path.isfile(path):
            print('%-28s no such page' % page)
            broken += 1
            continue
        key = os.path.relpath(path, os.path.dirname(os.path.abspath(docs))).replace(os.sep, '/')
        hs = headings(path)
        problems = []

        # Every link: the file exists, and so does the anchor in it
        toc_targets = []
        in_toc = False
        toc_start, toc_end = 0, 0
        has_toc = any(level <= 2 and text == 'Table of Contents' for level, text, _, _ in hs)
        for level, text, _, number in hs:
            if level <= 2:
                if in_toc:
                    toc_end = number
                in_toc = (text == 'Table of Contents')
                if in_toc:
                    toc_start, toc_end = number, 10 ** 9
        found = links(path)
        for kind, number, text, target in link_problems(path, os.path.dirname(os.path.abspath(docs)), found):
            problems.append('line %d: [%s](%s): %s' % (number, text, target, PROBLEM_TEXT[kind]))
        if has_toc:
            toc_targets = [target[1:] for _, target, number in found if target.startswith('#') and toc_start < number < toc_end]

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
        if sizes is not None:
            problems += size_problems(page, path, sizes)

        allowed = [p for p in problems if (key, p) in ALLOWED]
        problems = [p for p in problems if (key, p) not in ALLOWED]
        problems += ['allowed but not found, take it off the list: ' + p
                     for allowed_page, p in ALLOWED if allowed_page == key and p not in allowed]

        print('%-28s %3d links, %3d in the table of contents: %s' % (page, len(found), len(toc_targets), 'ok' if not problems else '%d problem(s)' % len(problems)))
        for p in allowed:
            print('    allowed: %s [%s]' % (p, ALLOWED[(key, p)]))
        for p in problems:
            print('    ' + p)
        broken += len(problems)
    print('%d pages; findings: %d' % (len(pages), broken))
    return broken


def link_pages(tree):
    """The pages --links checks without a list: paths from the tree."""
    pages = sorted(name for name in os.listdir(tree)
                   if name.endswith('.md') and name != 'CHANGELOG.md' and os.path.isfile(os.path.join(tree, name)))
    def form(root, name):
        return os.path.basename(root) == 'ISSUE_TEMPLATE' and name.endswith(('.yml', '.yaml'))

    for top, wanted in (('.github', lambda root, name: name.endswith('.md') or form(root, name)),
                        ('extras', lambda root, name: name == 'README.md')):
        for root, dirs, names in os.walk(os.path.join(tree, top)):
            dirs[:] = sorted(d for d in dirs if not d.startswith('.'))
            pages += sorted(os.path.relpath(os.path.join(root, name), tree).replace(os.sep, '/')
                            for name in names if wanted(root, name))
    return pages + [page for page in HARDWARE_PAGES if os.path.isfile(os.path.join(tree, page))]


def check_links(tree, pages):
    broken, total = 0, 0
    for page in pages:
        path = os.path.join(tree, page)
        if not os.path.isfile(path):
            print('%-44s no such page' % page)
            broken += 1
            continue
        found = links(path)
        total += len(found)
        outside = bool(OUTSIDE_TREE.match(page.replace(os.sep, '/')))
        problems = ['line %d: [%s](%s): %s' % (number, text, target, PROBLEM_TEXT[kind])
                    for kind, number, text, target in link_problems(path, tree, found, outside)]
        print('%-44s %3d links: %s' % (page, len(found), 'ok' if not problems else '%d problem(s)' % len(problems)))
        for p in problems:
            print('    ' + p)
        broken += len(problems)
    print('%d pages, %d links; findings: %d' % (len(pages), total, broken))
    return broken


def main(args):
    if args[:1] == ['--toc'] and len(args) >= 2 and os.path.isfile(args[1]) and set(args[2:]) <= {'--h3'}:
        toc(args[1], '--h3' in args)
        return 0
    if args[:1] == ['--links']:
        args = args[1:]
        tree = args.pop(0) if args and os.path.isdir(args[0]) else REPOSITORY
        if any(a.startswith('-') for a in args):
            print(__doc__)
            return 2
        return 1 if check_links(tree, args or link_pages(tree)) else 0
    docs = os.path.join(REPOSITORY, 'docs')
    if args and os.path.isdir(args[0]):
        folder = args.pop(0)
        docs = os.path.join(folder, 'docs') if os.path.isdir(os.path.join(folder, 'docs')) else folder
    if any(a.startswith('-') for a in args):
        print(__doc__)
        return 2
    pages = args or sorted(name for name in os.listdir(docs) if name.endswith('.md'))
    return 1 if check(docs, pages) else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
