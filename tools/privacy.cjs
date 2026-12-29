// Check paths without echoing the offending value. Also check wide literals
// that are not aligned to a two-byte boundary in the executable.
const fs=require("node:fs"),path=require("node:path"),assert=require("node:assert/strict");
function inspect(bytes,label) {
    const roots=[process.env.USERPROFILE,process.env.LOCALAPPDATA,process.env.TEMP,
        path.resolve(__dirname,"..")].filter(s=>s && s.length>3)
        .map(s=>s.toLowerCase().replaceAll("\\","/"));
    for(const text of [bytes.toString("latin1"),bytes.toString("utf16le"),bytes.subarray(1).toString("utf16le")]) {
        const normalized=text.toLowerCase().replaceAll("\\","/").replaceAll("//","/");
        assert.ok(!/[a-z]:\/(?:users|documents and settings)\/[^/\0]{1,128}\//i.test(normalized)
            && !roots.some(root=>normalized.includes(root)),label+": private build path detected");
    }
}
function file(f){inspect(fs.readFileSync(f),path.basename(f));}
if(require.main===module) {
    const files=process.argv.slice(2);
    assert.ok(files.length>0);
    for(const f of files) file(f);
    console.log("PASS path privacy",files.length);
}
module.exports={inspect,file};
