// Local operation. No credentials, network calls or hosting.
const fs=require("node:fs"), path=require("node:path"), crypto=require("node:crypto");
const assert=require("node:assert/strict");
const root=path.join(__dirname,"../website");
const name="KrenexMC-Setup.exe";
const bytes=fs.readFileSync(path.join(__dirname,"out",name));
const hash=crypto.createHash("sha256").update(bytes).digest("hex");
const tested=JSON.parse(fs.readFileSync(path.join(__dirname,"out/inno-tested.json"),"utf8"));
assert.equal(tested.engine,"Inno Setup 7");
assert.equal(hash,tested.sha256,"Run setup/build.cmd test or audit first");
const mb=(bytes.length/1e6).toFixed(1);
const {version,space:disk}=tested;
assert.equal(bytes.readUInt16LE(bytes.readUInt32LE(60)+4),0x8664);
assert.equal(bytes.length,tested.size);
function write(file,data) {
    let dest=path.join(root,file),temp=dest+"."+crypto.randomUUID()+".part";
    fs.writeFileSync(temp,data,{flag:"wx"});
    fs.renameSync(temp,dest);
}
function replace(src,re,n,value) {
    assert.equal(src.match(re)?.length,n,String(re));
    return src.replace(re,value);
}
let html=fs.readFileSync(path.join(root,"index.html"),"utf8");
let js=fs.readFileSync(path.join(root,"script.js"),"utf8");
assert.equal(html.split('href="downloads/'+name+'" download').length,3);
assert.ok(html.includes('"softwareVersion":"'+version+'"') && js.includes('version: "Version '+version+'"'));
html=replace(html,/<span data-t="size">[^<]*<\/span>/g,2,'<span data-t="size">'+mb.replace(".",",")+' МБ</span>');
html=replace(html,/<code id="archive-hash">[^<]*<\/code>/g,1,'<code id="archive-hash">'+hash+'</code>');
html=replace(html,/\d+ МБ для установки/g,1,disk+" МБ для установки");
js=replace(js,/size: "[\d.]+ MB"/g,1,'size: "'+mb+' MB"');
js=replace(js,/\d+ MB for setup/g,1,disk+" MB for setup");
fs.mkdirSync(path.join(root,"downloads"),{recursive:true});
write("downloads/"+name,bytes);
write("LICENSE.txt",fs.readFileSync(path.join(__dirname,"../LICENSE")));
write("script.js",js);
write("index.html",html);
write("updates.json",JSON.stringify({schema:1,product:"KrenexMC",platform:"windows-x64",
    version,sha256:hash,bytes:bytes.length},null,2)+"\n");
console.log({name,version,bytes:bytes.length,disk,sha256:hash});
