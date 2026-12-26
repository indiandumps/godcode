"""Regression checks for the executable, shared C API and viewer math.
Run with make test. Requires Python 3.9+, Node.js 18+ and a C++17 compiler.
"""
import ctypes as C
from pathlib import Path
import subprocess as sp
from math import isclose
import json
import tempfile
import signal

root=Path(__file__).resolve().parent.parent
exe=root/'universe'
def run(*args, bad=False):
    ret=sp.run([exe,*map(str,args)],capture_output=True,text=True,timeout=30)
    if bad:
        assert ret.returncode!=0 and ret.stderr and not ret.stdout, (args,ret)
    else:
        assert ret.returncode==0, (args,ret.stderr)
    return ret.stdout

def rows(*args):
    return [json.loads(line) for line in run(*args).splitlines()]

def near(a,b):
    if isinstance(a,list):
        assert len(a)==len(b)
        for left,right in zip(a,b):near(left,right)
    elif isinstance(a,(int,float)):
        assert isclose(a,b,rel_tol=1e-10,abs_tol=1e-10),(a,b)
    else:
        assert a==b,(a,b)

def fields(a,b,keys):
    for key in keys.split():near(a[key],b[key])

catalog=rows('catalog')
assert len(catalog)==77 and catalog[1]['name']=='Proxima Centauri'
near(catalog[1]['distance_ly'],4.2465)
for i,e in enumerate(catalog):
    assert e['id']=='c'+str(i)
    near(sum(x*x for x in e['equatorial_j2000_ly']),e['distance_ly']**2)
    assert rows('system','--star',e['id'])[0]['star']['reference']==e

for args in [('solar','--days','18627.5'),('system','--star','c77'),('system','--cell','1,2,3','--star','c0'),
             ('survey','--count','0'),('surface','--star','c0'),('solar','--days','nan'),
             ('system','--cell','1,,1'),('system','--cell','1,2,3,4'),('stream','--delay','-1'),
             ('system','--star','s180000000000'),('surface','--lat','91')]:
    run(*args,bad=True)
with tempfile.TemporaryDirectory() as tmp:
    name=Path(tmp)/'trip.state'
    args=['stream','--seed','931','--first','52','--count','4','--delay',0,'--days',1.5]
    uninterrupted=run(*args,'--steps',300)
    part1=run(*args,'--steps',49,'--save',name)
    run(*args,'--steps',1,'--save',name,bad=True)
    part2=run('stream','--steps',251,'--resume',name,'--delay',0)
    assert part1+part2==uninterrupted
    assert len(set(x['galaxy']['cell'] for x in map(json.loads,uninterrupted.splitlines())))==300
    detail=rows(*args,'--steps',2,'--format','systems','--rocks',3)
    assert len(detail)==8
    for i,r in enumerate(detail):
        assert r['star']['id']=='s'+str(52+i%4)
        assert r['galaxy']['cell']==('0,0,0' if i<4 else '-1,-1,-1')
        if r['planets']: assert len(r['debris_sample'])==3
    p=sp.Popen([exe,'stream','--delay','80','--count','1'],stdout=sp.PIPE,text=True)
    try:
        assert json.loads(p.stdout.readline())['galaxy']['cell']=='0,0,0'
        p.send_signal(signal.SIGINT)
        assert p.wait(timeout=3)==0
    finally:
        if p.poll() is None:p.kill()
print('PASS | J2000 catalog, error handling, Ctrl+C, full stream and checkpoint/resume')

lib=C.CDLL(str(root/'libasterion.so'))
P=C.c_void_p
T=C.c_char_p
F=C.c_double
I=C.c_int
N=C.c_size_t
def proto(func,ret,*args):
    func.argtypes=args
    func.restype=ret
proto(lib.ast_open,P,T,T,T)
proto(lib.ast_count,I,P)
proto(lib.ast_close,None,P)
proto(lib.ast_json,N,P,F,P,N)
proto(lib.ast_position,I,P,I,I,F,C.POINTER(F))
proto(lib.ast_surface,I,P,I,F,F,C.POINTER(F))
assert not lib.ast_open(b'2',b'bad',b's0')
vec=(F*3)()
assert not lib.ast_position(None,1,-1,0,vec)
for star_id in ['s88','c0','c1','s4294967339']:
    s=lib.ast_open(b'42',b'0,0,0',star_id.encode())
    ref=rows('system','--star',star_id,'--days',31.25)[0]
    assert s and lib.ast_count(s)==len(ref['planets'])
    n=lib.ast_json(s,31.25,None,0)
    buf=C.create_string_buffer(n)
    assert lib.ast_json(s,31.25,buf,2)==n and not buf.value
    assert lib.ast_json(s,31.25,buf,n)==n and json.loads(buf.value)==ref
    for j,p in enumerate(ref['planets']):
        assert lib.ast_position(s,j,-1,31.25,vec)
        near(list(vec),p['orbit']['xyz_au'])
        for m in p.get('moons',[]):
            assert lib.ast_position(s,j,m['index'],31.25,vec)
            near(list(vec),m['planet_relative']['xyz_au'])
    assert not lib.ast_position(s,100,-1,0,vec)
    assert not lib.ast_position(s,1,-2,0,vec)
    if star_id=='s88':
        assert lib.ast_surface(s,3,20,-80,vec)>=0
        terrain=rows('surface','--star','s88','--planet',3,'--lat',20,'--lon',-80)[0]
        near(list(vec),[terrain[k] for k in ('relative_height','temperature_proxy_K','moisture')])
    if star_id=='c0':
        assert not lib.ast_position(s,2,-1,1e5,vec)
        assert lib.ast_surface(s,2,0,0,vec)==-1
    lib.ast_close(s)
