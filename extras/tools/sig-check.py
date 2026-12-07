#!/usr/bin/env python3
"""Check the signatures a docs page quotes against the header of its class, and the names of that header against the page.

Usage: python3 extras/tools/sig-check.py [<tree>]                         every page of docs/ that has a header of its name
       python3 extras/tools/sig-check.py [<tree>] Page.md [Page.md ...]   check the pages; exit 1 when anything is reported
       python3 extras/tools/sig-check.py [<tree>] Page.md:Other.h,More.h  also accept declarations of these headers of src/
       python3 extras/tools/sig-check.py --list [<tree>] [Page.md ...]    also print what was taken as a quoted signature

<tree> is a working tree of the library, taken when the first argument is a folder; without one, the
repository that holds this script. A page is looked up in <tree>/docs and its class's header is
<tree>/src/<Page>.h; without pages, every page of docs/ whose name has such a header is checked.
Every report is one line that starts with file:line.

What counts as a quoted signature
  - Every statement of a `cpp` block of declarations. A `cpp` block is a block of declarations when all
    of it is declarations as a header has them: function declarations, enums and structs with their
    bodies, typedefs and constants (constexpr, const, static, extern). A block with a function body, a
    class definition, an #include, a call, an assignment or a plain variable is a sample: it is skipped
    here as a whole, and no CI step compiles it either; --list says which blocks were skipped and why. So
    keep samples out of a block of declarations: one call in it hides its signatures from this check.
  - Every heading of level 2 to 6 whose text is one code span with a parameter list: ### `bool open()`.

When a quoted signature matches
  It matches when the header declares it textually, whitespace aside. Before the two are compared, these
  are dropped on both sides: comments, `virtual`, `inline`, a leading `template <...>`, a trailing
  `override`, the `= 0`, `= delete` and `= default` of a function, `__attribute__((...))`, the body of an
  inline function, the initializers of a constructor and the closing `;`. A page may leave these out, but
  may not claim one the header does not have (`= delete` and `= default` aside). Everything else is
  compared: `explicit`, `static`, `constexpr`, the return type, the parameter names, the defaults and
  `const`. An enum or a struct is quoted whole, with every enumerator or member the header has.
  Besides the class's header, the declarations of the headers in PAGE_HEADERS (or given behind the page's
  name) are accepted, for a page that also quotes the helpers of its class.

Which names a page has to mention
  Every name the class's header makes public or protected: the methods, constants, typedefs, enums with
  their enumerators and structs with their members of the class, and whatever the header declares outside
  of a class. Destructors and operators are left out. A name is mentioned when it stands on the page as a
  whole word, anywhere. ALLOWED lists the names a page leaves out on purpose, each with its reason: they
  are printed as allowed and do not count, and an entry that is no longer needed is reported.
"""
import os
import re
import sys

# The working tree this script is part of: extras/tools/ is two folders below its root
REPOSITORY = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))

# Headers whose declarations a page may quote besides the header of its class
PAGE_HEADERS = {
    'DisplayProvider.md': ['Display_SSD1306.h', 'Display_SH1106.h'],
    'RenderManager.md': ['M1Shield.h'],
    'M1Shield.md': ['InputKernel.h'],
    'ContentScreen.md': ['UITheme.h', 'UIHints.h', 'utils.h'],
    'ConsoleScreen.md': ['utils.h'],
    'MenuScreen.md': ['utils.h', 'UIHints.h'],
    'ButtonScreen.md': ['utils.h', 'UIHints.h'],
    'FileBrowser.md': ['utils.h', 'UIHints.h'],
    'TextFileViewer.md': ['utils.h', 'UIHints.h'],
    'BinaryFileViewer.md': ['utils.h', 'UIHints.h'],
}

# Names of its header a page does not have to mention: (page, name) -> the reason
ALLOWED = {
    ('Model1LowLevel.md', 'M1LL_SIGNALS'): 'the generator of the signal accessors; the header undefines it again',
    ('Model1LowLevel.md', 'X'): 'a parameter of M1LL_SIGNALS',
    ('Model1LowLevel.md', 'SIG'): 'a parameter of M1LL_ACCESSORS',
    ('SerialLogger.md', '_logFormatted'): 'the protected hook of ILogger, described on ILogger.md',
    ('SDCardLogger.md', '_logFormatted'): 'the protected hook of ILogger, described on ILogger.md',
}

