#!/usr/bin/env python3
"""Check the two indexes of the library, keywords.txt and Code-Structure.md, against the headers of src/.

Usage: python3 extras/tools/index-check.py [<tree>]           both reports; exit 1 when one of them has a line
       python3 extras/tools/index-check.py --order [<tree>]   also print entries of Code-Structure.md that leave the order of their header
       python3 extras/tools/index-check.py --dump [<tree>]    print what was taken from the headers, one declaration per line, and stop

<tree> is a working tree of the library; without one, the repository that holds this script is checked.
Every finding is one line that starts with file:line. The last line ends with "findings:" and their
number. A call with another option or a second argument prints this text and exits 2.

What is taken from a header
  Every src/*.h is read as text; nothing is included or compiled, so a header whose driver is not
  installed (Display_ILI9325.h) is read like the others. Comments, strings and function bodies are
  skipped. A macro that a header defines and undefines again is a generator local to that header: its
  uses are expanded (the accessors of Model1LowLevel come from one) and its name is not public.
  A declaration is public when neither it nor a class around it is private; protected counts as public,
  because a sketch derives from the screens and the provider bases. Left out: include guards, friends,
  forward declarations, operators and deleted functions. "using Print::println;" in a class declares
  println as a method of that class.

Report A, keywords.txt
  missing      a public name that has no entry
  undeclared   an entry whose name no header declares in public (it says so when the name is private)
  token        an entry with the wrong token: types (classes, structs, enums, typedefs) and the global
               instances are KEYWORD1, methods, functions and macros with parameters are KEYWORD2,
               constants, enumerators and macros without parameters are LITERAL1
  form         a line that is not name<TAB>TOKEN, with one tab and nothing behind the token
  duplicate    a name that has a second entry
  Constructors, destructors and data members have no entry of their own.

Report B, Code-Structure.md
  A heading or a bold line that names headers in parentheses, "## Screen (Screen.h)", starts the
  entries of these headers; a bold line without one goes back to the headers of its heading. An entry
  is a list item whose first code spans, up to " // ", quote declarations: a signature as the header
  has it, or a bare name for a constant, a macro, a typedef or a type.
  unlisted     a public declaration that no entry of its header's sections quotes. Functions, methods,
               constructors, destructors and macros with parameters need their signature; a constant,
               a typedef, an enum, a struct, a macro, an instance, a using declaration or a data
               member of a class needs its name or its statement in a first code span; an enumerator
               or a member of a struct needs its name anywhere in an entry; a class needs its name
               anywhere in its section, where the heading has it.
  signature    a quoted signature that no declaration of the section's headers matches
  name         a quoted name that no header of the section declares
  private      an entry that quotes a private declaration
  access       an entry whose label disagrees with the header: an entry for a protected declaration
               starts its comment with "Protected" or stands below a bold line that says "Protected",
               and an entry for a public one does neither
  Signatures are compared without whitespace and without __attribute__((...)). An entry may leave out
  virtual, inline, override, "= 0", "= default" and a leading template <...>, but may not claim one of
  them that the header does not have. Everything else has to be as in the header: static, explicit,
  constexpr, const, the return type, the parameter names and the default arguments. The body of an
  inline function, the initializers of a constructor and the closing ";" are not part of a signature.
  sig-check.py loads this script's scanner (statements(), canonical() and their helpers) and applies
  the same rule to the pages of docs/, so a fix to the scanner serves both checkers.

The exit status is 0 only when both reports are empty. ALLOWED below lists what is left out of the
reports on purpose, each with its reason; these are printed under "allowed" and do not count.
"""
import bisect
import glob
import os
import re
import sys

# The working tree this script is part of: extras/tools/ is two folders below its root
REPOSITORY = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))

