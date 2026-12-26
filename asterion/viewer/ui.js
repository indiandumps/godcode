// Session state. A bookmark is an address + epoch, never a saved mesh.
let seed='42',cell='0,0,0',id='s88',mode=0,planetNo=3,day=0,rate=1;
let G=galaxyAt(seed,cell),S=getStar(G,id),bodies=[],cursor=cell,total=0n,running=true;
let pins=[],toastTimer,frame=0;
function mapView(){return mode===0||mode===3}
const modal=$('modal'),ui=$('content');
const nf=new Intl.NumberFormat('en-US',{maximumFractionDigits:1});
const fmt=x=>nf.format(x);
const icon=n=>'<svg><use href="#i-'+n+'"/></svg>';
function notify(s){
    $('toast').textContent=s;$('toast').classList.add('show');clearTimeout(toastTimer);
    toastTimer=setTimeout(()=>$('toast').classList.remove('show'),2700);
}
function text(id,s){$(id).textContent=s}
function shortName(p){return S.catalog?(p.index===2?'Earth–Moon':p.name):'Planet '+String.fromCharCode(98+p.index)}
function showDate(t){return new Date(946728000000+t*86400000).toISOString().slice(0,10)}
function timeLabel(){
    if(mapView())return 'Time';
    return (S.catalog?showDate(day):'Day '+fmt(day))+(rate===0?'  Ⅱ':'');
}
function openModal(name,body){
    text('dialogTitle',name);ui.innerHTML=body;
    if(!modal.open)modal.showModal();modal.scrollTop=0;
}
function clearView(){
    yaw=mode===0?.96:.15;tilt=mode===0?.71:.84;zoom=1;rotateWorld=.12;dirty=true;
    dimensions();
}
function changeMode(m,keep=false){
    if(m===3&&!S.catalog){jump(seed,'0,0,0','c1',3);return}
    if((m===1||m===2) && !S.count){showNavigator(true);return}
    mode=m;
    if(!keep)clearView();
    update();paint();
}
function choosePlanet(){
    let i=bodies.findIndex(p=>p.life===2);
    if(i<0)i=bodies.findIndex(p=>p.kind===2);
    return Math.max(0,i);
}
function jump(newSeed,newCell,newId,newMode=0,index=-1,epoch=day){
    const g=galaxyAt(newSeed,newCell);
    if(!/^[sc]\d+$/.test(newId))throw Error('Use s followed by a star number, or c followed by a catalog number.');
    const i=Number(newId.slice(1));
    if(newId[0]==='c'&&(!g.home||i>=stars.length))throw Error('Choose a catalog entry in cell 0,0,0.');
    if(newId[0]==='s'&&i>=g.population)throw Error('Use a star number below '+fmt(g.population)+'.');
    if(newId[0]==='c'&&i===0&&(epoch< -73048.5||epoch>=18627.5)){
        epoch=0;notify('Solar date reset to J2000. This model covers 1800–2050.');
    }
    let changed=cell!==newCell||seed!==newSeed;
    seed=newSeed;cell=newCell;G=g;id=newId[0]+i;S=getStar(g,id);day=epoch;
    if(changed){cursor=cell;total=0n;makeSky();dirty=true}
    bodies=Array.from({length:S.count},(_,j)=>getBody(S,j,day));
    planetNo=index>=0&&index<bodies.length?index:choosePlanet();
    if(newMode===3&&!S.catalog)newMode=0;
    let keep=(newMode===0||newMode===3)&&mode===newMode&&!changed;
    if(modal.open)modal.close();
    changeMode(S.count||newMode===3?newMode:0,keep);
    if(!S.count&&newMode!==0&&newMode!==3)notify(S.catalog?'Catalog position only. No planets loaded.':'This stellar remnant has no modeled planets.');
}
function locationKey(){return [seed,cell,id,mode,planetNo].join('/')}
function readPins(){
    try{let data=JSON.parse(localStorage.getItem('asterion.1')||'[]');
        if(Array.isArray(data))pins=data.filter(p=>p&&typeof p.key==='string'&&typeof p.name==='string'&&Number.isFinite(p.day)).slice(0,100)
    }catch(e){}
}
function writePins(){
    try{localStorage.setItem('asterion.1',JSON.stringify(pins));return true}catch(e){return false}
}
function refreshPin(){
    $('bookmark').classList.toggle('selected',pins.some(p=>p.key===locationKey()));
    $('bookmark').setAttribute('aria-pressed',String($('bookmark').classList.contains('selected')));
}
function togglePin(){
    let key=locationKey(),i=pins.findIndex(p=>p.key===key);
    if(i>=0)pins.splice(i,1);
    else{pins.unshift({key,day,name:mapView()?S.name:bodies[planetNo].name});pins=pins.slice(0,100)}
    let ok=writePins();
    notify((i>=0?'Bookmark removed':'Saved in Navigate')+(ok?'':' · This session only'));refreshPin()
}
function update(){
    let p=bodies[planetNo],solar=id==='c0';
    ['galBtn','sysBtn','worldBtn','nearBtn'].forEach((el,i)=>{
        $(el).classList.toggle('active',mode===i);
        $(el).setAttribute('aria-pressed',String(mode===i));
        $(el).disabled=(i===1||i===2)&&!S.count;
    });
    $('solar').style.display=solar&&!mapView()?'none':'';
    let gl=G.home?'Milky Way':title(G.key);
    if(mode!==3){
    text('breadcrumb',mode===0?'Cell   '+cell.split(',').join('  /  '):(mode===1?gl+'   /   '+id:gl+'   /   '+S.name));
    text('name',mapView()?gl:mode===1?(solar?'Solar System':S.name):p.name);
    text('description',mapView()?morph[G.type]+'  ·  '+fmt(G.radius)+' ly radius scale':
        mode===1?(solar?'JPL model':'Generated system')+'  ·  '+(linear?'Linear':'Log')+' distance scale':
        (solar?'Illustrated surface':'Generated surface')+'  ·  '+fmt(p.radius*2)+' km diameter');
    }else{
        text('breadcrumb','Milky Way   /   J2000');
        text('name','Nearby stars');
        text('description','Sun + 76 catalog stars  ·  5 ly rings');
    }
    text('tag',S.catalog?(solar&&!mapView()?'JPL model':'Catalog'):'Generated');
    $('tag').classList.toggle('known',S.catalog);
    text('subject',mapView()?S.name:(mode===2?'Planet details':p.name));
    text('subtitle',mapView()?(S.kind<6?S.spectral+' star':S.spectral)+'  ·  '+id:
       (solar?['Rocky','Cloud-covered','Earth–Moon orbit','Rocky','Gas giant','Gas giant','Ice giant','Ice giant'][p.index]:kinds[p.kind])+'  ·  '+(p.index+1)+' of '+bodies.length);
    let facts=[];
    if(mapView()){
        facts=S.catalog?[['Distance',S.ly+' ly'],['Mass',fmt(S.mass)+' M☉'],['Epoch','J2000'],['Planets',solar?'8 modeled':'No data loaded']]:
            [['Planets',S.count],['Mass',S.mass.toFixed(2)+' M☉'],['Temperature',S.kind===8?'—':fmt(round(S.kelvin))+' K'],['From core',fmt(round(norm(S.pos)))+' ly'],['Age',S.age.toFixed(2)+' Gyr']];
    }else{
        facts=[['Radius',fmt(round(p.radius))+' km'],['Orbit',p.orbit.a.toFixed(3)+' AU'],['Year',fmt(p.orbit.period)+' d']];
        if(!solar)facts.push(['Moons',p.moons],['Life model',['None','Microbial','Complex'][p.life]]);
        else facts.push(['Mass',fmt(p.mass)+' M⊕'],['Reference','Sun']);
        if(mode===2 && !solar)facts=[['Moons',p.moons],['Heat proxy',round(p.temp)+' K'],['Life model',['None','Microbial','Complex'][p.life]],['Radius',fmt(round(p.radius))+' km'],['Mass',p.mass.toFixed(2)+' M⊕']];
    }
    $('facts').innerHTML=facts.map(([k,v])=>'<div class="stat">'+k+'<b>'+v+'</b></div>').join('');
    $('enter').querySelector('span').textContent=mapView()?(S.count?'Explore system':(S.catalog?'View coordinates':'Find another star')):mode===1?'View planet':'Back to system';
    text('hint',mapView()?'Drag to rotate   ·   Select a star':mode===1?'Drag to rotate   ·   Select a planet':solar?'Illustrative texture   ·   Drag to spin':'Drag to spin   ·   Tap to sample terrain');
    $('objects').replaceChildren();
    if(!mapView()){
        bodies.forEach((p,i)=>{
            let b=document.createElement('button');b.className=i===planetNo?'active':'';
            b.innerHTML='<i style="background:'+(S.catalog?solColors[i]:planetColors[p.kind])+'"></i>'+(S.catalog?shortName(p):String.fromCharCode(98+i));
            b.setAttribute('aria-label',p.name);b.title=p.name;b.onclick=()=>selectPlanet(i);$('objects').append(b)
        });
        let b=$('objects').children[planetNo];$('objects').scrollLeft=b.offsetLeft-$('objects').offsetWidth/2+b.offsetWidth/2;
    }
    text('rate',timeLabel());refreshPin();portrait();updateCount()
}
function selectPlanet(i){planetNo=i;rotateWorld=.12;dirty=true;update();paint()}
function stepGalaxy(){
    let cell2=nextCell(cell);
    jump(seed,cell2,'s0',0);
}
function coordinates(){
    const e=stars[Number(S.id.slice(1))];
    openModal(e.name,'<p>Rounded catalog coordinates in the Sun-centered equatorial frame at J2000. The model keeps this position fixed.</p>'+
    [['Right ascension',e.ra+'°'],['Declination',e.dec+'°'],['Distance',e.ly+' ly'],...coords(S.eq).map((x,i)=>['XYZ'[i],x.toFixed(6)+' ly'])].map(([a,b])=>'<div class="stat">'+a+'<b>'+b+'</b></div>').join('')+
    '<p>No planet data is loaded for this star.</p><button id="catReturn" class="primary">More nearby stars</button>');
    $('catReturn').onclick=()=>showNavigator(true)
}
function parseNumber(s){
    if(!/^[+-]?\d+$/.test(s.trim()))throw Error('Use signed whole numbers for seed and cell coordinates.');
    return BigInt(s.trim()).toString()
}
function userJump(s,c,v,m=0,n=-1,d=day){
    let arr=c.split(',').map(parseNumber);
    if(arr.length!==3)throw Error('Enter three cell coordinates, separated by commas.');
    jump(parseNumber(s),arr.join(','),v.trim().toLowerCase(),m,n,d)
}
function showNavigator(focus=false){
    openModal('Navigate','<form id="loc"><label>Galaxy cell · x, y, z<input id="newCell" autocomplete="off" required></label><div class="pair"><label>Universe seed<input id="newSeed" required></label><label>Star address<input id="newId" required autocapitalize="off"></label></div><div class="error" id="err"></div><button class="primary">Go to star '+icon('jump')+'</button></form>'+
    '<div class="shortcuts"><button id="rand">Random star</button><button id="newG">Next galaxy</button><button id="solNav">Solar System</button></div>'+
    '<h3>Nearby catalog</h3><label><select aria-label="Nearby star" id="catList"><option value="">Choose a star in the Milky Way</option></select></label>'+
    '<h3>Bookmarks</h3><div id="saved"></div><p>Use s0, s1 and up for generated stars. The Sun is c0 in cell 0,0,0. Bookmarks use this browser’s local storage.</p>');
    $('newCell').value=cell;$('newSeed').value=seed;$('newId').value=id;
    $('loc').onsubmit=e=>{e.preventDefault();try{userJump($('newSeed').value,$('newCell').value,$('newId').value)}catch(ex){text('err',ex.message)}};
    $('rand').onclick=()=>jump(seed,cell,'s'+floor(Math.random()*G.population),0);
    $('newG').onclick=stepGalaxy;$('solNav').onclick=toSolar;
    stars.forEach((e,i)=>$('catList').add(new Option('c'+i+'  ·  '+e.name+'  ·  '+e.ly+' ly','c'+i)));
    $('catList').onchange=()=>{if($('catList').value)jump(seed,'0,0,0',$('catList').value,$('catList').value==='c0'?1:3)};
    if(!pins.length)text('saved','Use the bookmark icon on a star or planet to save it.');
    pins.forEach((pin,i)=>{
        let row=document.createElement('div');row.className='book';
        let b=document.createElement('button');b.textContent=pin.name+' · '+pin.key.split('/')[1];
        b.onclick=()=>{let [s,c,v,m,n]=pin.key.split('/');try{userJump(s,c,v,[0,1,2,3][Number(m)]||0,Number(n),pin.day)}catch(e){text('err','Invalid bookmark')}};
        let del=document.createElement('button');del.className='icon';del.innerHTML=icon('close');del.title='Remove';del.setAttribute('aria-label','Remove bookmark');
        del.onclick=()=>{pins.splice(i,1);writePins();refreshPin();showNavigator()};
        row.append(b,del);$('saved').append(row)
    });
    if(focus)$('catList').focus()
}
function showTime(){
    openModal('Simulation time','<form id="timeform"><label>Days from J2000 · Julian date 2451545.0<input id="dayInput" type="number" step="any" required></label>'+
        '<label>Days per second<select id="speed">'+[0,.05,.25,1,5,30,100,365].map(x=>'<option value="'+x+'">'+(x===0?'Paused':x+' days / s')+'</option>').join('')+'</select></label>'+
        '<label>Orbit display<select id="scale"><option value="log">Logarithmic · separate inner orbits</option><option value="lin">Linear distances · enlarged icons</option></select></label>'+
        '<div class="error" id="err"></div><button class="primary">Apply</button></form><div class="shortcuts"><button id="epoch">J2000</button><button id="today">Today</button></div><p>Time advances in the system and planet views. Motion uses Kepler orbits. The Solar System model covers 1800–2050 and uses the Earth–Moon barycenter. Today uses your device clock as an approximation to TDB.</p>');
    $('dayInput').value=Number(day.toFixed(6));$('speed').value=rate;$('scale').value=linear?'lin':'log';
    $('epoch').onclick=()=>$('dayInput').value=0;
    $('today').onclick=()=>$('dayInput').value=((Date.now()-946728000000)/86400000).toFixed(6);
    $('timeform').onsubmit=e=>{
        e.preventDefault();let t=Number($('dayInput').value);
        if(!Number.isFinite(t)||abs(t)>1e12){text('err','Enter a time within one trillion days of J2000.');return}
        if(id==='c0'&&(t< -73048.5||t>=18627.5)){text('err','Use days from −73048.5 up to 18627.5, exclusive.');return}
        day=t;rate=Number($('speed').value);linear=$('scale').value==='lin';modal.close();
        if(S.id==='c0')bodies=bodies.map((_,i)=>getBody(S,i,day));
        update();paint();if(mapView())notify('Time settings applied to orbital views.')
    }
}
function showHelp(){
    openModal('About Asterion','<p>Select a star, open its system and pick a planet. Drag the map to rotate. Pinch or use the + and − buttons to zoom. Tap a generated globe to sample its terrain.</p>'+
        '<h3>What is real?</h3><p>Gold marks a reference. Nearby shows the Sun and 76 stars using rounded J2000 data. The lines project each star onto the equatorial plane. Use Navigate for closely spaced stars. Solar positions come from JPL’s 1800–2050 approximation. The Earth marker represents the Earth–Moon barycenter. All globe textures are illustrations.</p>'+
        '<p>Mint marks generated objects. Galaxy shapes, fictional stars, orbits, climates and life are simulations. Orbits are shown with enlarged bodies. Choose linear distances in Time for an uncompressed view.</p>'+
        '<h3>Continuous generation</h3><p>The background survey builds systems in outward shells while this page is visible. Pause it at bottom left. Each galaxy shows a finite sample. Navigate to any address to regenerate a star directly. Export a system with the download icon.</p>'+
        '<p><a href="https://ssd.jpl.nasa.gov/planets/approx_pos.html" target="_blank" rel="noopener">JPL orbital model</a> · <a href="https://en.wikipedia.org/wiki/List_of_nearest_stars" target="_blank" rel="noopener">Stellar data</a></p>')
}
function toSolar(){jump(seed,'0,0,0','c0',1,2)}
function exportJSON(){
    let obj=snapshot(seed,cell,id,day);
    obj.selected_planet=mapView()?null:planetNo;
    let link=document.createElement('a');
    link.href=URL.createObjectURL(new Blob([JSON.stringify(obj,null,2)],{type:'application/json'}));
    link.download='Asterion-'+id+'.json';document.body.append(link);link.click();link.remove();
    setTimeout(()=>URL.revokeObjectURL(link.href),10000)
}
function updateCount(){
    text('systems',total.toLocaleString('en-US')+' systems');
    text('status',running?'Generating':'Paused');$('status').classList.toggle('idle',!running)
}
function surveyStep(){
    if(!running||document.hidden)return;
    let g=galaxyAt(seed,cursor),n=small?12:32,worlds=0,moons=0;
    for(let i=0;i<n;i++){
        let s=star(g,i);
        for(let j=0;j<s.count;j++){
            let p=planet(s,j);worlds++;moons+=p.moons;
        }
    }
    $('systems').title='Last cell '+cursor+' · '+worlds+' planets · '+moons+' moons';
    cursor=nextCell(cursor);total+=BigInt(n);updateCount()
}
function toggle(){
    running=!running;$('toggle').innerHTML=icon(running?'pause':'play');
    $('toggle').setAttribute('aria-label',(running?'Pause':'Resume')+' generation');
    $('toggle').title=$('toggle').getAttribute('aria-label');updateCount()
}
$('toggle').onclick=toggle;$('close').onclick=()=>modal.close();
$('nearBtn').onclick=()=>jump(seed,'0,0,0',S.catalog?id:'c1',3);
$('galBtn').onclick=()=>changeMode(0);$('sysBtn').onclick=()=>changeMode(1);$('worldBtn').onclick=()=>changeMode(2);
$('home').onclick=()=>{jump('42','0,0,0','s88',0,3,0);clearView();paint()};
$('solar').onclick=toSolar;$('help').onclick=showHelp;$('clock').onclick=showTime;
$('bookmark').onclick=togglePin;$('navigate').onclick=()=>showNavigator();
$('next').onclick=stepGalaxy;$('export').onclick=exportJSON;
$('enter').onclick=()=>{
    if(mapView()&&!S.count){if(S.catalog)coordinates();else jump(seed,cell,'s'+((Number(id.slice(1))+1)%G.population));return}
    changeMode(mode===1?2:1)
};
$('reset').onclick=()=>{clearView();paint()};
function scaleZoom(f){zoom=upper(.5,lower(4.5,zoom*f));requestPaint()}
$('in').onclick=()=>scaleZoom(1.25);$('out').onclick=()=>scaleZoom(.8);
function requestPaint(){
    if(!frame)frame=requestAnimationFrame(()=>{frame=0;paint()})
}

