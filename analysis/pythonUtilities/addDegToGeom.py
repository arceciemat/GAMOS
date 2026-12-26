"""Add the unit *deg to the angles without unit in GAMOS geometry files.

  python3 addDegToGeom.py -n FILE1 FILE2 ...   only list what would change
  python3 addDegToGeom.py FILE1 FILE2 ...      change the files; the previous version of each file
                                               is kept as FILE.old (or .old2, .old3 ... if it exists)

Prints the number of angles changed in each file, the expressions changed (EXPR)
and the lines to be checked by hand (CHECK). Parameters that already have an angle unit
(:P ANG 30.*deg) are only known if they are defined in the same file."""
import re,sys,os,shutil
AP={'TUBS':[3,4],'CONS':[5,6],'PARA':[3,4,5],'TRAP':[1,2,6,10],'SPHERE':[2,3,4,5],'TORUS':[3,4],'POLYCONE':[0,1],'POLYHEDRA':[0,1],'HYPE':[2,3],'TWISTEDBOX':[0],'TWISTEDTRAP':[0,2,3,10],'TWISTEDTRD':[5],'TWISTEDTUBS':[0,4]}
U=re.compile(r'([*/])(deg|degree|rad|radian|mrad|milliradian)\b')
FUN=re.compile(r'\b[a-z]\w*\([^()]*\)')
def isAngle(x,ang):
    """True if the expression has an angle unit. As in Geant4: '/deg' cancels a unit and the arguments of functions do not count"""
    x=x.replace(' ',''); old=None
    while old!=x: # remove functions, and then the parentheses that are not functions
        old=x; x=FUN.sub('1',x)
        if old==x: x=re.sub(r'\(([^()]*)\)',r'\1',x,count=1) if FUN.search(x) is None else x
    n=sum(1 if m.group(1)=='*' else -1 for m in U.finditer(x))
    for m in re.finditer(r'(/?)\$(\w+)',x):
        if m.group(2) in ang: n+= -1 if m.group(1) else 1
    return n>0
NUM=re.compile(r'^[-+]?(\d+\.?\d*|\.\d+)([eE][-+]?\d+)?$')
if len(sys.argv)<2: sys.exit(__doc__)
dry='-n' in sys.argv; n=0
for f in [a for a in sys.argv[1:] if a!='-n']:
    if not os.path.isfile(f): print('NOT FOUND',f); continue
    s=open(f,newline='',errors='surrogateescape').read(); out=[]; ang=set(); ch=0
    prev=False
    for no,l in enumerate(s.splitlines(True),1):
        code=l
        c=min([x for x in (l.find('//'),l.find('#')) if x>=0] or [len(l)]); code=l[:c]
        w=[(m.start(),m.end(),m.group().strip('"')) for m in re.finditer(r'"[^"]*"|\S+',code)]
        idx=[]
        if w and not prev:
            t=w[0][2].upper(); W=[x[2] for x in w]
            if t in (':P',':PS') and len(W)>2: (ang.add if isAngle(W[2],ang) else ang.discard)(W[1])
            if t==':ROTM' and len(W) in (5,8): idx=range(2,len(W))
            elif t==':ROTM' and len(W)!=11: print('CHECK',f,no,l.rstrip())
            elif t in(':VOLU',':SOLID') and len(W)>2 and W[2] in AP:
                if not(W[2]=='TRAP' and len(W)-3-(t==':VOLU')!=11):
                    idx=[i+3 for i in AP[W[2]]]
                    if idx[-1]>=len(W): print('CHECK continuation',f,no,l.rstrip()); idx=[i for i in idx if i<len(W)]
            elif t==':PLACE_PARAM' and len(W)>4 and W[4].startswith('CIRCLE'):
                idx=[i for i in (7,8) if i<len(W)]
                if len(W)<10: print('CHECK circle',f,no,l.rstrip()); 
                if len(W)<10: idx=[6,7]
            elif t==':REPL' and len(W)>5 and W[3]=='PHI': idx=[i for i in(5,6) if i<len(W)]
            elif t.startswith(':DIV_') and len(W)>5 and W[4]=='PHI':
                idx=[i for i in {':DIV_NDIV':[6],':DIV_WIDTH':[5,6],':DIV_NDIV_WIDTH':[6,7]}[t] if i<len(W)]
        prev=bool(w) and w[-1][2]=='\\'
        for i in reversed(list(idx)):
            a,b,x=w[i]
            if isAngle(x,ang): continue
            y=x+'*deg' if NUM.match(x) or re.match(r'^\$\w+$',x) else '('+x+')*deg'
            if not NUM.match(x): print('EXPR',f,no,x,'->',y)
            l=l[:a]+y+l[b:]; ch+=1
        out.append(l)
    if ch:
        n+=1; print('%4d %s'%(ch,f))
        if not dry:
            k=1
            while os.path.lexists(f+'.old'+(str(k) if k>1 else '')): k+=1
            shutil.copy2(f,f+'.old'+(str(k) if k>1 else ''))
            tmp=f+'.tmpdeg'; shutil.copy2(f,tmp)
            with open(tmp,'w',newline='',errors='surrogateescape') as o: o.write(''.join(out))
            os.replace(tmp,f)
print(n,'files')
