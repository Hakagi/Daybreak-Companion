from pathlib import Path
import json,hashlib
def doc(path):
 return Path(path).read_text(encoding='utf-8-sig').replace('\n','\r\n').encode('utf-8-sig')
def array(key,text):
 assert '"' not in text and len(text)<28000
 return 'static const W '+key+'[]=\n'+''.join('L'+json.dumps(s)+'\n' for s in text.splitlines(keepends=True))+';\n'
if __name__=='__main__':
 import ast
 release=Path('release.py').read_text()
 entries=ast.literal_eval(release.split('for n in ')[1].split(':')[0])
 bundle={'Source\\'+n: Path(n).read_bytes() for n in entries}
 for name in ['Readme.txt','Kurzanleitung.txt','LICENSE.txt']:
  p=Path(name) if Path(name).exists() else Path('..')/name
  if p.exists(): bundle[name]=p.read_bytes() if name=='LICENSE.txt' else doc(p)
 hashes='\n'.join("        '%s' = '%s'"%(n,hashlib.sha256(b).hexdigest()) for n,b in sorted(bundle.items()))
 cleanup=Path('maintenance.ps1').read_text('ascii').replace('        # BUNDLE_DIGESTS',hashes)
 Path('builtin.h').write_text(array('script',Path('integrations.ps1').read_text('ascii'))+array('maintenance',cleanup))
