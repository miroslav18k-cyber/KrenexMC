// Pixel landscapes. Everything including the sky, terrain, lights and trees
// is painted on an empty canvas. The seed is fixed per scene.
function landscape(kind) {
    const night=kind==="night", islands=kind==="dawn", gate=kind==="portal";
    let seed={hero:31,dawn:71,night:11,portal:17}[kind];
    function random(){seed=(Math.imul(seed,1664525)+1013904223)>>>0;return seed/4294967296;}
    const W=gate?744:600,H=gate?338:400, horizon=gate?235:265;
    const canvas=document.createElement("canvas");
    canvas.width=W; canvas.height=H;
    const g=canvas.getContext("2d");
    function box(x,y,w,h,c){
        g.fillStyle=c;g.fillRect(Math.round(x),Math.round(y),Math.ceil(w),Math.ceil(h));
    }
    function fade(gradient,colors){
        colors.forEach((c,i)=>gradient.addColorStop(i/(colors.length-1),c));
        return gradient;
    }
    function sky(y,b,...colors){return fade(g.createLinearGradient(0,y,0,b),colors);}
    function glow(x,y,r,c){
        box(x-r,y-r,2*r,2*r,fade(g.createRadialGradient(x,y,0,x,y,r),[c,c.slice(0,7)+"00"]));
    }
    function disk(x,y,r,c){
        for(let i=-r;i<=r;i++){
            const w=Math.round(Math.sqrt(r*r-i*i));
            box(x-w,y+i,w*2,1,c);
        }
    }
    function star(x,y,r,c){
        box(x-r,y,r*2+1,1,c);box(x,y-r,1,r*2+1,c);
    }
    const skyColors=night?["#080f34","#143456","#298090","#7acdc4"]:
        islands?["#213987","#4298cc","#9ae4e5","#ffdebc"]:
        gate?["#0a0825","#251369","#643dcc","#ee85ea"]:
        ["#241747","#803b79","#ef7871","#ffcb81"];
    box(0,0,W,H,sky(0,horizon,...skyColors));
    if(night) for(let band=0;band<3;band++) {
        for(let x=0;x<W;x++){
            const top=50+band*36+35*Math.sin(x/89+band)+12*Math.sin(x/36+band);
            const edge=top+24+random()*10;
            box(x,top-100,1,155,fade(g.createLinearGradient(0,top-100,0,edge+15),
                ["#6138ed00","#5d49ef11","#00ffc124","#64ffd750","#0affac00"]));
        }
    }
    for(let i=0;i<(night||gate?490:130);i++){
        const x=random()*W,y=random()*horizon*.86;
        star(x,y,i%19?0:1,random()>.68?"#fbf2ffdb":"#dbceff66");
        if(i%19===0)glow(x,y,6,"#fffaff79");
    }
    const sx=night?388:islands?333:392,sy=night?109:islands?142:171;
    if(!gate){
        glow(sx,sy,128,night?"#d5ffff76":"#fff6aea8");
        glow(sx,sy,62,night?"#ffffff62":"#ffecaac5");
        disk(sx,sy,night?16:26,night?"#edffff":"#fffcdf");
    }
    if(!night) for(let i=0;i<42;i++){
        const x=random()*W, y=48+random()*145, w=6+random()*52;
        for(let j=0;j<7;j++) {
            const h=random()*w*.19;
            box(x+random()*w*.9,y-h,w*.44,h+1,islands?"#fff5dc42":gate?"#bf90ff1d":"#ffcf9228");
        }
        box(x-w*.15,y+2,w*1.7,1,"#ffe4cc57");
    }
    const rocks=gate?["#894dd0","#6639b3","#3e258b","#281b67","#191040","#100e29"]:
        night?["#48849d","#365b81","#223f6b","#142f54","#102340","#091528"]:
        islands?["#8ecee3","#66a7ca","#447eae","#2e638d","#183e61","#112942"]:
        ["#e78672","#bf5e71","#87446b","#5c325e","#361e48","#1d1935"];
    function pine(x,y,h,c,snow=false){
        box(x-1,y-h,2,h,c);
        for(let k=2;k<h-2;k+=2){
            const w=Math.floor((.06+random()*.10+(k%8)/90)*k);
            box(x-w,y-h+k,2*w+1,3,c);
            if(snow&&k%6===2)box(x-w-1,y-h+k,1+w*.9,2,"#b5e4f7b0");
        }
    }
    for(let layer=0;layer<5;layer++){
        let d=0;
        for(let x=0;x<W;x++){
            d=d*.86+random()*3-1.5;
            const ridge=Math.abs(Math.sin(x/63+layer*2))+Math.abs(Math.sin(x/22+layer))*.24;
            const y=horizon-(4-layer)*(10+ridge*10)-Math.abs(x/W-.63)*(113-layer*15)+d;
            box(x,y,1,horizon-y+1,rocks[layer]);
            if(layer<2 && y<horizon-85)box(x,y,1,random()*4+1,night?"#d4f4ff88":"#ffefe944");
            if(layer>=2 && x%3===0)pine(x,y+2,5+random()*(layer*4),rocks[layer]);
        }
    }
    box(0,horizon,W,H-horizon,sky(horizon,H,rocks[1],rocks[4],rocks[5]));
    for(let y=horizon;y<H;y++) {
        const source=horizon-1-Math.floor((y-horizon)*.86);
        g.globalAlpha=.56;
        g.drawImage(canvas,0,source,W,1,random()*9-4,y,W,1); g.globalAlpha=1;
        for(let i=0;i<6;i++)box(random()*W,y,random()*22,1,"#c8e7ff13");
        const x=gate?533:sx;
        box(x+(random()-.5)*(y-horizon)*.65,y,random()*16,1,night?"#cbfffc56":gate?"#cc93ff85":"#ffedab91");
    }
    function island(cx,y,r){
        for(let dx=-r;dx<=r;dx++){
            const t=1-Math.abs(dx/r),h=r*(.4+random()*.25)*t+5;
            const x=cx+dx;
            box(x,y,1,h,dx<0?"#345477":"#272e57");
            box(x,y,1,h*random(),dx<0?"#557594":"#454477");
            box(x,y-2,1,random()*5+3,dx<0?"#3e9a85":"#2d776e");
            box(x,y-3-random()*2,1,3,dx<0?"#b2ee93":"#7cd596");
            if(dx%7===0 && random()>.48)pine(x,y-3,7+random()*r*.47,"#185c5b");
        }
        const x=cx-r*.55;
        box(x,y-3,6,168,sky(y,241,"#c7ffff","#5de5ff84","#badfff00"));
        box(x,y-3,2,129,sky(y,227,"#ffffff","#ffffff00"));
    }
    if(islands){island(257,137,33);island(525,94,23);island(456,161,61);}
    if(gate){
        const cx=536,cy=153;
        glow(cx,cy,162,"#b67dffcd");
        glow(cx,cy,117,"#b254ffd9");
        for(let j=-95;j<=95;j++){
            const w=Math.sqrt(95**2-j*j)*.79;
            box(cx-w,cy+j,w*2,1,sky(cy-95,cy+95,"#25146c","#7033e5","#fb9dff"));
        }
        for(let i=0;i<130;i++) {
            const a=random()*6.283,r=random()*70;
            star(cx+r*Math.cos(a),cy+r*Math.sin(a),i%12?0:2,"#ffffffaa");
        }
        for(let i=0;i<34;i++) {
            const a=i*Math.PI/17;
            const x=cx+78*Math.cos(a), y=cy+96*Math.sin(a);
            box(x-9,y-10,19,20,"#201344");
            box(x-10,y-11,16,16,"#4e388b");
            box(x-10,y-11,16,3,"#9985f7");
            box(x-10,y-11,2,16,"#7164ca");
            box(x-6,y-6,8,7,"#342171");
            const u=cx+67*Math.cos(a),v=cy+85*Math.sin(a);
            glow(u,v,17,"#bc7affef");
            star(u,v,3,"#ffeaff");
        }
        for(let i=0;i<9;i++) {
            box(cx-84+i*4,264-i*5,168-i*8,5,i%2?"#443691":"#282058");
            box(cx-84+i*4,264-i*5,168-i*8,1,"#b499fe");
        }
        for(let i=0;i<27;i++) {
            const a=random()*6.283,x=cx+117*Math.cos(a),y=cy+123*Math.sin(a);
            const r=2+random()*6;
            box(x,y,r,r,"#382375");box(x,y,r,2,"#b697ff");
        }
    } else if(!islands){
        // A quiet lakeside cabin with amber windows.
        const x=478,y=251;
        for(let i=-93;i<=93;i++)box(x+i,y+6,1,2+12*(1-Math.abs(i)/94)+random()*4,rocks[4]);
        for(let i=0;i<14;i++)pine(x+27+random()*60,y+7,32+random()*70,rocks[5],night);
        box(x-31,y-29,65,37,rocks[5]);
        box(x+12,y-56,8,24,rocks[5]);
        for(let j=0;j<10;j++)box(x+14+j*2,y-61-j*6,4+j*1.3,4,"#ffe2dd64");
        for(let dx=-39;dx<=39;dx++){
            const roof=y-66+Math.abs(dx);
            box(x+dx,roof,1,10,rocks[5]);
            box(x+dx,roof,1,night?5:2,night?"#ccfafc":"#e98263");
            if(Math.abs(dx)<32)box(x+dx,roof+9,1,y-roof-5,dx>0?"#3c2740":"#603849");
        }
        for(let i=0;i<7;i++)box(x-29,y-25+i*5,59,1,"#160f2c9c");
        box(x-5,y-16,10,21,"#21152e");
        for(const [dx,dy] of [[-18,-14],[17,-14],[0,-39]]){
            glow(x+dx,y+dy,24,"#ffa63990");
            box(x+dx-5,y+dy-6,11,13,"#fba24a");
            box(x+dx-4,y+dy-5,9,10,"#fff6a6");
            box(x+dx,y+dy-6,1,12,"#83394a");
            box(x+dx-5,y+dy,11,1,"#83394a");
        }
    }
    for(let x=0;x<W;x+=2) {
        const y=H*(gate?1.09:1.01)-Math.pow(Math.abs(x/W-.55),1.7)*H*.96+Math.sin(x/29)*6;
        box(x,y,2,H,rocks[5]);
        if(random()<.3)pine(x,y+3,12+random()*25+(x<108||x>W-70?random()*136:0),rocks[5],night);
        if(random()<.2){
            const cy=y-85*random(),c=gate?"#c598ff":night?"#8bfbff":"#ffcb6f";
            glow(x,cy,6,c+"ad");box(x,cy,1,1,"#fff7d9");
        }
    }
    const exportFrame=(width,height,png=false)=>{
        const target=document.createElement("canvas");
        target.width=width;target.height=height;
        const ctx=target.getContext("2d");
        ctx.imageSmoothingEnabled=false;
        ctx.drawImage(canvas,0,0,width,height);
        return target.toDataURL(png?"image/png":"image/webp",.93);
    };
    return gate?[exportFrame(1860,845),exportFrame(1080,491)]:
        [exportFrame(1800,1200,true),exportFrame(750,500)];
}
module.exports=async function scenes(page,saveData) {
    for(const kind of ["hero","dawn","night","portal"]){
        const [large,small]=await page.evaluate(landscape,kind);
        if(kind==="portal"){
            saveData("website/assets/portal.webp",large);
            saveData("website/assets/portal-sm.webp",small);
        } else {
            saveData("assets/"+kind+".png",large);
            saveData("website/assets/"+kind+".webp",small);
        }
    }
};
