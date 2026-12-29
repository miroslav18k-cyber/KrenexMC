// Compile the same Inno script with a unique AppId and redirected shortcut folders.
// No user profile, live uninstall entry, desktop or game data is used.
const fs=require("node:fs"),path=require("node:path"),os=require("node:os"),crypto=require("node:crypto");
const {spawnSync}=require("node:child_process");
const assert=require("node:assert/strict");

module.exports=function test({iscc,exe,manifest,stage,version,digest,run}) {
    const id="KrenexMC.Test."+crypto.randomUUID();
    const key="HKCU\\Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\"+id+"_is1";
    const root=fs.mkdtempSync(path.join(os.tmpdir(),"KrenexMC-Inno-"));
    const dir=path.join(root,"Тест KrenexMC"), setup=path.join(root,"SetupTest.exe");
    const uninstall=path.join(dir,"unins000.exe"), log=path.join(root,"test.log");
    const file=f=>path.join(dir,f);
    const opts=["/SP-","/VERYSILENT","/SUPPRESSMSGBOXES","/NORESTART","/LOG="+log];
    const reg=(...args)=>spawnSync("reg.exe",["query",key,...args,"/reg:64"],{windowsHide:true,encoding:"utf8"});
    const exec=(bin,args,expected=true)=>{
        const r=spawnSync(bin,[...opts,...args],{cwd:root,timeout:90000,windowsHide:true});
        if (r.error || r.status===null || (r.status===0)!==expected) {
            if (fs.existsSync(log)) console.error(fs.readFileSync(log,"utf8").split("\n").slice(-16).join("\n"));
            throw r.error || Error("Unexpected installer exit "+r.status+" in "+path.basename(bin));
        }
    };
    const install=(lang,expected=true,extra=[])=>exec(setup,["/LANG="+lang,"/DIR="+dir,"/TASKS=desktop,startmenu",...extra],expected);
    const verify=()=>manifest.forEach(f=>assert.equal(digest(file(f.file)),f.sha256,f.file));
    const link=file("test-desktop/KrenexMC.lnk"),menu=file("test-menu/KrenexMC.lnk");
    const pe=fs.readFileSync(exe);
    assert.equal(pe.readUInt16LE(pe.readUInt32LE(60)+4),0x8664);
    assert.ok(pe.includes(Buffer.from("KrenexMC Setup","utf16le")));
    assert.equal(reg().status,1);
    run(iscc,["/Q","/DSandboxId="+id,"/O"+root,"/FSetupTest","KrenexMC.iss"]);
    fs.mkdirSync(dir);
    fs.writeFileSync(file("keep.txt"),"foreign");
    install("ru",false);
    assert.equal(fs.readFileSync(file("keep.txt"),"utf8"),"foreign");
    assert.equal(reg().status,1);
    fs.unlinkSync(file("keep.txt"));
    install("ru");
    verify();
    assert.equal(reg().status,0);
    assert.ok(reg("/v","DisplayVersion").stdout.includes(version));
    for (const obj of [link,menu,uninstall]) assert.ok(fs.statSync(obj).isFile());
    console.log("PASS Inno x64, occupied folder, all payload hashes, sandbox registration and shortcuts");
    fs.writeFileSync(file("keep.txt"),"preserve");
    fs.mkdirSync(file("game/saves"),{recursive:true});
    fs.writeFileSync(file("game/saves/world.dat"),"world");
    fs.writeFileSync(file("launcher.js"),"previous release");
    const old=digest(file("launcher.js"));
    fs.unlinkSync(file("assets/jersey-OFL.txt"));
    install("en",false,["/TestCancel=1"]);
    assert.equal(digest(file("launcher.js")),old,"rollback did not restore a modified file");
    assert.ok(fs.existsSync(uninstall));
    fs.rmdirSync(file("assets/jersey-OFL.txt"));
    fs.unlinkSync(file("launcher.css"));
    install("en");
    verify();
    assert.equal(fs.readdirSync(dir).filter(s=>/^unins\d+\.exe$/.test(s)).length,1);
    console.log("PASS simulated failure, update, repair, RU/EN");
    exec(uninstall,[]);
    // Inno's temporary process removes the original uninstaller just after exit.
    const deadline=Date.now()+10000;
    while(fs.existsSync(uninstall) && Date.now()<deadline)
        Atomics.wait(new Int32Array(new SharedArrayBuffer(4)),0,0,80);
    assert.equal(reg().status,1);
    for(const f of manifest) assert.equal(fs.existsSync(file(f.file)),false,f.file);
    for(const obj of [link,menu,uninstall]) assert.equal(fs.existsSync(obj),false,"left "+obj);
    assert.equal(fs.readFileSync(file("keep.txt"),"utf8"),"preserve");
    assert.equal(fs.readFileSync(file("game/saves/world.dat"),"utf8"),"world");
    console.log("PASS uninstall, preserved synthetic world and unrelated file");
    if(path.dirname(root)===path.resolve(os.tmpdir()) && path.basename(root).startsWith("KrenexMC-Inno-"))
        fs.rmSync(root,{recursive:true,force:true,maxRetries:5});
};