# What the reports leave out on purpose: (kind of finding, name) -> the reason, which is printed with it.
# The name is the one of the entry for the kinds of keywords.txt, Header.h:name for 'unlisted', 'private'
# and 'order', the quoted name for 'name' and the quoted text for 'signature'. An item that is no longer
# found is reported, so that the list does not outlive its reasons. Examples of the form:
#     ('undeclared', 'println'): 'inherited from Print; kept so that the IDE colors it for the loggers',
#     ('unlisted', 'ROMSignatures.h:DIAG_ROM'): 'a row name of the table, reached through ROM_SIGNATURES',
# The list is empty: both indexes hold every public name of every header, the internal ones included.
ALLOWED = {
}

IDENT = r'[A-Za-z_][A-Za-z0-9_]*'
ACCESS = re.compile(r'\s*(public|protected|private)\s*:(?!:)')
TYPE_HEAD = re.compile(r'\b(enum|struct|class|union|namespace)\b')
ATTRIBUTE = re.compile(r'__attribute__\s*\(\((?:[^()]|\((?:[^()]|\([^()]*\))*\))*\)\)')
TEMPLATE = re.compile(r'\s*template\s*<(?:[^<>]|<[^<>]*>)*>\s*')
DIVIDER = re.compile(r'^[\s=\-*#~]{4,}|[=\-*#~]{4,}\s*$')

# kind of a declaration -> token of its keywords.txt entry
KEYWORD_OF = {
    'class': 'KEYWORD1', 'struct': 'KEYWORD1', 'union': 'KEYWORD1', 'enum': 'KEYWORD1',
    'typedef': 'KEYWORD1', 'instance': 'KEYWORD1',
    'function': 'KEYWORD2', 'method': 'KEYWORD2', 'macro function': 'KEYWORD2', 'using': 'KEYWORD2',
    'constant': 'LITERAL1', 'enumerator': 'LITERAL1', 'macro': 'LITERAL1',
}
NEEDS_SIGNATURE = ('function', 'method', 'constructor', 'destructor', 'macro function')
NEEDS_MENTION = ('enumerator', 'field')
NEEDS_SECTION_MENTION = ('class',)


def canonical(text, drop_delete=False):
    """(core, flags) of a declaration or of a quoted one: the text without whitespace and without the
    words an entry may leave out, and which of these words it has. With drop_delete, "= delete" is
    taken off as well, as sig-check.py does; here a deleted function is never a declaration."""
    s = ATTRIBUTE.sub(' ', text).strip().rstrip(';').strip()
    flags = set()
    ending = r'=\s*(0|delete|default)\s*$' if drop_delete else r'=\s*(0|default)\s*$'
    changed = True
    while changed:
        changed = False
        m = re.search(ending, s)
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


def skip_string(text, i):
    quote = text[i]
    j = i + 1
    while j < len(text) and text[j] != quote:
        j += 2 if text[j] == '\\' else 1
    return j + 1


def match_bracket(text, i, opening='{', closing='}'):
    """Index of the bracket that closes the one at i."""
    depth = 0
    j = i
    while j < len(text):
        c = text[j]
        if c == '"' or c == "'":
            j = skip_string(text, j)
            continue
        if c == opening:
            depth += 1
        elif c == closing:
            depth -= 1
            if depth == 0:
                return j
        j += 1
    return len(text) - 1


def first_top(text, char, start=0):
    """Index of the first such character outside of brackets and strings, or -1."""
    depth = 0
    i = start
    while i < len(text):
        c = text[i]
        if c == '"' or c == "'":
            i = skip_string(text, i)
            continue
        if c == char and depth == 0:
            return i
        if c in '([{':
            depth += 1
        elif c in ')]}':
            depth -= 1
        i += 1
    return -1


def split_top(text, separator=','):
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