IDENT = r'[A-Za-z_][A-Za-z0-9_]*'
ACCESS = re.compile(r'^\s*(public|protected|private)\s*:(?!:)')
TYPE_HEAD = re.compile(r'\b(enum|struct|class|union|namespace)\b')
ATTRIBUTE = re.compile(r'__attribute__\s*\(\((?:[^()]|\((?:[^()]|\([^()]*\))*\))*\)\)')
TEMPLATE = re.compile(r'\s*template\s*<(?:[^<>]|<[^<>]*>)*>\s*')
FUNCTION_BODY = re.compile(r'\)\s*(?:const\s*)?(?:noexcept\s*)?(?:override\s*)?(?:final\s*)?\{')
CLASS_DEFINITION = re.compile(r'\bclass\s+' + IDENT + r'[^;{()]*\{')
FENCE = re.compile(r'^\s*(```|~~~)\s*([A-Za-z+]*)')
HEADING = re.compile(r'^(#{2,6})\s+(.*?)\s*#*\s*$')


def strip_comments(text):
    """The text with comments and preprocessor lines blanked out; every line keeps its number."""
    out = []
    i, n = 0, len(text)
    while i < n:
        c = text[i]
        if c == '"' or c == "'":
            j = i + 1
            while j < n and text[j] != c:
                j += 2 if text[j] == '\\' else 1
            out.append(text[i:j + 1])
            i = j + 1
        elif text.startswith('//', i):
            j = text.find('\n', i)
            j = n if j < 0 else j
            i = j
        elif text.startswith('/*', i):
            j = text.find('*/', i + 2)
            j = n if j < 0 else j + 2
            out.append(''.join(ch if ch == '\n' else ' ' for ch in text[i:j]))
            i = j
        else:
            out.append(c)
            i += 1
    lines = ''.join(out).split('\n')
    return '\n'.join('' if line.lstrip().startswith('#') else line for line in lines)


def skip_string(text, i):
    quote = text[i]
    j = i + 1
    while j < len(text) and text[j] != quote:
        j += 2 if text[j] == '\\' else 1
    return j + 1


def match_brace(text, i):
    depth = 0
    j = i
    while j < len(text):
        c = text[j]
        if c == '"' or c == "'":
            j = skip_string(text, j)
            continue
        if c == '{':
            depth += 1
        elif c == '}':
            depth -= 1
            if depth == 0:
                return j
        j += 1
    return len(text) - 1


def statements(text):
    """[(kind, head, body, offset of head, offset of body)] of one scope.

    kind is 'plain' for a statement that ends in ';', 'function' for a function with a body (head is what
    stands before the body) and 'type' for an enum, struct, class, union or namespace with a body."""
    out = []
    i, n, start, paren = 0, len(text), 0, 0
    while i < n:
        c = text[i]
        if c == '"' or c == "'":
            i = skip_string(text, i)
            continue
        if c == '(':
            paren += 1
        elif c == ')':
            paren -= 1
        elif c == '{' and paren == 0:
            j = match_brace(text, i)
            head = text[start:i]
            if '(' not in ATTRIBUTE.sub('', head) and TYPE_HEAD.search(head):
                end = text.find(';', j)
                end = n if end < 0 else end
                if re.search(r'\bnamespace\b', head):
                    end = j
                out.append(('type', head, text[i + 1:j], start, i + 1))
                i = start = end + 1
                continue
            if head.rstrip().endswith('=') or '(' not in ATTRIBUTE.sub('', head):
                i = j + 1  # A braced initializer: the statement goes on to its ';'
                continue
            out.append(('function', head, text[i + 1:j], start, i + 1))
            i = start = j + 1
            continue
        elif c == ';' and paren == 0:
            out.append(('plain', text[start:i], '', start, i))
            start = i + 1
        i += 1
    tail = text[start:]
    if tail.strip():
        out.append(('plain', tail, '', start, n))
    return out


def canonical(statement):
    """(core, flags): the statement without whitespace and without what a page may leave out."""
    s = ATTRIBUTE.sub('', statement).strip().rstrip(';').strip()
    flags = set()
    changed = True
    while changed:
        changed = False
        m = re.search(r'=\s*(0|delete|default)\s*$', s)
        if m and '(' in s:
            flags.add('= ' + m.group(1))
            s = s[:m.start()].rstrip()
            changed = True
        m = re.search(r'\boverride\s*$', s)
        if m:
            flags.add('override')
            s = s[:m.start()].rstrip()
            changed = True
    m = TEMPLATE.match(s)
    if m:
        flags.add('template')
        s = s[m.end():]
    paren = s.find('(')
    head, rest = (s, '') if paren < 0 else (s[:paren], s[paren:])
    for word in ('virtual', 'inline'):
        if re.search(r'\b' + word + r'\b', head):
            flags.add(word)
            head = re.sub(r'\b' + word + r'\b', ' ', head)
    return re.sub(r'\s+', '', head + rest), flags


