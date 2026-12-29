// Read the locally compiled Inno Setup 7.1.1 package. No setup process,
// installations or writes to the registry. Reject unknown layouts.
const assert=require("node:assert/strict");
const fs=require("node:fs"),path=require("node:path"),zlib=require("node:zlib");
const {execFileSync}=require("node:child_process");
const {inspect}=require("../tools/privacy.cjs");
const sha=b=>require("node:crypto").createHash("sha256").update(b).digest("hex");
function audit(exe,manifest) {
    const b=fs.readFileSync(exe);
    inspect(b,"Setup");
    assert.equal(b.readUInt16LE(b.readUInt32LE(60)+4),0x8664);
    const header=b.lastIndexOf("Inno Setup Setup Data (7.1.1)");
    assert.ok(header>0,"Review Inno header format before using another compiler");
    const marker=Buffer.from("zlb\x1a");
    let at=b.indexOf(marker);
    for(const {file,sha256} of manifest) {
        assert.ok(at>0 && at<header && b.subarray(at,at+4).equals(marker),file);
        const next=b.indexOf(marker,at+4);
        const raw=b.subarray(at+4,next<0 || next>header ? header : next);
        // PE files use nocompression to preserve original call instructions.
        const data=/\.(exe|dll)$/i.test(file) ? raw : zlib.inflateSync(raw,{maxOutputLength:64*1024*1024});
        assert.equal(sha(data),sha256,file);
        inspect(data,file);
        at=next;
    }
    assert.ok(at<0 || at>=header);
    const lzma=path.join(process.env.LOCALAPPDATA,"KrenexDev/w64devkit/bin/lzma.exe");
    at=header+64+53;
    for (const name of ["wizard","locations","engine"]) {
        const len=Number(b.readBigUInt64LE(at+4)), end=at+13+len;
        assert.ok(len>0 && end<=b.length && b[at+12]===1);
        if(zlib.crc32) assert.equal(zlib.crc32(b.subarray(at+4,at+13)),b.readUInt32LE(at));
        const chunks=[];
        for(let j=at+13;j<end;j+=4100){
            const data=b.subarray(j+4,Math.min(j+4100,end));
            if(zlib.crc32) assert.equal(zlib.crc32(data),b.readUInt32LE(j));
            chunks.push(data);
        }
        const pack=Buffer.concat(chunks);
        const input=Buffer.concat([pack.subarray(0,5),Buffer.alloc(8,255),pack.subarray(5)]);
        const bytes=execFileSync(lzma,["-dc"],{input,maxBuffer:32*1024*1024,windowsHide:true});
        inspect(bytes,name);
        if(name==="wizard") for(const lang of ["ru","en"]) {
            const line=fs.readFileSync(path.join(__dirname,"KrenexMC.iss"),"utf8").split(/\r?\n/)
                .find(s=>s.startsWith(lang+".WelcomeLabel2="));
            const notice=line.split("%n%n").at(-1);
            assert.ok(notice.includes("Mojang") && notice.includes("Microsoft") &&
                bytes.includes(Buffer.from(notice,"utf16le")),lang);
        }
        at=end;
    }
    console.log("PASS Inno x64, SHA-256 of "+manifest.length+" files, 3 internal streams, paths, RU/EN notices");
}
module.exports=audit;