def statements(text):
    """[(kind, head, body, offset of head, offset of body, offset of the end)] of one scope.

    kind is 'plain' for a statement that ends in ';', 'function' for a function with a body and
    'type' for an enum, struct, class, union or namespace with a body. Whether a braced head is a
    type or a function is decided without its template <...>, whose defaults may hold '(' or '='."""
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
            j = match_bracket(text, i)
            head = text[start:i]
            bare = TEMPLATE.sub(' ', ATTRIBUTE.sub('', head))
            if '(' not in bare and TYPE_HEAD.search(bare):
                end = text.find(';', j)
                end = n - 1 if end < 0 else end
                if re.search(r'\bnamespace\b', bare):
                    end = j
                out.append(('type', head, text[i + 1:j], start, i + 1, end))
                i = start = end + 1
                continue
            if head.rstrip().endswith('=') or '(' not in bare:
                i = j + 1  # A braced initializer: the statement goes on to its ';'
                continue
            out.append(('function', head, text[i + 1:j], start, i + 1, j))
            i = start = j + 1
            continue
        elif c == ';' and paren == 0:
            out.append(('plain', text[start:i], '', start, i, i))
            start = i + 1
        i += 1
    return out


def without_braced_initializer(declarator):
    """A declarator without its trailing braced initializer: 'uint8_t x{5}' -> 'uint8_t x'."""
    depth, last = 0, -1
    i = 0
    while i < len(declarator):
        c = declarator[i]
        if c == '"' or c == "'":
            i = skip_string(declarator, i)
            continue
        if c == '{' and depth == 0:
            last = i
        if c in '([{':
            depth += 1
        elif c in ')]}':
            depth -= 1
        i += 1
    if last < 0 or declarator[match_bracket(declarator, last) + 1:].strip():
        return declarator
    return declarator[:last].rstrip()


class Declaration:
    def __init__(self, header, line, scope, access, kind, name, text, comment):
        self.header = header    # file name, 'Screen.h'
        self.line = line
        self.scope = scope      # name of the class or struct around it, '' at file scope
        self.access = access    # 'public', 'protected' or 'private', the classes around it counted in
        self.kind = kind
        self.name = name
        self.text = ' '.join(ATTRIBUTE.sub(' ', text).split())
        self.comment = comment
        core, self.flags = canonical(text)
        self.cores = {core}
        self.listed = False

    def quoted_by(self, core, flags):
        return core in self.cores and flags <= self.flags

    @property
    def public(self):
        return self.access != 'private'

    @property
    def keyword(self):
        return KEYWORD_OF.get(self.kind)


