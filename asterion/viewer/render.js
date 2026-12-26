// Canvas renderer. Only a finite sample of addressed stars is rasterized.
// High quality is restored after interaction. Physical coordinates stay in
// the engine; the system view uses a logarithmic display scale by default.
const $=id=>document.getElementById(id), canvas=$('space'),ctx=canvas.getContext('2d',{alpha:false});
const planetColors=['#bba99c','#ff7046','#5dacf1','#cc794c','#98d1eb','#e7aa78','#76c6d1'];
const solColors=['#afaaa1','#e8b47a','#5cb8ef','#e28b61','#edbb8a','#f7d493','#a4e8e9','#7197f2'];
const stellarColors=['#ff8961','#ffb267','#ffe1a3','#fff2dd','#c2e0ff','#86b4ff','#d5ebff','#96eaff','#f4be8b'];
let W,H,DPR,small,compact,CX,CY,R,sky,galImage,galPoints=[],markers=[],worldTexture=null,worldKey='',worldSmall=null;
let yaw=0.96,tilt=.71,zoom=1,rotateWorld=0,fast=false,dirty=true,linear=false;
function layer(w,h=w){
    const cv=document.createElement('canvas');
    cv.width=Math.max(1,round(w));cv.height=Math.max(1,round(h));
    return cv;
}
function circle(c,x,y,r,color){
    c.beginPath();c.arc(x,y,r,0,TAU);
    if(color){c.fillStyle=color;c.fill()}
}
function glow(c,x,y,r,col,power=1){
    if(r<=0)return;
    let f=c.createRadialGradient(x,y,0,x,y,r);
    f.addColorStop(0,col+'ff');f.addColorStop(.16,col+'8a');f.addColorStop(.5,col+'24');f.addColorStop(1,col+'00');
    c.save();c.globalAlpha*=power;c.fillStyle=f;c.fillRect(x-r,y-r,2*r,2*r);c.restore();
}
function starLight(c,x,y,r,col,kind){
    c.save();c.translate(x,y);c.globalCompositeOperation='lighter';
    glow(c,0,0,r*3.4,col,.64);glow(c,0,0,r*1.7,col,.94);
    if(kind!==8){
        let f=c.createRadialGradient(-r*.28,-r*.25,0,0,0,r);
        f.addColorStop(0,'#fffbea');f.addColorStop(.63,col);f.addColorStop(1,col+'9a');
        c.globalCompositeOperation='source-over';circle(c,0,0,r,f);
        c.clip();c.globalCompositeOperation='lighter';
        let k=Key(218,339);
        for(let i=0;i<680;i++){
            c.globalAlpha=.15*rand01(k,i);
            circle(c,r*(rand01(k,i+900)*2-1),r*(rand01(k,i+1800)*2-1),r*.071,col)
        }
    }else{
        c.globalCompositeOperation='source-over';circle(c,0,0,r,'#080912');c.rotate(-.35);c.scale(1,.25);
        circle(c,0,0,r*1.6);c.lineWidth=r*.23;c.strokeStyle=col;c.stroke()
    }
    c.restore();
}
function makeSky(){
    sky=layer(W*DPR,H*DPR);
    const c=sky.getContext('2d');c.scale(DPR,DPR);c.fillStyle='#040710';c.fillRect(0,0,W,H);
    const k=G.key;
    let fog=layer(320,210),d=fog.getContext('2d'),im=d.createImageData(320,210);
    for(let y=0;y<210;y++)for(let x=0;x<320;x++){
        let u=x/320,v=y/210,z=0;
        for(let f=3;f<=64;f*=2)z+=noise(k,f*u*1.24,v*f,.73)/sqrt(f);
        let line=exp(-pow((v-.74+u*.45+z*.23)*4,2)), m=upper(0,(.68+z)*line);
        let i=(x+y*320)*4;
        im.data[i]=4+m*10;im.data[i+1]=7+m*16;im.data[i+2]=15+m*29;im.data[i+3]=255
    }
    d.putImageData(im,0,0);c.drawImage(fog,0,0,W,H);
    c.globalCompositeOperation='lighter';
    let n=floor(W*H*.0028);
    for(let i=0;i<n;i++){
        let b=branch(k,i+400100),x=rand01(b,0)*W,y=rand01(b,1)*H,t=rand01(b,2);
        let r=.2+.55*pow(t,3)+.65*pow(t,40),col=['#b5cfee','#d1e4ff','#ffca9e','#819dcf'][i%4];
        c.globalAlpha=.13+rand01(b,3)*.64;
        if(t>.976)glow(c,x,y,r*6,col,.4);
        circle(c,x,y,r,col);
    }
}
function layout(){
    W=innerWidth;H=innerHeight;DPR=lower(2,devicePixelRatio||1);
    small=matchMedia('(max-width:760px) and (orientation:portrait),(max-width:640px)').matches;
    compact=H<=560&&W>H;
    if(compact)small=false;
    canvas.width=round(W*DPR);canvas.height=round(H*DPR);
    ctx.setTransform(DPR,0,0,DPR,0,0);
    dimensions();makeSky();dirty=true;
}
function dimensions(){
    if(small){
        let top=H<681?148:179,bottom=H-(mapView()?265:308);
        CX=W*.5;CY=(top+bottom)*.5;
        R=upper(69,lower(W*.48,(bottom-top)*.68));
        if(mode===2)R=upper(48,lower(W*.365,(bottom-top)*.456))
        if(mode===3)R=lower(R,(bottom-top)*.548);
    }else{
        let panel=compact?225:(W<=1050?268:313);
        CX=(W-panel)*.525;CY=H*(compact?.49:.492);
        R=lower((W-panel)*.467,H*(compact?.434:.50));
        if(mode===3)R=lower(R,H*.398);
        if(mode===2)R=lower((W-panel)*.305,H*.305)
    }
}
function project(p,a=yaw,b=tilt){
    let x=p.x*cos(a)-p.y*sin(a),y=p.x*sin(a)+p.y*cos(a);
    let h=-y*cos(b)+p.z*sin(b),d=y*sin(b)+p.z*cos(b);
    return {x:x*.97+h*.243,y:-x*.243+h*.97,d}
}
function cloud(col){
    let b=layer(90),c=b.getContext('2d');glow(c,45,45,45,col);return b;
}
const gas=['#6187ee','#89c8ff','#dfe5ff','#ffa673','#f876a9','#b094ff','#ffe4bb'].map(cloud);
// Continuous interstellar light is decorative. Its spiral pitch follows
// the same arm law as diskPoint; only the individually addressed points
// are selectable. A low resolution pass keeps dragging responsive.
function haze(fast){
    let n=fast?126:(small?420:660),s=layer(n),c=s.getContext('2d'),im=c.createImageData(n,n);
    let ca=cos(yaw+G.angle),sa=sin(yaw+G.angle),ct=upper(.18,cos(tilt)),k=branch(G.key,620100);
    let base=new Float32Array(65536);
    for(let i=0;i<base.length;i++)base[i]=rand01(k,i)*2-1;
    function wave(x,y){
        let ix=floor(x),iy=floor(y),u=smooth(x-ix),v=smooth(y-iy),a=(ix+iy*256)&65535;
        return lerp(lerp(base[a],base[(a+1)&65535],u),lerp(base[(a+256)&65535],base[(a+257)&65535],u),v)
    }
    for(let j=0;j<n;j++)for(let i=0;i<n;i++){
        let u=(i-n*.5)/(n*.435),v=(j-n*.5)/(n*.435);
        let dx=(u*.97-v*.243),dy=-(v*.97+u*.243)/ct;
        let x=dx*ca+dy*sa,y=-dx*sa+dy*ca;
        let r=sqrt(x*x+y*y);
        if(r>1.13)continue;
        let cloud=0.0,f=4.0,w=.64;
        for(let h=0;h<(fast?3:7);h++){
            cloud+=w*wave(f*x+23.3,f*y+50.6);f*=2.22;w*=.67;
        }
        let phase=G.arms*(atan2(y,x)-G.twist*log(1+2.5*r)+.14*cloud);
        let density=exp(-5.8*(1-cos(phase)));
        let arc=.32*exp(-4.2*(1-cos(phase-.85+cloud*1.8)));
        let dust=clamp01(.75+cloud*.82+.26*wave(90*x,90*y));
        let ridge=exp(-18*(1-cos(phase+.4-cloud*.4)));
        let t=(density+arc+.105)*dust*(1-.67*ridge)*(1-.42*r)*clamp01((1.05-r)*4);
        if(G.type===2)t=.42*exp(-r*r*4)*(.9+.1*cloud);
        if(G.type===3)t=.14*dust*exp(-4*r*r);
        let bulge=G.type===1?exp(-24*x*x-96*y*y):exp(-32*r*r);
        let heat=(.1*exp(-4*r*r)+.42*bulge+.83*exp(-19*r))*(G.type===3?.05:1)*(.75+.21*cloud);
        let knots=clamp01((wave(x*20,y*20)+cloud*.23-.37)*3)*t;
        let p=(j*n+i)*4;
        im.data[p]=t*44+knots*82+heat*245;
        im.data[p+1]=t*82+knots*8+heat*133;
        im.data[p+2]=t*166+knots*12+heat*55;
        im.data[p+3]=255;
    }
    c.putImageData(im,0,0);return s;
}
function buildGalaxy(low=false){
    let n=low?520:lower(1740,upper(940,round(R*2.65*DPR)));
    let img=layer(n),c=img.getContext('2d');
    let total=low?6400:72000,scale=n*.435;
    let px=new Float32Array(total),py=new Float32Array(total);
    let intensity=new Float32Array(total),palette=new Uint8Array(total),size=new Float32Array(total);
    let mesh=[];
    c.globalCompositeOperation='lighter';
    for(let i=0;i<total;i++){
        let key=branch(G.key,i),p=diskPoint(G,key),q=project(p);
        let u=q.x/G.radius,v=q.y/G.radius,dist=norm(p)/G.radius;
        px[i]=n/2+scale*u;py[i]=n/2+scale*v;
        let t=rand01(key,56),v1=rand01(key,57);
        let core=G.type===2 || dist<.17 && t>.24;
        palette[i]=core?(t>.79?3:6):(t<.038?4:(t<.14?5:(t<.23?2:(t<.58?0:1))));
        size[i]=v1;
        intensity[i]=clamp01((1.14-dist)*1.36)*(.36+rand01(key,58)*.64);
        if(i<6800)mesh.push({x:u,y:v,i});
    }
    c.drawImage(haze(low),0,0,n,n);
    c.globalCompositeOperation='screen';
    let colors=['#6491d9','#88bdff','#e2edff','#ed915c','#ff669d','#9e83eb','#ffdfaa'];
    for(let i=0;i<total;i++){
        let r=n*(.00040+.00115*pow(size[i],7))*(low?2.2:1);
        let distance=Math.hypot(px[i]-n/2,py[i]-n/2)/scale;
        let mult=(.31+.69*clamp01(distance*3.25));
        c.globalAlpha=clamp01((.13+.66*size[i])*intensity[i]*mult*(low?1.6:1));
        c.fillStyle=colors[palette[i]];
        c.fillRect(px[i]-r*.5,py[i]-r*.5,r,r);
        if(size[i]>.952){
            let w=r*9;
            c.globalAlpha*=.63;
            c.drawImage(gas[palette[i]],px[i]-w/2,py[i]-w/2,w,w)
        }
    }
    c.globalAlpha=1;
    if(G.type!==3){
        c.save();c.translate(n/2,n/2);c.rotate(-.246);c.scale(1,upper(.4,cos(tilt)));
        glow(c,0,0,.15*n,'#ffa262',.56);
        glow(c,0,0,.05*n,'#ffdea4',.98);glow(c,0,0,.015*n,'#fff8e9',1);c.restore()
    }
    galImage=img;galPoints=mesh;dirty=false;
}
function marker(x,y,name,color,focus=false,side=1){
    let c=ctx,r=focus?12:6;
    if(x<9||x>W-9||y<45||y>H-45)return;
    c.save();
    c.shadowColor='#020713';c.shadowBlur=4;
    c.lineWidth=1.2;circle(c,x,y,r);c.strokeStyle=color;c.stroke();circle(c,x,y,focus?3:2,color);
    if(focus){
        for(let a=0;a<TAU;a+=PI/2){c.beginPath();c.moveTo(x+cos(a)*9,y+sin(a)*9);c.lineTo(x+cos(a)*17,y+sin(a)*17);c.stroke()}
    }
    let h=small?20:23,dy=small?-25:-32;
    c.font='500 '+(small?11:12)+'px Arial';
    let w=c.measureText(name).width+18;
    if(x+side*(w+40)>W-(small?8:305))side=-1;
    if(x+side*(w+40)<0)side=1;
    let ex=x+side*(small?18:27),ey=y+dy;
    c.beginPath();c.moveTo(x+side*r*.7,y-r*.7);c.lineTo(ex,ey);c.lineTo(ex+side*9,ey);
    c.strokeStyle=color+'a3';c.lineWidth=.9;c.stroke();
    let left=side===1?ex+6:ex-w-6;
    c.fillStyle='#06101de6';c.fillRect(left,ey-h/2,w,h);c.fillStyle=color;c.textAlign='center';c.textBaseline='middle';c.fillText(name,left+w/2,ey+.5);c.restore();
    return {x:left,y:ey-h/2,w,h};
}
function drawGalaxy(){
    if(dirty||!galImage)buildGalaxy(fast);
    let a=R*zoom/.435;
    ctx.save();ctx.globalCompositeOperation='lighter';
    ctx.drawImage(galImage,CX-a/2,CY-a/2,a,a);ctx.restore();markers=[];
    const tag=(s,selected)=>{
        let v=project(s.pos),x=CX+v.x/G.radius*R*zoom,y=CY+v.y/G.radius*R*zoom;
        let box=marker(x,y,s.name,selected?'#a4ffe7':'#ffce94',selected,selected?1:-1);
        markers.push({x,y,box,id:s.id});
    };
    if(G.home&&!S.catalog){
        let home=getStar(G,'c0');
        if(norm(V3(S.pos.x-home.pos.x,S.pos.y,S.pos.z))>G.radius*.16)tag(home,false);
    }
    tag(S,true);
}
function systemXY(v){
    let q=project(v,yaw,tilt),dist=norm(v);
    let span=bodies[bodies.length-1].orbit.a*1.17;
    let r=linear?dist/span:log(1+dist/bodies[0].orbit.a*2.15)/log(1+span/bodies[0].orbit.a*2.15);
    let f=R*.94*zoom*r/(dist||1);
    return {x:CX+f*q.x,y:CY+f*q.y}
}
function drawSystem(){
    let c=ctx;markers=[];
    if(S.id==='c0')bodies=bodies.map((_,i)=>getBody(S,i,day));
    const fire=stellarColors[S.kind];
    c.save();c.globalCompositeOperation='lighter';
    glow(c,CX,CY,R*1.6,fire,.105);c.restore();
    if(!S.catalog && S.count){
        c.fillStyle='#cbe2fd70';
        for(let j=0;j<lower(beltCount(S),1000);j++){
            let q=systemXY(position(rock(S,j),day));
            c.fillRect(q.x,q.y,1,1);
        }
    }
    for(let p of bodies){
        c.beginPath();let sel=p.index===planetNo;
        for(let k=0;k<=200;k++){
            let q=systemXY(ellipse(p.orbit,k*TAU/200));
            if(k===0)c.moveTo(q.x,q.y);else c.lineTo(q.x,q.y)
        }
        c.lineWidth=sel?1.3:1;c.strokeStyle=sel?'#96e8dc9f':'#9fc1dc40';c.stroke()
    }
    starLight(c,CX,CY,lower(R*.082,26)*sqrt(zoom),fire,S.kind);
    let list=bodies.map(p=>({...systemXY(position(p.orbit,S.catalog?0:day)),p}));
    for(let {x,y,p} of list){
        let col=(S.catalog?solColors[p.index]:planetColors[p.kind]);
        let r=lower(14,(3.3+sqrt(p.radius/5000)*2.5)*sqrt(zoom))*(small?.83:1);
        glow(c,x,y,r*2.5,col,.38);
        let f=c.createRadialGradient(x-r*.4,y-r*.47,.1,x,y,r*1.1);
        f.addColorStop(0,'#fff7e7');f.addColorStop(.42,col);f.addColorStop(1,'#192138');
        circle(c,x,y,r,f);
        if(p.ring){
            c.beginPath();c.ellipse(x,y,r*1.72,r*.38,-.36,0,TAU);c.lineWidth=1.8;c.strokeStyle=col;c.stroke()
        }
        let box;
        if(p.index===planetNo)box=marker(x,y,shortName(p),'#aff8e3',true);
        else if(!small && !list.some(d=>d.p!==p&&Math.hypot(x-d.x,y-d.y)<50)){
            c.font='11px Arial';c.textAlign='center';c.fillStyle='#c9d6e5';c.fillText(shortName(p),x,y+r+15);
        }
        markers.push({x,y,box,index:p.index})
    }
}

