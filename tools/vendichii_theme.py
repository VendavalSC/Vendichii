# Builds Vendichii Dark: Lichii Dark (as of 80b59067d5) recolored, plus vendichii_overrides.qss. Run from the repo root.
import re,subprocess,glob,os
MAP={
 '#f0386b':'#5dbb47','#f45a85':'#74cc5e','#d42c5a':'#4a9e38','#3a1d28':'#13283a',
 '#17181b':'#090c11','#131416':'#06080c','#141518':'#070a0e','#1b1c20':'#0b0f15',
 '#202125':'#0e131b','#232429':'#121923','#2a2c31':'#17202d','#303238':'#1d2837',
 '#34363c':'#1f2a3a','#2a2b30':'#151d29','#212226':'#10161f','#1d1e22':'#0b1018',
 '#ececef':'#e4eaf2','#c4c5ca':'#a9b5c4','#9b9da4':'#7b8899','#6f7178':'#566274',
 '#55575d':'#3b4657','#4a4c53':'#2b3747','#d6d7db':'#c9d2de',
}
def fix(s):
    for a,b in MAP.items(): s=re.sub(re.escape(a),b,s,flags=re.I)
    s=re.sub(r'rgba\(\s*240,\s*56,\s*107,',r'rgba(93, 187, 71,',s)
    return s
def orig(path):
    return subprocess.run(['git','show','80b59067d5:'+path],capture_output=True).stdout.decode('utf-8')
qss='dist/qt_themes/lichii/style.qss'
s=fix(orig(qss)).replace('/* Lichii Dark. Tokens','/* Vendichii Dark (from Lichii Dark). Lichii\'s tokens, remapped below; Vendichii\'s own shapes at the end:\n   Tokens')
s=s.rstrip()+'\n\n'+open(os.path.join(os.path.dirname(__file__),'vendichii_overrides.qss'),encoding='utf-8').read()
open(qss,'w',encoding='utf-8',newline='\n').write(s)
for f in glob.glob('dist/qt_themes/lichii/svg/*.svg'):
    o=orig(f.replace(chr(92),'/'))
    if o: open(f,'w',encoding='utf-8',newline='').write(fix(o))
print('ok')