class Header:
    """The declarations of one header, in its order."""

    def __init__(self, path):
        self.name = os.path.basename(path)
        self.declarations = []
        with open(path, encoding='utf-8') as f:
            raw = f.read()
        self._strip_comments(raw)
        self._preprocess()
        self._scope(self.code, 0, 'public', '', 'file')
        self.declarations.sort(key=lambda d: d.line)  # The macros were taken first

    # ----- comments ------------------------------------------------------------------------------

    def _strip_comments(self, raw):
        """self.code: the text with comments blanked; self.comments: line -> text of its // comment."""
        out, comments = [], {}
        i, n, line = 0, len(raw), 1
        while i < n:
            c = raw[i]
            if c == '"' or c == "'":
                j = skip_string(raw, i)
                out.append(raw[i:j])
                line += raw.count('\n', i, j)
                i = j
            elif raw.startswith('//', i):
                j = raw.find('\n', i)
                j = n if j < 0 else j
                comments[line] = (comments.get(line, '') + ' ' + raw[i + 2:j].strip()).strip()
                out.append(' ' * (j - i))
                i = j
            elif raw.startswith('/*', i):
                j = raw.find('*/', i + 2)
                j = n if j < 0 else j + 2
                out.append(''.join(ch if ch == '\n' else ' ' for ch in raw[i:j]))
                line += raw.count('\n', i, j)
                i = j
            else:
                if c == '\n':
                    line += 1
                out.append(c)
                i += 1
        self.code = ''.join(out)
        self.comments = comments

    def _comment_at(self, first, head_last, last):
        """The comment of a declaration: behind it on its line, else the comment lines directly above it."""
        for line in (head_last, last):
            if line in self.comments and self.has_code[line]:
                return self.comments[line]
        block = []
        line = first - 1
        while line >= 1 and line in self.comments and not self.has_code[line]:
            if DIVIDER.search(self.comments[line]):
                break
            block.append(self.comments[line])
            line -= 1
        return ' '.join(reversed(block))

    # ----- preprocessor --------------------------------------------------------------------------

    def _preprocess(self):
        """Take the macros out of self.code, blank the preprocessor lines and expand the local generators."""
        lines = self.code.split('\n')
        self.has_code = {number: bool(text.strip()) for number, text in enumerate(lines, 1)}
        macros = []
        undefined = set()
        previous = None
        i = 0
        while i < len(lines):
            if not lines[i].lstrip().startswith('#'):
                i += 1
                continue
            first = i
            directive = lines[i]
            while directive.rstrip().endswith('\\') and i + 1 < len(lines):
                i += 1
                directive = directive.rstrip()[:-1] + ' ' + lines[i]
            for k in range(first, i + 1):
                lines[k] = ''
            i += 1
            m = re.match(r'\s*#\s*(\w+)\s*(.*)$', directive, re.S)
            if not m:
                continue
            word, rest = m.group(1), m.group(2).strip()
            if word == 'undef':
                undefined.add(rest.split()[0])
            elif word == 'define':
                d = re.match(r'(' + IDENT + r')(\(([^)]*)\))?\s*(.*)$', rest, re.S)
                if d:
                    params = None if d.group(2) is None else [p.strip() for p in d.group(3).split(',') if p.strip()]
                    body = ' '.join(d.group(4).split())
                    guard = previous == ('ifndef', d.group(1)) and params is None and not body
                    if not guard:
                        macros.append((d.group(1), params, body, first + 1, i))
            previous = (word, rest.split()[0] if rest.split() else '')
        self.code = '\n'.join(lines)

        local = {name: (params, body) for name, params, body, _, _ in macros if name in undefined}
        for name, params, _, first, last in macros:
            if name in undefined:
                continue
            text = name if params is None else '%s(%s)' % (name, ', '.join(params))
            kind = 'macro' if params is None else 'macro function'
            self.declarations.append(Declaration(self.name, first, '', 'public', kind, name, text,
                                                 self._comment_at(first, last, last)))
        local = {name: macro for name, macro in local.items() if macro[0] is not None}
        if local:
            self._expand(local)

    def _expand(self, local):
        """Replace every use of a local macro with parameters by its text, on the line of the use."""
        pattern = re.compile(r'\b(' + '|'.join(re.escape(n) for n in local) + r')\s*\(')
        for _ in range(50):
            m = pattern.search(self.code)
            if not m:
                return
            params, body = local[m.group(1)]
            close = match_bracket(self.code, m.end() - 1, '(', ')')
            arguments = [a.strip() for a, _ in split_top(self.code[m.end():close])]
            used = self.code[m.start():close + 1]
            text = body
            for param, argument in zip(params, arguments):
                text = re.sub(r'\b' + re.escape(param) + r'\b', argument, text)
            text = re.sub(r'\s*##\s*', '', text)
            # The line count stays: the expansion takes the line breaks of the use it replaces
            self.code = self.code[:m.start()] + text + '\n' * used.count('\n') + self.code[close + 1:]

    # ----- declarations --------------------------------------------------------------------------

    def _line(self, offset):
        if not hasattr(self, '_starts') or self._starts_of is not self.code:
            self._starts = [0] + [m.end() for m in re.finditer('\n', self.code)]
            self._starts_of = self.code
        return bisect.bisect_right(self._starts, offset)

    def _add(self, offset, head_end, end, scope, access, kind, name, text):
        first = self._line(offset)
        declaration = Declaration(self.name, first, scope, access, kind, name, text,
                                  self._comment_at(first, self._line(head_end), self._line(end)))
        self.declarations.append(declaration)
        return declaration

    def _scope(self, text, base, access, scope, scope_kind):
        own = 'private' if scope_kind == 'class' else 'public'
        outer = access

        def effective():
            order = ('public', 'protected', 'private')
            return order[max(order.index(outer), order.index(own))]

        for kind, head, body, head_at, body_at, end in statements(text):
            while True:
                m = ACCESS.match(head)
                if not m:
                    break
                own = m.group(1)
                head_at += m.end()
                head = head[m.end():]
            lead = len(head) - len(head.lstrip())
            at = base + head_at + lead
            head_end = base + head_at + max(len(head.rstrip()) - 1, 0)
            if not head.strip():
                continue
            if kind == 'type':
                self._type(head, body, at, head_end, base + body_at, effective(), scope)
            else:
                self._statement(head, at, head_end, base + end, effective(), scope, scope_kind)

    def _type(self, head, body, at, head_end, body_at, access, scope):
        bare = TEMPLATE.sub(' ', ATTRIBUTE.sub('', head), count=1).strip()
        m = re.search(r'\b(enum|struct|class|union|namespace)\b(\s+class\b|\s+struct\b)?\s*(' + IDENT + r')?', bare)
        keyword, name = m.group(1), m.group(3)
        if keyword == 'namespace':
            self._scope(body, body_at, access, scope, 'file')
            return
        if keyword == 'enum':
            if name:
                self._add(at, head_end, head_end, scope, access, 'enum', name, bare)
            for part, offset in split_top(body):
                e = re.match(r'\s*(' + IDENT + r')', part)
                if e:
                    where = body_at + offset + e.start(1)
                    last = body_at + offset + len(part.rstrip()) - 1
                    self._add(where, last, last, scope, access, 'enumerator', e.group(1), ' '.join(part.split()))
            return
        if name:
            self._add(at, head_end, head_end, scope, access, keyword, name, '%s %s' % (keyword, name))
        self._scope(body, body_at, access, name or scope, keyword)

    def _statement(self, head, at, head_end, end, access, scope, scope_kind):
        s = ' '.join(ATTRIBUTE.sub(' ', head).split())
        template = TEMPLATE.match(s)
        bare = s[template.end():] if template else s
        if not bare or re.match(r'(friend|using\s+namespace)\b', bare):
            return
        if re.match(r'(class|struct|union)\s+' + IDENT + r'$', bare) or re.match(r'enum\s+(class\s+)?' + IDENT + r'(\s*:[\w\s]+)?$', bare):
            return  # A forward declaration
        alias = re.match(r'using\s+(' + IDENT + r')\s*=', bare)
        if alias:
            self._add(at, head_end, end, scope, access, 'typedef', alias.group(1), s)
            return
        taken = re.match(r'using\s+(?:' + IDENT + r'\s*::\s*)+(' + IDENT + r')$', bare)
        if taken:
            self._add(at, head_end, end, scope, access, 'using', taken.group(1), s)
            return
        if bare.startswith('using'):
            return
        if bare.startswith('typedef'):
            m = re.search(r'\(\s*\*\s*(' + IDENT + r')\s*\)', bare) or re.search(r'(' + IDENT + r')\s*(\[[^\]]*\])?\s*$', bare)
            if m:
                self._add(at, head_end, end, scope, access, 'typedef', m.group(1), s)
            return
        if re.search(r'\boperator\b', bare):
            return
        # Searched behind the template <...>, so that a default template argument is no initializer
        behind = template.end() if template else 0
        paren = first_top(s, '(', behind)
        equals = first_top(s, '=', behind)
        before = s[:paren] if paren >= 0 else ''
        if paren >= 0 and (equals < 0 or paren < equals) and re.search(IDENT + r'\s*$', before):
            close = match_bracket(s, paren, '(', ')')
            tail = s[close + 1:]
            colon = re.search(r'(?<!:):(?!:)', tail)
            if colon:
                tail = tail[:colon.start()]  # The initializers of a constructor
            if re.search(r'=\s*delete\s*$', tail):
                return
            name = re.search(r'(~?\s*' + IDENT + r')\s*$', before).group(1).replace(' ', '')
            if name.startswith('~'):
                kind, name = 'destructor', name[1:]
            elif name == scope:
                kind = 'constructor'
            else:
                kind = 'method' if scope else 'function'
            self._add(at, head_end, end, scope, access, kind, name, s[:close + 1] + tail.rstrip())
            return
        # A variable: a constant, a global instance or a data member, its initializer "= value" or "{value}"
        declarator = without_braced_initializer(s if equals < 0 else s[:equals])
        pointer = re.search(r'\(\s*\*\s*(' + IDENT + r')\s*\)', declarator)
        plain = re.sub(r'\bPROGMEM\b', ' ', re.sub(r'\[[^\]]*\]', ' ', declarator))
        m = pointer or re.search(r'(' + IDENT + r')\s*$', plain.split(':')[0] if scope and ':' in plain and '::' not in plain else plain)
        if not m:
            return
        name = m.group(1)
        constant = bool(re.match(r'(?:(?:static|inline|extern)\s+)*(?:const|constexpr)\b', bare)) and not pointer
        if scope:
            if constant and re.search(r'\b(static|constexpr)\b', bare):
                kind = 'constant'
            else:
                kind = 'field' if scope_kind in ('struct', 'union') else 'member'
        else:
            kind = 'constant' if constant and not bare.startswith('extern') else 'instance'
        declaration = self._add(at, head_end, end, scope, access, kind, name, s)
        declaration.cores.add(canonical(declarator)[0])


