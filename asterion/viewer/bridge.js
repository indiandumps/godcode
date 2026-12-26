'use strict';
// Fixed-width arithmetic mirrors the native implementation. Slots only
// depend on the object's address; order of drawing never affects results.
const {abs,sin,cos,sqrt,log,pow,exp,floor,atan2,round,imul}=Math;
const fmod=(x,y)=>x%y;
function Key(a,b){return {a,b}}
function mix(x){
    x^=x>>>16;x=imul(x,0x7feb352d);x^=x>>>15;x=imul(x,0x846ca68b);return (x^(x>>>16))>>>0;
}
function hashText(s){
    let a=2166136261,b=0x6a09e667;
    for(let i=0;i<s.length;i++){let c=s.charCodeAt(i);a=imul(a^c,16777619);b=imul(b+c,0x9e3779b1)}
    return Key(mix(a),mix(b));
}
function branch(k,i){
    let lo=i>>>0,hi=floor(i/4294967296);
    return Key(mix(k.a^lo^imul(hi,0x9e3779b9)),mix(k.b^hi^imul(lo,0x85ebca6b)));
}
function rand01(k,s){return (mix((k.a+imul(s,0x9e3779b9))^mix(k.b+imul(s,0x85ebca6b)))+0.5)/4294967296}
function title(k){return head[pick(k,91,32)]+mid[pick(k,92,16)]+tail[pick(k,93,16)]}
function label(s){return title(s.key)+' '+(100+pick(s.key,94,900))}
function galaxyAt(seed,cell){return galaxy(hashText('ast1/'+seed+'/'+cell),cell==='0,0,0')}
function nextCell(cell){
    let [x,y,z]=cell.split(',').map(BigInt),n=[x,y,z].reduce((a,v)=>v>a?v:(-v>a?-v:a),0n);
    if(x!==n)x=(y!==-n&&y!==n&&z!==-n&&z!==n)?n:x+1n;
    else if(y!==n){x=-n;y++}else if(z!==n){x=y=-n;z++}else{x=y=z=-n-1n}
    return [x,y,z].join(',');
}
function getStar(g,id){
    let i=Number(id.slice(1));
    if(id[0]==='s'){
        let s=star(g,i);
        return {...s,id,name:label(s),catalog:false,spectral:classes[s.kind]};
    }
    let e=stars[i],p=equatorial(e.ra,e.dec,e.ly),k=hashText('catalog/'+i);
    return {...Star(k,galactic(p),e.mass,i===0?1:stellarPower(e.mass),i===0?5772:0,'MKGFAB'.indexOf(e.type[0]),i===0?8:0,0),
        id,name:e.name,catalog:true,spectral:e.type,eq:p,ly:e.ly};
}
function getBody(s,i,day){
    let p=s.id==='c0'?solarPlanet(i,day):planet(s,i);
    return {...p,index:i,name:s.id==='c0'?solarName[i]:s.name+' '+String.fromCharCode(98+i)};
}
function coords(v){return [v.x,v.y,v.z]}
function snapshot(seed,cell,id,day){
    let g=galaxyAt(seed,cell),s=getStar(g,id),solar=id==='c0';
    let result={version:1,seed,cell,day_from_j2000:day,galaxy:{name:g.home?'Milky Way':title(g.key),offset_ly:coords(g.offset),generated_slots:g.population},
        star:{id,name:s.name,origin:s.catalog?'catalog':'generated',spectral:s.spectral,mass_solar:s.mass,galaxy_local_ly:coords(s.pos)},
        orbit_frame:solar?'heliocentric J2000 ecliptic, JPL approximate':(s.catalog?'no planetary data loaded':'local to host, generated'),planets:[]};
    if(s.catalog)result.star.equatorial_j2000_ly=coords(s.eq);
    else Object.assign(result.star,{luminosity_solar:s.luminosity,temperature_K:s.kelvin,age_Gyr:s.age});
    for(let i=0;i<s.count;i++){
        let p=getBody(s,i,day),o=p.orbit,t=solar?0:day;
        let b={name:p.name,index:i,radius_km:p.radius,mass_earth:p.mass,
            orbit:{a_au:o.a,e:o.e,i_rad:o.inc,node_rad:o.node,argument_rad:o.peri,mean_rad:o.mean+TAU*(t%o.period)/o.period,period_days:o.period,xyz_au:coords(position(o,t))}};
        if(!solar)Object.assign(b,{type:kinds[p.kind],temperature_proxy_K:p.temp,rings:p.ring,water_parameter:p.water,fictional_life_stage:p.life,
            moons:Array.from({length:p.moons},(_,j)=>{let m=moon(p,j);return {index:j,radius_km:m.radius,planet_relative_au:coords(position(m.orbit,day))}})});
        result.planets.push(b);
    }
    return result;
}

