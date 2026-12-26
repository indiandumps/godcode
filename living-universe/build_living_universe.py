from pathlib import Path
import json,re
here=Path(__file__).resolve().parent
candidates=[here.parent/'asterion',Path.home()/'workspace/asterion',here/'asterion']
asterion=next((p for p in candidates if (p/'universe.cpp').exists()),None)
if asterion is None: raise SystemExit('asterion/universe.cpp not found')
source=(asterion/'universe.cpp').read_text()
block=source.split('const Entry stars[] = {',1)[1].split('};',1)[0]
rows=[]
for name,ra,dec,ly,typ,mass in re.findall(r'\{"((?:[^"\\]|\\.)*)",\s*([-\d.]+),\s*([-\d.]+),\s*([-\d.]+),\s*"([^"]+)",\s*([-\d.]+)\}',block):
    rows.append({'name':name,'ra':float(ra),'dec':float(dec),'ly':float(ly),'type':typ,'mass':float(mass)})
assert len(rows)==77 and rows[1]['name']=='Proxima Centauri' and rows[1]['ly']==4.2465
template=(here/'living-universe-template.html').read_text()
html=template.replace('__CATALOG_JSON__',json.dumps(rows,separators=(',',':')))
assert '__CATALOG_JSON__' not in html
(here/'index.html').write_text(html)
your_files=Path.home()/'workspace/your_files'
if your_files.exists(): (your_files/'GODCODE-ASTERION-Living-Universe.html').write_text(html)
print(f'Built {here/"index.html"} ({len(html.encode())} bytes) with {len(rows)} catalog entries')