def read_headers(tree):
    paths = sorted(glob.glob(os.path.join(tree, 'src', '*.h')))
    return [Header(path) for path in paths]


# ----- Report A: keywords.txt ---------------------------------------------------------------------

def report_keywords(tree, headers, findings):
    path = os.path.join(tree, 'keywords.txt')
    shown = 'keywords.txt'
    expected, private, where = {}, {}, {}
    for header in headers:
        for d in header.declarations:
            if not d.keyword:
                continue
            if d.public:
                expected.setdefault(d.name, set()).add(d.keyword)
                where.setdefault(d.name, d)
            else:
                private.setdefault(d.name, d)
    seen = {}
    with open(path, encoding='utf-8') as f:
        lines = f.read().split('\n')
    for number, line in enumerate(lines, 1):
        if not line.strip() or line.startswith('#'):
            continue
        strict = re.match(r'^(\S+)\t(KEYWORD[123]|LITERAL[12])$', line)
        parts = line.split()
        name, keyword = parts[0], parts[-1]
        if not strict:
            findings.append(('form', name, '%s:%d: not name<TAB>TOKEN: %r' % (shown, number, line)))
        if name in seen:
            findings.append(('duplicate', name, '%s:%d: %s has an entry at line %d already' % (shown, number, name, seen[name])))
            continue
        seen[name] = number
        if name not in expected:
            if name in private:
                d = private[name]
                findings.append(('undeclared', name, '%s:%d: %s is private (src/%s:%d)' % (shown, number, name, d.header, d.line)))
            else:
                findings.append(('undeclared', name, '%s:%d: no header declares %s' % (shown, number, name)))
        elif keyword not in expected[name]:
            d = where[name]
            findings.append(('token', name, '%s:%d: %s is %s, a %s is %s (src/%s:%d)'
                             % (shown, number, name, keyword, d.kind, ' or '.join(sorted(expected[name])), d.header, d.line)))
    for name in sorted(expected, key=lambda n: (where[n].header, where[n].line)):
        if name not in seen:
            d = where[name]
            findings.append(('missing', name, 'src/%s:%d: %s (%s, %s) has no entry in %s'
                             % (d.header, d.line, name, d.kind, ' or '.join(sorted(expected[name])), shown)))