print('PASS | C API snapshots, positions, moons, terrain and invalid inputs')

# Evaluate only the portable numerical kernel in Node. No browser required.
cases=[['42','0,0,0','s88',-351.25],['-333','-7,11,-45','s4294967694',.0001],
       ['144','9'*100+',0,-1','s19',-153.75],['42','0,0,0','c1',0],
       ['42','0,0,0','c0',0],['42','0,0,0','c0',-73048.5],['42','0,0,0','c0',18627.49]]
for i in range(40):
    cases.append([str(i*29),f'{i},-{i+2},31','s'+str(i*76543),i*1.5])
html=(root/'Asterion-Explorer.html').read_text()
script=html.split('<script>')[1].split('</script>')[0]
sp.run(['node','--check'],input=script,text=True,check=True)
kernel=script.split('// Canvas renderer.')[0]
js=kernel+'\nconst cases='+json.dumps(cases)+r""";
const systems=cases.map(args=>snapshot(...args));
const keys=[]; let current="0,0,0";
for(let i=0;i<300;i++){keys.push(current);current=nextCell(current)}
const samples=[];
for(let j=0;j<9;j++){
  const body=planet(star(galaxyAt('42','0,0,0'),88),j);
  const a=terrain(body,equatorial(j*10-40,j*7-15,1));
  samples.push([biomes[a.biome],a.height,a.temp,a.wet]);
}
console.log(JSON.stringify({systems,keys,samples}));
"""
out=json.loads(sp.run(['node'],input=js,capture_output=True,text=True,check=True).stdout)
assert out['keys']==[json.loads(x)['galaxy']['cell'] for x in uninterrupted.splitlines()]
for args,b in zip(cases,out['systems']):
    seed,cell,idx,t=args
    a=rows('system','--seed',seed,'--cell',cell,'--star',idx,'--days',t)[0]
    fields(a['galaxy'],b['galaxy'],'name offset_ly generated_slots')
    fields(a['star'],b['star'],'id name origin spectral mass_solar galaxy_local_ly')
    assert len(a['planets'])==len(b['planets'])
    for p,q in zip(a['planets'],b['planets']):
        fields(p,q,'name index radius_km mass_earth')
        fields(p['orbit'],q['orbit'],'a_au e i_rad node_rad argument_rad mean_rad period_days xyz_au')
        if idx.startswith('s'):
            fields(p,q,'type temperature_proxy_K rings water_parameter fictional_life_stage')
            assert len(p['moons'])==len(q['moons'])
            for m,n in zip(p['moons'],q['moons']):
                near(m['planet_relative']['xyz_au'],n['planet_relative_au'])
for j,values in enumerate(out['samples']):
    a=rows('surface','--star','s88','--planet',j,'--lon',j*10-40,'--lat',j*7-15)[0]
    near([a[k] for k in ('biome','relative_height','temperature_proxy_K','moisture')],values)
print('PASS | native + viewer parity for',len(cases),'system snapshots, 9 surface samples and 300 cells')


def project(src,success=True):
    result=sp.run([exe,'project'],input=src,text=True,capture_output=True)
    assert (result.returncode==0)==success
    return [json.loads(row) for row in result.stdout.splitlines()]
for i,row in zip((1,3,20),project((root/'examples/catalog.txt').read_text())):
    near(row['equatorial_j2000_ly'],catalog[i]['equatorial_j2000_ly'])
for i,row in enumerate(project('a 0 0 1\nb 90 0 1\nc 0 90 1')):
    near(row['equatorial_j2000_ly'],[1. if j==i else 0. for j in range(3)])
project('id 0 91 1',False)
project('id 360 0 1',False)
project('id 0 0 -1',False)
print('PASS | streamed catalog conversion and reference axes')