def without_initializers(head):
    """The head of a function with a body, without the initializers of a constructor."""
    paren = head.find('(')
    if paren < 0:
        return head
    depth = 0
    for i in range(paren, len(head)):
        depth += {'(': 1, ')': -1}.get(head[i], 0)
        if depth == 0:
            colon = re.search(r'(?<!:):(?!:)', head[i + 1:])
            return head[:i + 1 + colon.start()] if colon else head
    return head


def name_of(statement):
    """The name a plain statement or a function head declares, or None."""
    s = ATTRIBUTE.sub('', statement).strip()
    s = re.sub(r'^' + TEMPLATE.pattern, '', s)
    if not s or re.match(r'(friend|using)\b', s) or re.match(r'(class|struct|enum|union)\s+' + IDENT + r'\s*$', s):
        return None
    if re.search(r'\boperator\b', s) or '~' in s.split('(')[0]:
        return None
    if s.startswith('typedef'):
        m = re.search(r'\(\s*\*\s*(' + IDENT + r')\s*\)', s)
        if m:
            return m.group(1)
        m = re.search(r'(' + IDENT + r')\s*(\[[^\]]*\])?\s*$', s)
        return m.group(1) if m else None
    paren = first_top(s, '(')
    equals = first_top(s, '=')
    if paren >= 0 and (equals < 0 or paren < equals):
        m = re.search(r'(' + IDENT + r')\s*$', s[:paren])
        return m.group(1) if m else None
    head = re.split(r'=|\[|\{', s)[0]
    m = re.search(r'(' + IDENT + r')\s*$', head)
    return m.group(1) if m else None


def first_top(s, char):
    """Index of the first such character outside of brackets and strings, or -1."""
    depth = 0
    i = 0
    while i < len(s):
        c = s[i]
        if c == '"' or c == "'":
            i = skip_string(s, i)
            continue
        if c == char and depth == 0:
            return i
        if c in '([{':
            depth += 1
        elif c in ')]}':
            depth -= 1
        i += 1
    return -1


def kind_of(statement):
    """What a statement of a page is: 'function', 'typedef' or 'constant' as a header declares them, a plain 'variable', or 'code' that runs."""
    s = ATTRIBUTE.sub('', statement).strip()
    s = re.sub(r'^' + TEMPLATE.pattern, '', s)
    if re.match(r'(typedef|using|friend)\b', s):
        return 'typedef'
    if re.search(r'\boperator\b', s):
        return 'function'
    paren = first_top(s, '(')
    equals = first_top(s, '=')
    if paren < 0 or (0 <= equals < paren):
        head = s if equals < 0 else s[:equals]
        if re.match(r'(constexpr|static|const|extern)\b', s):
            return 'constant'
        words = [w for w in re.split(r'[\s*&]+', re.sub(r'\[[^\]]*\]', '', head).strip()) if w]
        plain = all(re.match(r'^(?:' + IDENT + r'::)*' + IDENT + r'(?:<[^<>]*>)?$', w) for w in words)
        return 'variable' if len(words) >= 2 and plain else 'code'
    before = s[:paren]
    if re.search(r'->|\.|\b(return|new|delete|if|while|for|switch|sizeof|case|else|do)\b', before):
        return 'code'
    words = [w for w in re.split(r'[\s*&]+', before.strip()) if w]
    if len(words) >= 2:
        return 'function'
    # A constructor has one word before its parameters, as a call has. A word with a capital is taken
    # as a constructor; cls() or refresh() is a call.
    if len(words) == 1 and re.match(r'^~?[A-Z][A-Za-z0-9_]*$', words[0]):
        return 'function'
    return 'code'


