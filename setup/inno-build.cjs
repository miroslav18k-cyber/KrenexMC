// Packaging is local: no uploads or release API calls.
const fs=require("node:fs"), path=require("node:path"), crypto=require("node:crypto");
const assert=require("node:assert/strict");
const {execFileSync}=require("node:child_process");
const root=__dirname, out=path.join(root,"out"), stage=path.join(out,"inno");
const run=(file,args)=>execFileSync(file,args,{cwd:root,windowsHide:true,stdio:"inherit"});
const read=f=>fs.readFileSync(f);
const digest=f=>crypto.createHash("sha256").update(read(f)).digest("hex");
const save=(name,data)=>fs.writeFileSync(path.join(stage,name),data);
const iscc=[process.env.ISCC,...[process.env.ProgramFiles,process.env["ProgramFiles(x86)"],
    path.join(process.env.LOCALAPPDATA,"Programs")].filter(Boolean).map(x=>path.join(x,"Inno Setup 7","ISCC.exe"))]
    .find(f=>f && fs.existsSync(f));
assert.ok(iscc,"Install Inno Setup 7 with Russian.isl, or set ISCC to the compiler path");
const {files,version}=JSON.parse(read(path.join(root,"../cpp/out/payload.json")));
assert.ok(/^\d+\.\d+$/.test(version));
assert.ok(files.every(f=>/^(assets\/)?[A-Za-z0-9_-][A-Za-z0-9_.-]*$/.test(f)) &&
    new Set(files.map(f=>f.toLowerCase())).size===files.length);
const thumb=process.env.KRENEX_SIGN_THUMBPRINT;
const tool=process.env.KRENEX_SIGNTOOL;
let options=[];
if (thumb || tool) {
    assert.ok(/^[0-9A-Fa-f]{40}$/.test(thumb||"") && tool && path.isAbsolute(tool) &&
        !/[$"\r\n]/.test(tool) && fs.existsSync(tool),"Supply the certificate thumbprint and absolute SignTool path");
    options=["/DWithSignature=1","/SKrenexAuthenticode=$q"+tool+"$q sign /sha1 "+thumb+
        " /fd SHA256 /tr http://timestamp.digicert.com /td SHA256 $f"];
}
fs.mkdirSync(path.join(stage,"files","assets"),{recursive:true});
const compiler=path.join(process.env.LOCALAPPDATA,"KrenexDev/w64devkit/bin/g++.exe");
run(compiler,["-std=c++20","-O2","-static","brand.cpp","-lgdi32","-luser32","-o","out/inno/brand.exe"]);
run(path.join(stage,"brand.exe"),[]);
const ico=read(path.join(root,"../cpp/KrenexMC.ico"));
const entry=6+16*(ico.readUInt16LE(4)-1);
const start=ico.readUInt32LE(entry+12);
save("logo.png",ico.subarray(start,start+ico.readUInt32LE(entry+8)));
let total=0;
const manifest=files.map(file=>{
    const src=path.join(root,"../cpp/out",version,"KrenexMC",file);
    const dst=path.join(stage,"files",file);
    fs.copyFileSync(src,dst);
    if (thumb && file==="KrenexMC.exe") {
        run(tool,["sign","/sha1",thumb,"/fd","SHA256","/tr","http://timestamp.digicert.com","/td","SHA256",dst]);
        run(tool,["verify","/pa",dst]);
    }
    total+=fs.statSync(dst).size;
    return {file,sha256:digest(dst)};
});
save("version.iss",'#define ReleaseVersion "'+version+'"\r\n');
save("files.iss",manifest.map(({file,sha256})=>{
    const name=file.replaceAll("/","\\");
    const dir=file.startsWith("assets/")?"{app}\\assets":"{app}";
    return 'Source: "out\\inno\\files\\'+name+'"; DestDir: "'+dir+'"; Flags: ignoreversion'+
        (/\.(exe|dll)$/i.test(file)?" nocompression":"")+'; '+
        'Hash: "'+sha256+'"';
}).join("\r\n")+"\r\n");
save("snapshot.iss",manifest.map(({file})=>"  if not SnapshotFile('"+file.replaceAll("/","\\")+"') then Exit;").join("\r\n")+"\r\n");
const exe=path.join(out,"KrenexMC-Setup.exe");
run(iscc,["/Qp",...options,"KrenexMC.iss"]);
if(thumb) run(tool,["verify","/pa",exe]);
const result={engine:"Inno Setup 7",version,sha256:digest(exe),size:fs.statSync(exe).size,
    space:Math.ceil((2*total+5*1024*1024)/1e6),signed:!!thumb};
require("../tools/privacy.cjs").file(exe);
if (["test","audit"].includes(process.argv[2])) {
    result.verification=process.argv[2];
    if(result.verification==="audit") require("./inno-audit.cjs")(exe,manifest);
    else require("./inno-tests.cjs")({iscc,exe,manifest,stage,version,digest,run});
    assert.equal(result.sha256,digest(exe));
    fs.writeFileSync(exe+".sha256",result.sha256+"  KrenexMC-Setup.exe\n");
    fs.writeFileSync(path.join(out,"inno-tested.json"),JSON.stringify(result,null,2));
}
console.log(result);
