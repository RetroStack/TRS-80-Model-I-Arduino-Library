#!/usr/bin/env python3
# Add index lines for declarations of one header, taken from the header itself.
# Usage: python3 extras/tools/index-add.py [<tree>] <Header.h> <Code-Structure anchor text> <keywords anchor text> name[:prot][:KEYWORD1|KEYWORD2|LITERAL1] ...
#   <tree> is a working tree of the library; without one, the repository that holds this script.
#   Each name's declaration line is looked up in src/<Header.h>; its Code-Structure line is
#   "- `<signature>` // [Protected: ]<the header's comment>", inserted after the line that contains the
#   Code-Structure anchor; its keywords line "name<TAB>CLASS" is inserted after the line that equals the keywords anchor.
import os,sys,re
args=sys.argv[1:]
tree=args.pop(0) if args and os.path.isdir(args[0]) else os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
if len(args)<4:
    sys.exit('usage: python3 extras/tools/index-add.py [<tree>] <Header.h> <Code-Structure anchor text> <keywords anchor text> name[:prot][:CLASS] ...')
header,cs_anchor,kw_anchor=args[:3]; items=args[3:]
src=open(os.path.join(tree,'src',header)).read().split('\n')
cs=open(os.path.join(tree,'Code-Structure.md')).read().split('\n'); kw=open(os.path.join(tree,'keywords.txt')).read().split('\n')
ci=[i for i,l in enumerate(cs) if cs_anchor in l]; assert len(ci)==1, ('Code-Structure anchor', cs_anchor, len(ci))
ki=[i for i,l in enumerate(kw) if l==kw_anchor]; assert len(ki)==1, ('keywords anchor', kw_anchor, len(ki))
ci=ci[0]; ki=ki[0]
for it in items:
    parts=it.split(':'); name=parts[0]; prot='prot' in parts; cls=[p for p in parts[1:] if p.startswith(('KEYWORD','LITERAL'))]; cls=cls[0] if cls else 'KEYWORD2'
    decl=[l for l in src if '//' in l and not l.strip().startswith('//') and re.search(r'(^|[^A-Za-z0-9_~])'+re.escape(name)+r'\s*(\(|=|;|\))', l.split('//',1)[0])]
    assert decl, ('no declaration with a comment', name)
    for d in decl:
        code,comment=d.split('//',1); sig=code.strip().rstrip(';').strip()
        sig=re.sub(r'\s+',' ',sig); sig=re.sub(r' \*(?=\w)','* ',sig) if False else sig
        comment=comment.strip(); comment=comment[0].lower()+comment[1:] if prot else comment
        line='- `%s` // %s%s'%(sig, 'Protected: ' if prot else '', comment)
        ci+=1; cs.insert(ci,line)
    if (name+'\t'+cls) not in kw:
        ki+=1; kw.insert(ki,name+'\t'+cls)
open(os.path.join(tree,'Code-Structure.md'),'w').write('\n'.join(cs)); open(os.path.join(tree,'keywords.txt'),'w').write('\n'.join(kw))