class Header:
    """The declarations of a header: their canonical texts, and the names that are public or protected."""

    def __init__(self, path):
        self.path = path
        self.declarations = {}  # core -> [(flags, line, text)]
        self.by_name = {}       # name -> [(line, text, whether it is an enum, struct or class)]
        self.names = []         # (name, line), public and protected ones in the order of the header
        with open(path, encoding='utf-8') as f:
            self.text = strip_comments(f.read())
        self._scope(self.text, 0, True, 'public', None)

    def _line(self, offset):
        return self.text.count('\n', 0, offset) + 1

    def _add(self, text, offset, visible, name, is_type=False):
        text = text.strip()
        if not text:
            return
        offset += len(self.text[offset:]) - len(self.text[offset:].lstrip())
        core, flags = canonical(text)
        line = self._line(offset)
        self.declarations.setdefault(core, []).append((flags, line, ' '.join(text.split())))
        if name:
            self.by_name.setdefault(name, []).append((line, ' '.join(text.split()), is_type))
            if visible and (name, line) not in self.names:
                self.names.append((name, line))

    def _scope(self, text, base, visible, access, class_name):
        for kind, head, body, head_at, body_at in statements(text):
            # Access labels stand in front of the statement that follows them
            while True:
                m = ACCESS.match(head)
                if not m:
                    break
                access = m.group(1)
                head_at += m.end()
                head = head[m.end():]
            shown = visible and access != 'private'
            if kind == 'plain':
                self._add(head, base + head_at, shown, name_of(head))
            elif kind == 'function':
                head = without_initializers(head)
                self._add(head, base + head_at, shown, name_of(head))
            else:
                m = re.search(r'\b(enum|struct|class|union|namespace)\b(?:\s+class)?\s*(' + IDENT + r')?', head)
                keyword, name = m.group(1), m.group(2)
                whole = head + '{' + body + '}'
                self._add(whole, base + head_at, shown, name, True)
                if keyword == 'enum':
                    for part in split_top(body, ','):
                        enumerator = re.match(r'\s*(' + IDENT + r')', part[0])
                        if enumerator:
                            at = base + body_at + part[1]
                            line = self._line(at + len(part[0]) - len(part[0].lstrip()))
                            self.by_name.setdefault(enumerator.group(1), []).append((line, ' '.join(part[0].split()), False))
                            if shown:
                                self.names.append((enumerator.group(1), line))
                elif keyword in ('struct', 'class', 'union'):
                    self._scope(body, base + body_at, shown, 'private' if keyword == 'class' else 'public', name)
                else:
                    self._scope(body, base + body_at, shown, 'public', class_name)


def split_top(text, separator):
    """[(part, offset)] of a text split at a separator outside of brackets and strings."""
    out, depth, start, i = [], 0, 0, 0
    while i < len(text):
        c = text[i]
        if c == '"' or c == "'":
            i = skip_string(text, i)
            continue
        if c in '({[':
            depth += 1
        elif c in ')}]':
            depth -= 1
        elif c == separator and depth == 0:
            out.append((text[start:i], start))
            start = i + 1
        i += 1
    out.append((text[start:], start))
    return out


def quoted(page_path):
    """([(line, text, where)] of the signatures a page quotes, [(line, reason)] of the cpp blocks taken as samples, the text of the page)."""
    signatures, skipped = [], []
    with open(page_path, encoding='utf-8') as f:
        lines = f.read().split('\n')
    i = 0
    while i < len(lines):
        m = FENCE.match(lines[i])
        if m:
            j = i + 1
            while j < len(lines) and not FENCE.match(lines[j]):
                j += 1
            if m.group(2) == 'cpp':
                raw = '\n'.join(lines[i + 1:j])
                block = strip_comments(raw)
                found, reason = [], None
                if '#include' in raw:
                    reason = 'has an #include'
                elif FUNCTION_BODY.search(block):
                    reason = 'has a function body'
                elif CLASS_DEFINITION.search(block):
                    reason = 'has a class definition'
                else:
                    for kind, head, body, head_at, _ in statements(block):
                        while ACCESS.match(head):
                            end = ACCESS.match(head).end()
                            head_at += end
                            head = head[end:]
                        if not head.strip():
                            continue
                        text = head if kind != 'type' else head + '{' + body + '}'
                        lead = len(head) - len(head.lstrip())
                        line = i + 2 + block.count('\n', 0, head_at + lead)
                        what = 'type' if kind == 'type' else kind_of(head)
                        if what in ('variable', 'code'):
                            reason = 'line %d is %s: %s' % (line, 'a variable' if what == 'variable' else 'code', ' '.join(head.split())[:60])
                            break
                        found.append((line, text.strip(), 'block'))
                if reason:
                    skipped.append((i + 1, reason))
                else:
                    signatures.extend(found)
            i = j + 1
            continue
        h = HEADING.match(lines[i])
        if h:
            text = h.group(2).strip()
            span = re.match(r'^`([^`]+)`$', text)
            if span and '(' in span.group(1) and ')' in span.group(1):
                signatures.append((i + 1, span.group(1), 'heading'))
        i += 1
    return signatures, skipped, '\n'.join(lines)


