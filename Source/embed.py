from pathlib import Path
import json
text=Path('integrations.ps1').read_text('ascii')
assert '"' not in text and len(text)<28000
Path('builtin.h').write_text('static const W script[]=\n'+''.join('L'+json.dumps(s)+'\n' for s in text.splitlines(keepends=True))+';\n')