// The equirectangular texture is sampled from the same 3D noise field as
// the C++ surface command. Rotate by inverse mapping a true sphere.
const basePalette=[[133,120,114],[255,86,8],[13,65,125],[184,161,116],[49,119,86],[192,127,78],[192,220,235],[145,141,134]];
function mapTexture(p,sol,sz=680){
    let h=sz/2,buf=new Uint8ClampedArray(sz*h*3);
    let cold=p.kind===6,earth=sol&&p.index===2;
    let main=sol?[[147,137,125],[229,189,119],[100,165,224],[194,89,50],[206,144,106],[229,200,148],[138,210,216],[59,103,201]][p.index]:
        (cold?[91,162,204]:[[207,153,114],[208,181,143],[164,133,173],[155,201,205]][pick(p.key,831,4)]);
    let k=branch(p.key,93);
    for(let j=0;j<h;j++){
        let a=PI*(.5-(j+.5)/h),z=sin(a),v=cos(a);
        for(let i=0;i<sz;i++){
            let t=TAU*i/sz,x=v*sin(t),y=v*cos(t),s=terrain(p,V3(x,y,z));
            let index=(j*sz+i)*3;
            let tone=s.biome===8?main:basePalette[s.biome],e=s.height;
            let f=noise(k,32*x,32*y,32*z)*.14+noise(k,110*x,110*y,110*z)*.075;
            let mixin=0,light=1;
            if(s.biome===8){
                mixin=clamp01(e*.83+.21+f);
                light=.85+e*.46+f*.41;
                if(sol&&p.index===4){
                    let storm=pow((x+.34)*5.7,2)+pow((z+.31)*11.0,2);
                    if(y>0&&storm<1.15){tone=[201,92,47];light=1+.22*sin(storm*10);mixin=storm*.38}
                }
            }else if(p.kind===2){
                if(s.biome===2){light=.8+.64*exp(e*7)+f*.3;tone=e>-.075?[21,121,155]:[16,63,117]}
                else light=.95+f*1.4+e*.18;
                let clouds=noise(k,x*6+2*e,y*6,z*8+1.5*e)+noise(k,x*18,y*18,z*18)*.36+f;
                mixin=clamp01((clouds-.18)*1.85)*.92;
                if(abs(z)>.91+f*.18)mixin=upper(mixin,.84);
                if(earth&&s.biome===5)tone=[143,130,81];
            }else if(p.kind===1 && !(sol&&p.index===1)){
                let heat=exp(-abs(e-.565)*14);
                tone=[54+heat*291,33+heat*128,27+heat*30];light=.77+f*1.2+heat*.6;
            }else{
                if(p.kind!==4||sol)tone=sol?main:(p.kind===3?[199,120,76]:[157,145,134]);
                light=.72+f*1.55+e*.36+.12*sin(e*16);
                if(sol&&p.index===1){light=1+.14*sin(z*28+e*4)+f*.4;mixin=.19}
            }
            for(let l=0;l<3;l++)buf[index+l]=lerp(tone[l]*light,240,mixin);
        }
    }
    return {buf,w:sz,h}
}
function sphere(tex,p,size,angle){
    let cv=layer(size),c=cv.getContext('2d'),im=c.createImageData(size,size);
    let blue=p.kind===2||p.kind===6||p.kind===4;
    let air=blue?[74,154,247]:[253,157,83];
    for(let j=0;j<size;j++){
        let y=1-(2*j+1)/size;
        let iv=lower(tex.h-1,floor((.5-Math.asin(y)/PI)*tex.h));
        for(let i=0;i<size;i++){
            let x=(2*i+1)/size-1,r=x*x+y*y;
            if(r>1)continue;
            let z=sqrt(1-r);
            let iu=floor((atan2(x,z)+angle)/TAU*tex.w);
            iu=((iu%tex.w)+tex.w)%tex.w;
            let source=(iv*tex.w+iu)*3,off=(j*size+i)*4;
            let diffuse=-.74*x+.42*y+.49*z;
            let light=.069+1.02*pow(upper(0,diffuse),.75);
            let edge=pow(1-z,2.85)*clamp01(diffuse*1.5+.4);
            for(let l=0;l<3;l++)im.data[off+l]=tex.buf[source+l]*light+edge*air[l]*1.22+4;
            im.data[off+3]=clamp01((1-r)*size/3)*255;
        }
    }
    c.putImageData(im,0,0);return cv;
}
function rings(c,p,r,front){
    let col=p.kind===6?'#9acdd8':'#f0d3a9';
    c.save();c.scale(1,.27);
    for(let j=0;j<126;j++){
        let width=1.25+.006*j,q=rand01(p.key,j+30);
        if((j>84&&j<94)||j===66)continue;
        c.beginPath();c.arc(0,0,r*width,front?0:PI,front?PI:TAU);
        c.lineWidth=r*.007;c.globalAlpha=(.14+.69*q)*(j<18||j>108?.42:1);
        c.strokeStyle=col;c.stroke();
    }
    c.restore()
}
function drawWorld(){
    let p=bodies[planetNo],k=seed+'/'+cell+'/'+S.id+'/'+planetNo;
    if(k!==worldKey){
        worldTexture=mapTexture(p,S.catalog,small?496:736);
        worldKey=k;dirty=true;
    }
    let r=R*zoom*(p.ring?.69:1);
    if(dirty||!worldSmall)worldSmall=sphere(worldTexture,p,fast?180:Math.min(880,Math.max(300,round(2*r*DPR))),rotateWorld);
    dirty=false;
    let c=ctx;
    c.save();c.translate(CX,CY);c.rotate(-.31);
    glow(c,0,0,r*1.63,planetColors[p.kind],.33);
    c.lineWidth=r*.012;c.shadowColor=planetColors[p.kind];c.shadowBlur=r*.125;
    circle(c,0,0,r*.993);c.strokeStyle=planetColors[p.kind]+'93';c.stroke();c.shadowBlur=0;
    if(p.ring)rings(c,p,r,false);
    c.drawImage(worldSmall,-r,-r,2*r,2*r);
    if(p.ring)rings(c,p,r,true);
    c.restore()
}
function portrait(){
    let cv=$('portrait'),c=cv.getContext('2d');c.clearRect(0,0,128,128);
    if(mapView()){starLight(c,64,64,31,stellarColors[S.kind],S.kind);return}
    let p=bodies[planetNo],r=p.ring?36:49;
    c.save();c.translate(64,64);c.rotate(-.31);glow(c,0,0,64,planetColors[p.kind],.35);
    if(p.ring)rings(c,p,r,false);
    c.drawImage(sphere(mapTexture(p,S.catalog,112),p,98,.1),-r,-r,r*2,r*2);
    if(p.ring)rings(c,p,r,true);
    c.restore()
}
function paint(){
    ctx.drawImage(sky,0,0,W,H);
    if(mode===0)drawGalaxy();else if(mode===1)drawSystem();else if(mode===3)drawNearby();else drawWorld();
}


