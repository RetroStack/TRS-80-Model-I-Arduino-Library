#!/usr/bin/env python3
"""Add index lines for declarations of one header, taken from the header itself.

Usage: python3 extras/tools/index-add.py [<tree>] <Header.h> <Code-Structure anchor text> <keywords anchor text> name[:prot][:KEYWORD1|KEYWORD2|LITERAL1] ...

<tree> is a working tree of the library; without one, the repository that holds this script.
Each name's public declarations are read from src/<Header.h> by index-check.py, so a parameter of that
name is not taken for one, and neither a body nor the initializers of a constructor are quoted; a
declaration needs a comment, behind it or on the lines above it. Its Code-Structure line is
"- `<declaration>` // [Protected: ]<the header's comment>", inserted after the line that contains the
Code-Structure anchor; "Protected: " follows the header, and :prot adds it, with a warning, where the
header says public. Its keywords line "name<TAB>CLASS" is inserted after the line that equals the
keywords anchor, with the class index-check expects unless one is given. Constructors and data members
get no keywords line, and neither does a name that has one already.
A call with too few arguments or with an option for <Header.h> prints this text and exits 2, and so does an anchor that does
not match exactly one line; nothing is written then. A name without such a declaration stops the script
with exit status 1 before anything is written.
"""
import importlib.util, os, sys
sys.dont_write_bytecode=True
here=os.path.dirname(os.path.abspath(__file__))
spec=importlib.util.spec_from_file_location('index_check',os.path.join(here,'index-check.py'))
index_check=importlib.util.module_from_spec(spec); spec.loader.exec_module(index_check)


def main(args):
    tree=args.pop(0) if args and os.path.isdir(args[0]) else index_check.REPOSITORY
    if len(args)<4 or args[0].startswith('-'):  # An anchor text may start with '-'
        print(__doc__)
        return 2
    header,cs_anchor,kw_anchor=args[:3]; items=args[3:]
    declarations=index_check.Header(os.path.join(tree,'src',header)).declarations
    cs=open(os.path.join(tree,'Code-Structure.md'),encoding='utf-8').read().split('\n'); kw=open(os.path.join(tree,'keywords.txt'),encoding='utf-8').read().split('\n')
    ci=[i for i,l in enumerate(cs) if cs_anchor in l]; ki=[i for i,l in enumerate(kw) if l==kw_anchor]
    if len(ci)!=1:
        print('index-add.py: the Code-Structure anchor %r matches %d lines; it has to match one' % (cs_anchor, len(ci)), file=sys.stderr)
        return 2
    if len(ki)!=1:
        print('index-add.py: the keywords anchor %r matches %d lines; it has to match one' % (kw_anchor, len(ki)), file=sys.stderr)
        return 2
    ci=ci[0]; ki=ki[0]
    for it in items:
        parts=it.split(':'); name=parts[0]; prot='prot' in parts[1:]; cls=[p for p in parts[1:] if p.startswith(('KEYWORD','LITERAL'))]; cls=cls[0] if cls else None
        decl=[d for d in declarations if d.name==name and d.public and d.comment and d.kind not in ('destructor','class','struct','union','enum')]
        if not decl:
            sys.exit('index-add.py: no declaration with a comment: %s in src/%s' % (name, header))
        for d in decl:
            protected=prot or d.access=='protected'
            if protected and d.access!='protected':
                print('index-add.py: warning: src/%s:%d declares %s public; written as protected' % (header, d.line, name), file=sys.stderr)
            comment=d.comment[0].lower()+d.comment[1:] if protected else d.comment
            ci+=1; cs.insert(ci,'- `%s` // %s%s'%(d.text, 'Protected: ' if protected else '', comment))
        keyword=next((d.keyword for d in decl if d.keyword),None)
        if keyword:
            line=name+'\t'+(cls or keyword); have=[l for l in kw if l.split('\t')[0]==name]
            if not have:
                ki+=1; kw.insert(ki,line)
            elif line not in have:
                print('index-add.py: warning: keywords.txt has %r already; %r not added' % (have[0], line), file=sys.stderr)
    open(os.path.join(tree,'Code-Structure.md'),'w',encoding='utf-8').write('\n'.join(cs)); open(os.path.join(tree,'keywords.txt'),'w',encoding='utf-8').write('\n'.join(kw))
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