# ----- Report B: Code-Structure.md ----------------------------------------------------------------

HEADING = re.compile(r'^(#{2,6})\s+(.*?)\s*$')
BOLD = re.compile(r'^\*\*(.+?)\*\*:?\s*$')
HEADER_NAME = re.compile(r'\b([A-Za-z0-9_]+\.h)\b')


def headers_named(text):
    found = []
    for group in re.findall(r'\(([^()]*)\)', text):
        found.extend(HEADER_NAME.findall(group))
    return found


def lead_spans(item):
    """(the code spans in front of ' // ', the whole text) of a list item."""
    spans, i = [], 0
    while i < len(item):
        if item[i] == '`':
            j = item.find('`', i + 1)
            if j < 0:
                break
            spans.append(item[i + 1:j])
            i = j + 1
            continue
        if item.startswith(' // ', i) or item.startswith(' //', i) and i + 3 == len(item):
            break
        i += 1
    return spans


def report_structure(tree, headers, findings, order):
    path = os.path.join(tree, 'Code-Structure.md')
    shown = 'Code-Structure.md'
    by_header = {h.name: h for h in headers}
    with open(path, encoding='utf-8') as f:
        lines = f.read().split('\n')

    section, sub = [], None
    protected_group = False  # whether the bold line above the entries says that they are protected
    section_line = {}    # header -> line of its first section
    entry_text = {}      # header -> text of the entries of its sections
    section_text = {}    # header -> text of the headings, bold lines and entries of its sections
    block, previous = 0, {}

    def current():
        return sub if sub is not None else section

    for number, line in enumerate(lines, 1):
        heading = HEADING.match(line)
        bold = BOLD.match(line)
        if heading or bold:
            block += 1
            protected_group = bool(bold) and 'Protected' in line
            named = headers_named(line)
            if heading and len(heading.group(1)) == 2:
                section, sub = named, None
            else:
                sub = named or None
            for name in current():
                if name not in by_header:
                    findings.append(('name', name, '%s:%d: there is no src/%s' % (shown, number, name)))
                section_line.setdefault(name, number)
                section_text[name] = section_text.get(name, '') + '\n' + line
            continue
        names = [name for name in current() if name in by_header]
        if not names:
            continue
        for name in names:
            section_text[name] = section_text.get(name, '') + '\n' + line
        if not line.startswith('- '):
            continue
        for name in names:
            entry_text[name] = entry_text.get(name, '') + '\n' + line
        for span in lead_spans(line[2:]):
            core, flags = canonical(span)
            bare = re.match(r'^' + IDENT + r'$', span.strip())
            matches = []
            for name in names:
                for d in by_header[name].declarations:
                    if bare:
                        if d.name == span.strip() and d.kind != 'destructor':
                            matches.append(d)
                    elif d.quoted_by(core, flags):
                        matches.append(d)
            public = [d for d in matches if d.public]
            if public:
                comment = line.find(' // ')
                labelled = protected_group or (comment >= 0 and line[comment + 4:].lstrip().startswith('Protected'))
                for d in public:
                    if (d.access == 'protected') != labelled:
                        findings.append(('access', '%s:%s' % (d.header, d.name),
                                         '%s:%d: %s is %s in src/%s:%d, and the entry %s'
                                         % (shown, number, d.name, d.access, d.header, d.line,
                                            'says it is protected' if labelled else 'does not say so')))
                    if not bare or d.kind not in NEEDS_SIGNATURE:
                        d.listed = True
                    key = (block, d.header)
                    if order and d.kind not in ('constructor',) and key in previous and previous[key][0] > d.line:
                        findings.append(('order', '%s:%s' % (d.header, d.name),
                                         '%s:%d: %s (src/%s:%d) stands behind %s (src/%s:%d)'
                                         % (shown, number, d.name, d.header, d.line, previous[key][1], d.header, previous[key][0])))
                    previous[key] = (d.line, d.name)
                continue
            if matches:
                d = matches[0]
                findings.append(('private', '%s:%s' % (d.header, d.name),
                                 '%s:%d: quotes a private declaration (src/%s:%d): %s' % (shown, number, d.header, d.line, span)))
                continue
            elsewhere = []
            for h in headers:
                for d in h.declarations:
                    if (d.name == span.strip() if bare else d.quoted_by(core, flags)) and d.public:
                        elsewhere.append(d)
            if bare:
                hint = '; src/%s:%d declares it' % (elsewhere[0].header, elsewhere[0].line) if elsewhere else ''
                findings.append(('name', span.strip(), '%s:%d: %s declares no %s%s'
                                 % (shown, number, ', '.join(names), span.strip(), hint)))
                continue
            findings.append(('signature', span, '%s:%d: no declaration of %s matches: %s' % (shown, number, ', '.join(names), span)))
            if elsewhere:
                findings.append(('hint', span, '    src/%s:%d has it' % (elsewhere[0].header, elsewhere[0].line)))
                continue
            m = re.search(r'(~?' + IDENT + r')\s*\(', span)
            wanted = m.group(1).lstrip('~') if m else None
            for name in names:
                for d in by_header[name].declarations:
                    if wanted and d.name == wanted and d.kind in NEEDS_SIGNATURE:
                        findings.append(('hint', span, '    src/%s:%d has: %s' % (d.header, d.line, d.text)))

    for header in headers:
        for d in header.declarations:
            if not d.public or d.listed:
                continue
            if d.kind in NEEDS_MENTION:
                text = entry_text.get(d.header, '')
            elif d.kind in NEEDS_SECTION_MENTION:
                text = section_text.get(d.header, '')
            else:
                text = None
            if text is not None and re.search(r'(?<![A-Za-z0-9_])' + re.escape(d.name) + r'(?![A-Za-z0-9_])', text):
                continue
            at = '%s:%d' % (shown, section_line[d.header]) if d.header in section_line else '%s has no section for %s' % (shown, d.header)
            findings.append(('unlisted', '%s:%s' % (d.header, d.name),
                             'src/%s:%d: not listed (%s): %s %s' % (d.header, d.line, at, d.kind, d.text if len(d.text) < 200 else d.text[:200] + ' ...')))


