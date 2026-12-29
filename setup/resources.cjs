// Generate immutable checksums and the list of owned files, independent of ZIP paths.
const fs=require("node:fs"), path=require("node:path"), crypto=require("node:crypto");
const read=f=>fs.readFileSync(path.join(__dirname,f));
const hash=bytes=>crypto.createHash("sha256").update(bytes).digest("hex");
const write=(f,text)=>fs.writeFileSync(path.join(__dirname,"out",f),text);
const {files,hash:expected,version}=JSON.parse(read("../cpp/out/payload.json"));
const bundled=process.argv[2]==="bundle";
if (!files.every(f=>/^(assets\/)?[A-Za-z0-9_-][A-Za-z0-9_.-]*$/.test(f)) ||
    new Set(files.map(f=>f.toLowerCase())).size!==files.length || !/^\d+(\.\d+)*$/.test(version))
    throw Error("Invalid package list");
const zip=read("../cpp/KrenexMC-cpp-win64.zip");
if (hash(zip)!==expected) throw Error("Package changed");
const name=bundled?"KrenexMC-Setup":"Uninstall";
const rc=read("../cpp/KrenexMC.rc").toString().replace('"KrenexMC.ico"','"../cpp/KrenexMC.ico"')
    .replace("KrenexMC.exe",name+".exe").replace('"FileDescription", "KrenexMC','"FileDescription", "KrenexMC '+(bundled?"Setup":"Uninstall"));
write(name+".rc",rc+'\n1 24 "setup.manifest"\n'+(bundled?
    '101 RCDATA "../cpp/KrenexMC-cpp-win64.zip"\n102 RCDATA "out/Uninstall.exe"\n':""));
if (!bundled) {
    write("files.hpp",'inline const char* owned[] = {'+files.map(f=>JSON.stringify(f)).join(",")+'};\n'+
        'inline const wchar_t* version=L"'+version+'";\n');
} else {
    const remove=read("out/Uninstall.exe");
    const size=files.reduce((n,f)=>n+read("../cpp/out/"+version+"/KrenexMC/"+f).length,remove.length);
    write("payload.hpp",'inline constexpr auto bundleHash="'+expected+'", removalHash="'+hash(remove)+'";\n'+
        'inline constexpr uint64_t spaceNeeded='+ (size+8*1024*1024) +'ull;\n');
}
