"""Build the single-file, offline viewer with Python 3.9+. No external packages.

The portable subset in universe.cpp has simple records, value constructors,
single declarations and numeric functions. Translate that subset mechanically
so the model and its coefficients have only one source of truth. No eval().
"""
from pathlib import Path
import re
import json

root=Path(__file__).resolve().parent.parent
source=(root/'universe.cpp').read_text()
def array(name, star=False):
    rows=re.search(r'\b'+name+r'\[.*?\]\s*=\s*\{(.*?)\};',source,re.S).group(1).strip()
    rows=rows.replace('{','[').replace('}',']').rstrip(',')
    data=json.loads('['+rows+']')
    if star:
        data=[dict(zip(('name','ra','dec','ly','type','mass'),row)) for row in data]
    return 'const '+name+'='+json.dumps(data,ensure_ascii=True,separators=(',',':'))+';\n'

def convert():
    js='// Generated from universe.cpp by tools/build_viewer.py\n'
    for name in ('stars','elements','solarRadius','solarMass','solarName','solarKind','kinds','morph','classes','biomes','head','mid','tail'):
        js+=array(name,name=='stars')
    body=source.split('// PORT-BEGIN\n')[1].split('// PORT-END')[0]
    types=['double','int','bool','Key']
    for name,fields in re.findall(r'struct (\w+) \{(.*?)\};',body):
        types.append(name)
        params=','.join(e.split()[-1] for e in fields.split(';') if e.strip())
        js+=f'function {name}({params}){{return {{{params}}};}}\n'
    body=re.sub(r'struct \w+ \{.*?\};','',body)
    def decl(m):
        args=','.join(arg.strip().split()[-1] for arg in m[2].split(',') if arg.strip())
        return 'function '+m[1]+'('+args+'){'
    pattern=r'^(?:'+'|'.join(types)+r') (\w+)\(([^)]*)\)\{'
    body=re.sub(pattern,decl,body,flags=re.M)
    body=re.sub(r'\b(?:'+'|'.join(types[3:])+r')\{[^{}]*\}',lambda m:m[0].replace('{','(').replace('}',')'),body)
    body=body.replace('constexpr double ','const ').replace('auto ','let ').replace('for(int ','for(let ').replace('int(floor','Math.trunc(floor')
    return js+body

def read(name):
    return (root/'viewer'/name).read_text()
out=read('layout.html').replace('/*STYLE*/',read('style.css'))
script=read('bridge.js')+'\n'+convert()+'\n'+read('render.js')+'\n'+read('ui.js')
out=out.replace('/*SCRIPT*/',script)
(root/'Asterion-Explorer.html').write_text(out)
print('Built offline viewer:',len(out.encode()),'bytes')