function selectPoint(x,y){
    if(mode===2){
        if(S.catalog){notify('Illustrated surface. No geographic data loaded.');return}
        let p=bodies[planetNo],r=R*zoom*(p.ring?.69:1),dx=(x-CX)/r,dy=(y-CY)/r;
        let u=dx*cos(.31)-dy*sin(.31),v=-(dx*sin(.31)+dy*cos(.31)),z=1-u*u-v*v;
        if(z<0)return;
        let a=atan2(u,sqrt(z))+rotateWorld,h=sqrt(upper(0,1-v*v));
        let t=terrain(p,V3(h*sin(a),h*cos(a),v));
        let lon=atan2(cos(a),sin(a))/RAD;
        notify(biomes[t.biome]+' · '+round(t.temp)+' K model · '+(Math.asin(v)/RAD).toFixed(1)+'°, '+lon.toFixed(1)+'°');return
    }
    let best=small?24:17,target;
    for(let m of markers){
        let d=Math.hypot(m.x-x,m.y-y),b=m.box;
        if(b&&x>=b.x&&x<=b.x+b.w&&y>=b.y&&y<=b.y+b.h)d=0;
        if(d<best){best=d;target=m}
    }
    if(target){
        if(mapView()){
            if(target.id===id)$('enter').click();
            else jump(seed,cell,target.id,mode)
        }else if(planetNo===target.index)changeMode(2);else selectPlanet(target.index);
        return
    }
    if(mode!==0)return;
    for(let p of galPoints){
        let d=Math.hypot(CX+R*zoom*p.x-x,CY+R*zoom*p.y-y);
        if(d<best){target=p;best=d}
    }
    if(target)jump(seed,cell,'s'+target.i,0)
}
let fingers=new Map(),drag=false,pinch=0;
function separation(){
    let [a,b]=fingers.values();return Math.hypot(a.x-b.x,a.y-b.y)
}
canvas.onpointerdown=e=>{
    canvas.setPointerCapture(e.pointerId);
    if(!fingers.size)drag=false;
    fingers.set(e.pointerId,{x:e.clientX,y:e.clientY,sx:e.clientX,sy:e.clientY});
    if(fingers.size===2){drag=true;pinch=separation()}
};
canvas.onpointermove=e=>{
    let f=fingers.get(e.pointerId);if(!f)return;
    let dx=e.clientX-f.x,dy=e.clientY-f.y;
    f.x=e.clientX;f.y=e.clientY;
    if(Math.hypot(f.x-f.sx,f.y-f.sy)>4)drag=true;
    if(fingers.size>1){let next=separation();if(next&&pinch)scaleZoom(next/pinch);pinch=next;return}
    if(!drag)return;
    fast=true;
    if(mode===2)rotateWorld-=dx*.009;
    else{yaw+=dx*.006;tilt=upper(-1.45,lower(1.45,tilt+dy*.006))}
    dirty=true;requestPaint()
};
function endTouch(e){
    const known=fingers.delete(e.pointerId);
    if(fingers.size||!known)return;
    if(!drag&&e.type==='pointerup')selectPoint(e.clientX,e.clientY);
    if(fast){fast=false;dirty=true;requestPaint()}
}
canvas.onpointerup=endTouch;canvas.onpointercancel=endTouch;canvas.onlostpointercapture=endTouch;
canvas.onwheel=e=>{e.preventDefault();scaleZoom(exp(-.001*e.deltaY))};
addEventListener('keydown',e=>{
    if(modal.open||e.altKey||e.ctrlKey||e.metaKey)return;
    if(e.key==='n')showNavigator();else if(e.key==='g')stepGalaxy();
    else if(e.key==='+'||e.key==='=')scaleZoom(1.2);
    else if(e.key==='-')scaleZoom(1/1.2);
    else if(e.key==='Escape'&&mode)changeMode(mode===3?0:mode-1)
});
let resizeTimer;addEventListener('resize',()=>{clearTimeout(resizeTimer);resizeTimer=setTimeout(()=>{layout();paint()},100)});
let lastTime=performance.now(),lastLabel=0;
function animate(t){
    let elapsed=lower(.16,(t-lastTime)*.001);
    if(elapsed>.028){
        lastTime=t;
        if(!mapView()&&rate&&!modal.open&&!document.hidden){
            day+=rate*elapsed;
            if((id==='c0'&&day>=18627.5)||day>=1e12){
                day=id==='c0'?18627.499999:1e12;rate=0;notify('Time paused at the model limit.')
            }
            if(mode===1)paint();
            if(t-lastLabel>200){text('rate',timeLabel());lastLabel=t}
        }
    }
    requestAnimationFrame(animate)
}
readPins();layout();jump(seed,cell,id,0,planetNo,0);surveyStep();
setInterval(surveyStep,400);requestAnimationFrame(animate);