def check(tree, spec, listing):
    page, _, extra = spec.partition(':')
    page_path = os.path.join(tree, 'docs', page)
    shown = os.path.join('docs', page)
    stem = os.path.splitext(os.path.basename(page))[0]
    own_path = os.path.join(tree, 'src', stem + '.h')
    if not os.path.exists(page_path):
        print('%s:1: no such page' % shown)
        return 1
    if not os.path.exists(own_path):
        print('%s:1: no header src/%s.h for this page' % (shown, stem))
        return 1

    names = [stem + '.h'] + [h for h in PAGE_HEADERS.get(page, []) + [e for e in extra.split(',') if e] if h != stem + '.h']
    headers = []
    for name in names:
        path = os.path.join(tree, 'src', name)
        if not os.path.exists(path):
            print('%s:1: no header src/%s' % (shown, name))
            return 1
        headers.append(Header(path))
    own = headers[0]

    signatures, skipped, text = quoted(page_path)
    problems = 0

    for line, statement, where in signatures:
        core, flags = canonical(statement)
        found = None
        for header in headers:
            for header_flags, header_line, header_text in header.declarations.get(core, []):
                if flags - {'= delete', '= default'} <= header_flags:
                    found = (header, header_line)
                    break
            if found:
                break
        flat = ' '.join(statement.split())
        if found:
            if listing:
                print('%s:%d: ok (%s, src/%s:%d): %s' % (shown, line, where, os.path.basename(found[0].path), found[1], flat))
            continue
        problems += 1
        print('%s:%d: no declaration matches this %s: %s' % (shown, line, 'heading' if where == 'heading' else 'signature', flat))
        whole_type = '{' in statement
        name = name_of(statement) if not whole_type else (re.search(r'\b(?:enum|struct|class|union)\b\s*(' + IDENT + r')', statement) or [None, None])[1]
        hints = 0
        for header in headers:
            for header_line, header_text, is_type in header.by_name.get(name, []) if name else []:
                if is_type != whole_type:
                    continue  # The class itself is no hint for a constructor
                print('    src/%s:%d has: %s' % (os.path.basename(header.path), header_line, header_text if len(header_text) < 400 else header_text[:400] + ' ...'))
                hints += 1
        if not hints:
            print('    no header of this page declares %s' % (('the name ' + name) if name else 'it'))

    missing = 0
    seen = set()
    for name, line in own.names:
        if name in seen:
            continue
        seen.add(name)
        if not re.search(r'(?<![A-Za-z0-9_])' + re.escape(name) + r'(?![A-Za-z0-9_])', text):
            if (page, name) in ALLOWED:
                print('%s:1: allowed, does not mention %s (src/%s.h:%d): %s' % (shown, name, stem, line, ALLOWED[(page, name)]))
                continue
            print('%s:1: does not mention %s (src/%s.h:%d)' % (shown, name, stem, line))
            missing += 1
    for allowed_page, name in ALLOWED:
        if allowed_page == page and (name not in seen or re.search(r'(?<![A-Za-z0-9_])' + re.escape(name) + r'(?![A-Za-z0-9_])', text)):
            print('%s:1: allowed but not needed, take it off the list: %s' % (shown, name))
            missing += 1

    if listing:
        for line, reason in skipped:
            print('%s:%d: cpp block taken as a sample: %s' % (shown, line, reason))

    blocks = sum(1 for s in signatures if s[2] == 'block')
    print('%-22s %3d signatures quoted (%d in blocks, %d in headings), %d mismatched; %d cpp samples skipped; %d names of %s.h, %d not mentioned'
          % (page, len(signatures), blocks, len(signatures) - blocks, problems, len(skipped), len(seen), stem, missing))
    return problems + missing


if __name__ == '__main__':
    args = sys.argv[1:]
    listing = False
    if args and args[0] == '--list':
        listing = True
        args = args[1:]
    if args and args[0].startswith('-'):
        print(__doc__)
        sys.exit(2)
    tree = args.pop(0) if args and os.path.isdir(args[0]) else REPOSITORY
    if not args:
        args = sorted(name for name in os.listdir(os.path.join(tree, 'docs'))
                      if name.endswith('.md') and os.path.exists(os.path.join(tree, 'src', name[:-3] + '.h')))
    total = sum(check(tree, spec, listing) for spec in args)
    print('reported: %d' % total)
    sys.exit(1 if total else 0)