// Local catalog. Project the actual equatorial vectors at one uniform
// scale. Drop lines meet the Sun's equatorial reference plane.
function drawNearby(){
    let c=ctx,f=R*zoom/23;
    let pt=v=>{let q=project(v);return {x:CX+q.x*f,y:CY+q.y*f,depth:q.d}};
    c.save();c.font='11px monospace';c.lineWidth=1;
    for(let r of [5,10,15,20]){
        c.beginPath();c.strokeStyle='#7bb7cf3e';
        for(let j=0;j<=160;j++){
            let q=pt(V3(r*cos(j*TAU/160),r*sin(j*TAU/160),0));
            if(!j)c.moveTo(q.x,q.y);else c.lineTo(q.x,q.y)
        }
        c.stroke();
        if(!small){
            let t=pt(V3(r*cos(-yaw-.65),r*sin(-yaw-.65),0));
            c.fillStyle='#89acbf';c.fillText(r+' ly',t.x+3,t.y-5)
        }
    }
    let dots=stars.map((s,i)=>{
        let v=equatorial(s.ra,s.dec,s.ly);
        return {...pt(v),end:pt(V3(v.x,v.y,0)),id:'c'+i,name:s.name,color:stellarColors['MKGFAB'.indexOf(s.type[0])],mass:s.mass}
    });
    dots.sort((a,b)=>a.depth-b.depth);
    for(let a of dots){
        c.beginPath();c.moveTo(a.x,a.y);c.lineTo(a.end.x,a.end.y);
        c.strokeStyle=a.id===id?'#ffcc938e':'#a2c8ee30';c.stroke();
        circle(c,a.end.x,a.end.y,1,'#9ec6df6b')
    }
    markers=[];
    for(let a of dots){
        let r=a.id==='c0'?5.1:1.8+1.95*sqrt(a.mass);
        glow(c,a.x,a.y,6*r,a.color,.55);circle(c,a.x,a.y,r,a.color);
        circle(c,a.x-.4,a.y-.5,r*.55,'#fff4dbd9');
        if(!small && ['c0','c6','c20','c47'].includes(a.id)&&a.id!==id){
            c.fillStyle='#ccd9e6';c.font='12px Arial';c.fillText(a.name,a.x+9,a.y+4)
        }
        if(a.id!==id)markers.push(a);
    }
    let selected=dots.find(a=>a.id===id);
    selected.box=marker(selected.x,selected.y,selected.name,'#ffcd8c',true);
    markers.push(selected);c.restore()
}
