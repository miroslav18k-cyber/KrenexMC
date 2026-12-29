// Artwork for the release. Only local vector primitives and a clean browser
// rendering of the project UI are used. No third-party bitmap inputs or CDN.
const fs=require("node:fs"),path=require("node:path");
const {chromium}=require("playwright-core");
const {pathToFileURL}=require("node:url");
const root=path.resolve(__dirname,"..");
const write=(f,s)=>fs.writeFileSync(path.join(root,f),s);
const read=f=>fs.readFileSync(path.join(root,f),"utf8");
const saveData=(f,s)=>write(f,Buffer.from(s.split(",")[1],"base64"));
const shape="M2 3H9V14L20 3H30L17 16L30 29H20L9 18V29H2Z";
const spark="M23 16L27 12L31 16L27 20Z";
function logo(start,end,surface) {
    const body='<path fill="url(#k)" d="'+shape+'"/><path fill="'+end+'" d="'+spark+'"/>';
    return '<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 32 32" width="256" height="256">'+
        '<defs><linearGradient id="k" x2=".22" y2="1"><stop stop-color="'+start+'"/><stop offset="1" stop-color="'+end+'"/></linearGradient></defs>'+
        (surface?'<rect x=".5" y=".5" width="31" height="31" rx="7" fill="#131c22" stroke="#324343"/><g transform="translate(3 3) scale(.8)">'+body+'</g>':body)+'</svg>\n';
}
const paths={
    home:"M2 11 12 3 22 11M5 9V20H10V15H14V20H19V9",
    box:"M3 7 12 2 21 7V17L12 22 3 17ZM3 7 12 12 21 7M12 12V22M8 4.2 17 9",
    puzzle:"M3 4H9V3a3 3 0 0 1 6 0V4H20V9H19a3 3 0 0 0 0 6H20V20H15V19a3 3 0 0 0-6 0V20H3V15H4a3 3 0 0 0 0-6H3Z",
    server:"M3 4H21V10H3ZM3 14H21V20H3ZM6 7H8M6 17H8",
    stars:"M10 3 12 10 19 12 12 14 10 21 8 14 1 12 8 10ZM19 2V8M16 5H22",
    gear:"M4 6H8M12 6H20M4 12H13M17 12H20M4 18H7M11 18H20M8 4H12V8H8ZM13 10H17V14H13ZM7 16H11V20H7Z",
    image:"M3 4H21V20H3ZM3 17 9 11 13 15 16 12 21 17M15 8H17",
    globe:"M12 2a10 10 0 1 0 .01 0ZM12 2C6 8 6 16 12 22 18 16 18 8 12 2M2 12H22",
    expand:"M4 9V4H9M15 4H20V9M4 15V20H9M15 20H20V15",
    plus:"M12 3V21M3 12H21",chevron:"M8 5 15 12 8 19",down:"M5 9 12 16 19 9",
    play:"M5 3 21 12 5 21Z",close:"M5 5 19 19M19 5 5 19",
    trash:"M3 7H21M9 7V3H15V7M6 7 7 21H17L18 7M10 11V17M14 11V17",
    folder:"M2 5H10L13 8H22V20H2ZM2 11H22",check:"M3 12 9 18 21 5",
    download:"M12 3V16M6 10 12 16 18 10M3 16V21H21V16",
    wrench:"M3 18 12 9V5L15 2H19L15 6 18 9 22 5V9L19 12H15L6 21Z",
    gauge:"M2 17A10 10 0 1 1 22 17L21 19H3ZM11 15 17 8M6 10 7 11M12 6V7",
    edit:"M3 21 4 16 17 3 21 7 8 20ZM14 6 18 10",
    out:"M9 4H4V20H20V15M13 3H21V11M21 3 11 13",
    user:"M12 3a4 4 0 1 0 .01 0ZM4 21V18Q4 14 12 14T20 18V21",
    menu:"M3 6H21M3 12H16M3 18H21",win:"M2 4H22V17H2ZM12 17V21M7 21H17",
    shield:"M12 2 21 6 20 15 16 19 12 22 8 19 4 15 3 6ZM8 11 11 14 16 9",
    bolt:"M14 2 4 13H11L10 22 20 9H13Z",scroll:"M12 21V4M5 11 12 4 19 11"
};
function symbols(html,web) {
    const map={down:"download",x:"close",arrow:"chevron",external:"out"};
    return html.replace(/<defs>[\s\S]*?<\/defs>/,block=>block.replace(/^([ \t]*)<[^>]*\bid="([\w-]+)".*$/gm,(line,pad,id)=>{
        const key=web?id.slice(2):id;
        const d=paths[web && map[key] || key];
        if (!d) throw Error(id);
        return pad+'<path id="'+id+'" d="'+d+'"/>';
    }));
}
async function icons(page) {
    const mark=logo("#91ffe1","#38dc9e",true);
    write("cpp/KrenexMC.svg",mark);
    write("website/assets/k.svg",logo("#cfabff","#7162ff",false));
    let app=symbols(read("index.html"),false);
    app=app.replace(/(<svg class="mark"[^>]*>)[\s\S]*?<\/svg>/,(_,tag)=>tag+
        '<path fill="currentColor" d="'+shape+'"/><path fill="#36da9c" d="'+spark+'"/></svg>');
    app=app.replace(/(<svg class="avatar"[^>]*>)[\s\S]*?<\/svg>/,(_,tag)=>tag+
        '<path fill="#392273" d="M1 6H3V3H6V5H10V3H13V6H15V14H1Z"/>'+
        '<path fill="#9379ff" d="M2 6H14V12H2ZM4 3H5V6H4ZM11 3H12V6H11Z"/>'+
        '<path fill="#162039" d="M3 7H13V11H3Z"/><path fill="#76ffcd" d="M5 8H7V10H5ZM9 8H11V10H9Z"/></svg>');
    write("index.html",app);
    write("website/index.html",symbols(read("website/index.html"),true));
    const sizes=[16,20,24,28,32,36,40,44,48,56,64,72,80,96,128,256];
    const frames=await page.evaluate(async({mark,sizes})=>{
        const img=new Image();
        img.src="data:image/svg+xml,"+encodeURIComponent(mark);
        await img.decode();
        return sizes.map(size=>{
            const c=document.createElement("canvas");
            c.width=c.height=size;
            const g=c.getContext("2d");
            g.drawImage(img,0,0,size,size);
            return c.toDataURL();
        });
    },{mark,sizes});
    const data=frames.map(f=>Buffer.from(f.split(",")[1],"base64"));
    const h=Buffer.alloc(6+sizes.length*16);
    h.writeUInt16LE(1,2);h.writeUInt16LE(sizes.length,4);
    let offset=h.length;
    sizes.forEach((n,i)=>{
        let at=6+i*16;
        h[at]=h[at+1]=n%256;
        h.writeUInt16LE(1,at+4);h.writeUInt16LE(32,at+6);
        h.writeUInt32LE(data[i].length,at+8);h.writeUInt32LE(offset,at+12);
        offset+=data[i].length;
    });
    write("cpp/KrenexMC.ico",Buffer.concat([h,...data]));
}