# ----- main ---------------------------------------------------------------------------------------

def dump(headers):
    for header in headers:
        for d in header.declarations:
            print('%s:%d\t%s\t%s\t%s\t%s\t%s\t%s' % (d.header, d.line, d.access, d.kind, d.scope or '-', d.name, d.text, d.comment))


def main(args):
    order = '--order' in args
    dumping = '--dump' in args
    args = [a for a in args if a not in ('--order', '--dump')]
    tree = args.pop(0) if args and os.path.isdir(args[0]) else REPOSITORY
    if args:
        print(__doc__)
        return 2
    headers = read_headers(tree)
    if dumping:
        dump(headers)
        return 0

    reports = (
        ('A', 'keywords.txt', ('missing', 'undeclared', 'token', 'form', 'duplicate')),
        ('B', 'Code-Structure.md', ('unlisted', 'signature', 'name', 'private', 'access') + (('order',) if order else ())),
    )
    total = 0
    allowed_seen = []
    for letter, title, kinds in reports:
        findings = []
        if letter == 'A':
            report_keywords(tree, headers, findings)
        else:
            report_structure(tree, headers, findings, order)
        print('Report %s: %s' % (letter, title))
        counts = dict.fromkeys(kinds, 0)
        skip_hint = False
        for kind, name, text in findings:
            if kind == 'hint':
                if not skip_hint:
                    print(text)
                continue
            skip_hint = (kind, name) in ALLOWED
            if skip_hint:
                allowed_seen.append((kind, name, text))
                continue
            counts[kind] += 1
            print('%-10s %s' % (kind, text))
        print('  ' + ', '.join('%s %d' % (kind, counts[kind]) for kind in kinds))
        print()
        total += sum(counts.values())

    if allowed_seen:
        print('allowed (%d):' % len(allowed_seen))
        for kind, name, text in allowed_seen:
            print('  %-10s %s  [%s]' % (kind, text, ALLOWED[(kind, name)]))
    reported = {kind for _, _, kinds in reports for kind in kinds}
    unused = [key for key in ALLOWED if key[0] in reported and key not in {(k, n) for k, n, _ in allowed_seen}]
    for kind, name in unused:
        print('allowed but not found, take it off the list: %s %s' % (kind, name))
    total += len(unused)
    declarations = sum(len(h.declarations) for h in headers)
    print('%d headers, %d declarations, %d of them public; findings: %d'
          % (len(headers), declarations, sum(1 for h in headers for d in h.declarations if d.public), total))
    return 1 if total else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
