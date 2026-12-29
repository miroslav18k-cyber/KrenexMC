// Reproducible list of publishable files. Never copy a working tree recursively.
const fs=require("node:fs"),path=require("node:path"),crypto=require("node:crypto");
const {execFileSync}=require("node:child_process");
const assert=require("node:assert/strict");
const root=path.resolve(__dirname,"..");
const version=JSON.parse(fs.readFileSync(path.join(root,"website/updates.json"))).version;
assert.match(version,/^\d+\.\d+$/);
const list=[];
function include(folder,names) {
    for(const name of names.split(/\s+/).filter(Boolean)) list.push((folder?folder+"/":"")+name);
}
include("",".gitignore .gitattributes README.md CHANGELOG.md CONTRIBUTING.md LICENSE SECURITY.md THIRD_PARTY.md RELEASE_CHECK.md index.html launcher.js launcher.css");
include("assets","hero.png dawn.png night.png rubik.ttf jersey.ttf rubik-OFL.txt jersey-OFL.txt");
include("cpp","README.md account.hpp base.hpp benchmark.cpp bridge.js build.cmd contracts.hpp dependencies.hpp dependency-tests.hpp frame-tests.cpp frame.hpp game.hpp KrenexMC.ico KrenexMC.rc KrenexMC.svg launcher.hpp main.cpp mods.hpp network.hpp package.cjs process.hpp tests.cpp ui-tests.cjs updates.hpp versions.hpp");
include("setup","build.cmd brand.cpp KrenexMC.iss inno-build.cjs inno-audit.cjs inno-tests.cjs README.md sync-site.cjs build-native.cmd core.hpp install.hpp resources.cjs setup.cpp setup.manifest tests.cpp uninstall.cpp");
include("tools","source.cjs graphics.cjs scenes.cjs privacy.cjs");
include("website","index.html script.js styles.css LICENSE.txt updates.json");
include("website/assets","dawn.webp hero.webp home-en.webp home.webp k.svg manrope-cyrillic.woff2 manrope-latin.woff2 builds-en.webp builds.webp night.webp OFL.txt portal-sm.webp portal.webp themes-en.webp themes.webp winter-en.webp winter.webp");
const source=path.join(root,"dist","KrenexMC-source");
const archive=path.join(root,"dist","KrenexMC-"+version+"-source.zip");
const sha=f=>crypto.createHash("sha256").update(fs.readFileSync(f)).digest("hex");
const pattern=/(?:-----BEGIN (?:[A-Z ]+ )?PRIVATE KEY-----|\bgh[pousr]_[a-zA-Z0-9]{30,}|github_pat_[a-zA-Z0-9_]{45,}|\b\d{7,12}:[a-zA-Z0-9_-]{32,}|(?:C:|D:)[\\/]Users[\\/][^\\/\s]+[\\/]|(?:password|token|api[-_]?key)\s*[:=]\s*["'][^"'\r\n]{18,}["'])/i;
for(const file of list) {
    const src=path.join(root,file);
    assert.ok(fs.lstatSync(src).isFile(),"Invalid input: "+file);
    if(!/\.(ttf|woff2|png|ico|webp)$/.test(file)) {
        let text=fs.readFileSync(src,"utf8");
        if(file==="launcher.js") text=text.replace(/api[_]key:"API-ключ [A-Za-z]+ \(ИИ\)"/g,"");
        assert.ok(!pattern.test(text),"Check sensitive data in "+file);
    }
}
assert.ok(!fs.existsSync(source) && !fs.existsSync(archive),"Keep the previous export safe. Move it before exporting again.");
fs.mkdirSync(source,{recursive:true});
const git=(...args)=>execFileSync("git",args,{cwd:source,encoding:"utf8",windowsHide:true}).trim();
git("init","-q","-b","main");
for(const file of list) {
    const dest=path.join(source,file);
    fs.mkdirSync(path.dirname(dest),{recursive:true});
    fs.copyFileSync(path.join(root,file),dest,fs.constants.COPYFILE_EXCL);
}
git("-c","core.safecrlf=false","add","--",...list);
const tracked=git("ls-files","-z").split("\0").filter(Boolean);
assert.deepEqual(tracked.sort(),[...list].sort());
const tree=git("write-tree");
git("archive","--format=zip","--prefix=KrenexMC-"+version+"/","--output="+archive,tree);
assert.equal(git("remote"),"");
const count=execFileSync("tar.exe",["-tf",archive],{encoding:"utf8"}).split(/\r?\n/).filter(n=>n && !n.endsWith("/")).length;
assert.equal(count,list.length);
fs.writeFileSync(archive+".sha256",sha(archive)+"  "+path.basename(archive)+"\n",{flag:"wx"});
console.log({source,archive,count,sha256:sha(archive)});