// Render only the local UI, using synthetic profile names in an isolated context.
async function screens(page) {
    const errors=[];
    page.on("pageerror",e=>errors.push(e.message));
    await page.addInitScript(()=>{
        const api=new EventTarget();
        api.postMessage=({id,method})=>{
            let result={success:true};
            if(method==="get_initial_data") result={
                app_version:"1.0",settings:{lang:"ru",ram:4096,ram_max:8192,servers:[]},
                profiles:[
                    {name:"Aurora",id:"demo1",version:"1.20.1",version_id:"demo",loader:"Fabric"},
                    {name:"Sunset",id:"demo2",version:"1.21.1",loader:"Vanilla"},
                    {name:"Sky",id:"demo3",version:"1.20.1",loader:"Forge"}
                ],accounts:[],active_account:null
            };
            if(method==="check_updates") result={success:true,current:"1.0",state:"unconfigured"};
            if(method==="get_minecraft_versions") result=["1.20.1","1.21.1"];
            queueMicrotask(()=>api.dispatchEvent(new MessageEvent("message",{data:{id,result}})));
        };
        window.chrome.webview=api;
    });
    // Insert the same desktop bridge as cpp/build.cmd, even before a native build.
    const url=pathToFileURL(path.join(root,"index.html")).href;
    await page.route(url,r=>r.fulfill({contentType:"text/html",body:read("index.html").replace(
        '<script defer src="launcher.js">','<script defer src="cpp/bridge.js"></script>\n    $&')}));
    await page.goto(url);
    await page.waitForSelector("html.native main:not([inert])",{timeout:5000});
    for(const lang of ["ru","en"]) for(const [file,bg,tab] of [
        ["home","hero",6],["builds","dawn",0],["themes","hero",7],["winter","night",6]
    ]) {
        await page.evaluate(async({lang,bg,tab})=>{
            setLang(lang);chooseBackground(bg);switchTab(tab);
            await Promise.all(["hero","dawn","night"].map(async name=>{
                const img=new Image();img.src=imageSource(name);await img.decode();
            }));
            await document.fonts.ready;
            await new Promise(done=>requestAnimationFrame(()=>requestAnimationFrame(done)));
        },{lang,bg,tab});
        if(errors.length || await page.locator(".toast.error").count()) throw Error("Preview failed: "+errors.join(","));
        const png=await page.screenshot({animations:"disabled"});
        const frame=await page.evaluate(async src=>{
            const image=new Image();image.src=src;await image.decode();
            const c=document.createElement("canvas");c.width=image.width;c.height=image.height;
            c.getContext("2d").drawImage(image,0,0);return c.toDataURL("image/webp",.95);
        },"data:image/png;base64,"+png.toString("base64"));
        saveData("website/assets/"+file+(lang==="en"?"-en":"")+".webp",frame);
    }
}
(async()=>{
    const mode=process.argv[2]||"all";
    if(!["icons","scenes","screens","all"].includes(mode)) throw Error("Unknown mode");
    const browser=await chromium.launch({channel:"msedge",headless:true});
    try {
        const page=await browser.newPage({viewport:{width:1200,height:752},reducedMotion:"reduce"});
        await page.route(/^https?:/i,r=>r.abort());
        if(mode==="icons" || mode==="all") await icons(page);
        if(mode==="scenes" || mode==="all") await require("./scenes.cjs")(page,saveData);
        if(mode==="screens" || mode==="all") await screens(page);
    } finally {await browser.close();}
})().catch(e=>{console.error(e);process.exitCode=1;});
