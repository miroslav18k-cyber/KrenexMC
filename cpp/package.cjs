// Local packaging only. Requires Node.js and Windows tar.exe, no npm packages.
const fs = require("node:fs");
const path = require("node:path");
const os = require("node:os");
const crypto = require("node:crypto");
const {execFileSync} = require("node:child_process");
const assert = require("node:assert/strict");

const version = "1.0";
const folder = path.join(__dirname,"out",version,"KrenexMC");
const name = "KrenexMC-"+version+"-windows-x64.zip";
const license = fs.readFileSync(path.join(__dirname,"..","LICENSE"));
const files = [
    "LICENSE.txt",
    "KrenexMC.exe","WebView2Loader.dll","bridge.js","index.html","launcher.css","launcher.js",
    "COPYING.MinGW-w64-runtime.txt","webview2-LICENSE.txt","webview2-NOTICE.txt","json-LICENSE.txt","miniz-LICENSE.txt",
    ...["hero.png","dawn.png","night.png","rubik.ttf","jersey.ttf","rubik-OFL.txt","jersey-OFL.txt"].map(f=>"assets/"+f)
];
function digest(data) {
    return crypto.createHash("sha256").update(data).digest("hex");
}
function write(target,content) {
    const tmp=target+"."+crypto.randomUUID()+".part";
    fs.writeFileSync(tmp,content,{flag:"wx"});
    fs.renameSync(tmp,target);
}


const staging=fs.mkdtempSync(path.join(os.tmpdir(),"KrenexMC-package-"));
try {
    const bin=fs.readFileSync(path.join(folder,"KrenexMC.exe"));
    assert.equal(bin.readUInt16LE(bin.readUInt32LE(60)+4),0x8664,"Expected PE x64");
    assert.ok(bin.includes(Buffer.from("KrenexMCHost","utf16le")) && !bin.includes("PyInstaller"),"Expected native Win32 host");
    assert.ok(bin.includes(Buffer.from("KrenexMC/"+version+" (Windows x64)","utf16le")),"Rebuild the release executable");
    assert.ok(license.includes("MIT License") && license.includes("2026 Krenex Team"),"Check the distribution license");
    const target=path.join(staging,"KrenexMC");
    fs.mkdirSync(path.join(target,"assets"),{recursive:true});
    let size=0;
    for (const file of files) {
        const source=path.join(folder,file);
        assert.ok(fs.lstatSync(source).isFile(),file);
        const bytes=fs.readFileSync(source);
        require("../tools/privacy.cjs").inspect(bytes,file);
        if (file==="LICENSE.txt") assert.ok(bytes.equals(license),"Outdated license in the build");
        if (file.startsWith("assets/") || ["launcher.js","launcher.css","bridge.js"].includes(file))
            assert.ok(bytes.equals(fs.readFileSync(path.join(__dirname,file==="bridge.js" ? "." : "..",file))),"Rebuild "+file);
        if (file==="index.html") {
            const html=bytes.toString("utf8").replace(/<script defer src="bridge\.js"><\/script>\s*/,"");
            assert.equal(html,fs.readFileSync(path.join(__dirname,"../index.html"),"utf8"));
        }
        size+=bytes.length;
        fs.writeFileSync(path.join(target,file),bytes);
    }
    fs.mkdirSync(path.join(staging,"unpacked"));
    execFileSync("tar.exe",["-a","-cf",name,"KrenexMC"],{cwd:staging});
    execFileSync("tar.exe",["-xf",name,"-C","unpacked"],{cwd:staging});
    for (const file of files)
        assert.ok(fs.readFileSync(path.join(staging,"unpacked","KrenexMC",file)).equals(fs.readFileSync(path.join(target,file))),file);
    const zip=fs.readFileSync(path.join(staging,name));
    const hash=digest(zip);
    write(path.join(__dirname,"KrenexMC-cpp-win64.zip"),zip);
    write(path.join(__dirname,"out","payload.json"),JSON.stringify({files,hash,version}));
    console.log({name,files:files.length,bytes:zip.length,extracted:size,sha256:hash});
} finally {
    fs.rmSync(staging,{recursive:true,force:true});
}
