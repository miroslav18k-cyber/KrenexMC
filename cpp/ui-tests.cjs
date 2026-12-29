// Optional dev-only smoke tests. No account, external requests or game installation.
const { chromium } = require("playwright-core");
const assert = require("node:assert/strict");
const path = require("node:path");
const fs = require("node:fs");
const {createHash} = require("node:crypto");
const {pathToFileURL} = require("node:url");
const appDir = path.resolve(process.argv[2] || path.join(__dirname,"out/1.0/KrenexMC"));
const site = path.resolve(__dirname,"../website");
const url = f => pathToFileURL(f).href;
const screens = [[1200,720],[760,465],[600,375],[480,310]];
const failures = [];
async function checkWidth(page, description) {
    const bad = await page.evaluate(() => [...document.querySelectorAll(
        "body, .content.active, .card, .list-item, dialog[open], .toolbar, .sidebar, .row, .wallpapers"
    )].filter(el => el.clientWidth && el.scrollWidth > el.clientWidth + 2)
      .map(el=>[el.id || el.className || el.nodeName,el.clientWidth,el.scrollWidth]));
    if (bad.length) failures.push([description,bad]);
}

async function checkNotice(page,selector,lang) {
    const copy=await page.locator(selector).allTextContents();
    assert.equal(copy.length,2);
    for(const label of copy){
        assert.match(label,/Mojang.*Microsoft/);
        assert.ok(label.includes(lang==="ru"?"не одобрен":"approved by"));
    }
}

async function testApp(browser) {
    const page = await browser.newPage({reducedMotion:"reduce"});
    page.setDefaultTimeout(4000);
    page.on("pageerror",e=>failures.push(e.message));
    page.on("console",m=>{if (m.type()==="error") failures.push(m.text().slice(0,140));});
    await page.addInitScript(()=>{
        window.searchCount=0;
        window.fetch=async url=>{
            if (!url.startsWith("https://api.modrinth.com/v2/search?")) throw Error("Unexpected URL");
            window.searchCount++;
            return Response.json({hits:[{slug:"test",title:"<img onerror=invalid>",description:"T".repeat(120)}]});
        };
        const api=new EventTarget();
        let attempts=0;
        api.postMessage=({id,method,args})=>{
            let result={success:true};
            if (method==="get_initial_data") {
                result=++attempts===1 ? {success:false,error:"Test configuration error"} : {
                    cf_enabled:true, settings:{lang:"ru",ram:1024,ram_max:4096,servers:[{name:"X".repeat(70),ip:"localhost"}]},
                    profiles:[{name:"Я".repeat(60),id:"sample",version:"1.20.1",version_id:"test",loader:"Fabric"}],
                    accounts:[{username:"Test_01",uuid:"demo",account_type:"offline"}],active_account:"demo"
                };
            }
            if(method==="set_update_repository") {
                window.repository=args[0];
                result={success:true,repository:args[0]};
            }
            if(method==="check_updates") {
                result=args.length ? {success:true,current:"1.0",version:"1.0",state:"current",online:false} :
                    window.repository ? {success:true,current:"1.0",version:"1.10",state:"newer",online:true} :
                    {success:true,current:"1.0",state:"unconfigured"};
            }
            if(method==="open_updates") window.openedRelease=true;
            if(method==="search_curseforge") result=[{id:"1",slug:"demo",name:"Demo",summary:"Sample"}];
        if(method==="search_curseforge" && window.cfError) {
            result={success:false,error:"cf_key"};
            window.cfError=false;
        }
        if(method==="preview_mod") {
            const enabled=JSON.parse(args[3]).includes("opt");
            result={count:enabled?2:1,bytes:100000,token:"preview",optional:[{title:"Library",id:"opt",selected:enabled}],
                rows:[{title:"Demo",status:"add",detail:"demo.jar"},...(enabled?[{title:"Library",status:"add"}]:[])]};
        }
        if(method==="install_mod_plan") window.lastPlan=args[1];
        if (["get_minecraft_versions","install_build","preview_fps"].includes(method))
                result={success:false,code:"network"};
            setTimeout(()=>api.dispatchEvent(new MessageEvent("message",{data:{id,result}})),5);
        };
        window.chrome ??= {};
        Object.defineProperty(window.chrome,"webview",{value:api,configurable:true});
    });
    await page.goto(url(path.join(appDir,"index.html")));
    await page.waitForSelector(".startup-error");
    assert.equal(await page.locator("main").getAttribute("inert"),"");
    await page.click(".startup-error button");
    await page.waitForSelector("main:not([inert])");
    await page.evaluate(()=>document.fonts.ready);
    const keys=await page.evaluate(()=>{
        const missing=[];
        for(const lang of ["ru","en"]) for(const key of Object.keys(I18N.ru))
            if(!I18N[lang][key]) missing.push(lang+" "+key);
        for(const el of document.querySelectorAll("[data-i18n],[data-i18n-ph],[data-label]"))
            if(!I18N.ru[el.dataset.i18n || el.dataset.i18nPh || el.dataset.label]) missing.push(el.id);
        return missing;
    });
    assert.deepEqual(keys,[]);
    for(const [width,height] of screens) {
        await page.setViewportSize({width,height});
        for(const lang of ["ru","en"]) {
            const tag=lang+" "+width;
            await page.click("#lang");
            await page.click("#lang-"+lang);
            assert.equal(await page.locator("html").getAttribute("lang"),lang);
            assert.equal(await page.locator('[data-i18n="release"]').textContent(),lang==="ru"?"Релиз":"Release");
            await checkNotice(page,'[data-i18n="independent"]',lang);
            for(const tab of [6,7,5,1,3,2,0]) {
                await page.click('.sidebar [data-tab="'+tab+'"]:not(.brand)');
                await page.waitForSelector("#tab-"+tab+".active");
                if(tab===5 && (width===480 || width===1200)) {
                    await page.fill("#update-repo","Example/Test");
                    await page.click("#update-save");
                    await page.waitForSelector("#update-open:visible");
                    assert.ok((await page.innerText("#update-status")).includes("1.10"));
                    await page.click("#update-open");
                    assert.equal(await page.evaluate(()=>window.openedRelease),true);
                    await page.fill("#update-repo","");
                    await page.click("#update-save");
                    await page.waitForSelector("#update-file:visible");
                    await page.setInputFiles("#update-json",path.join(site,"updates.json"));
                    await page.waitForFunction(()=>document.querySelector("#update-status").innerText.includes(t("update_current")));
                    assert.ok(await page.isHidden("#update-open"));
                }
                if(tab===2) {
                    await page.waitForSelector("#mods-list .list-item");
                    assert.ok((await page.locator("#mods-list").innerText()).includes("<img"));
                    assert.equal(await page.locator("#mods-list img").count(),0);
                    if (width===480 || width===1200) {
                        await page.selectOption("#mod-profile",{index:1});
                        await page.evaluate(()=>window.cfError=true);
                        await page.selectOption("#mod-source","curseforge");
                        await page.waitForFunction(()=>document.querySelector("#mods-list").innerText.includes("KrenexMC/CurseForge"));
                        await checkWidth(page,tag+" missing API key");
                        await page.click("#mods-list button");
                        await page.waitForSelector('#mods-list a[href$="/mc-mods/demo"]');
                        await page.click("#mods-list button");
                        assert.equal(await page.evaluate(()=>window.lastPlan || null),null);
                        await page.waitForSelector("#plan-options input:enabled:not(:checked)");
                        await page.check("#plan-options input");
                        await page.waitForSelector("#plan-results .list-item:nth-child(2)");
                        await checkWidth(page,tag+" mod plan");
                        await page.click("#plan-apply");
                        await page.waitForSelector('#plan-results [data-status="done"]');
                        assert.equal(await page.evaluate(()=>window.lastPlan),"preview");
                        await page.evaluate(()=>window.lastPlan=null);
                        await page.keyboard.press("Escape");
                        await page.selectOption("#mod-source","modrinth");
                        await page.selectOption("#mod-profile",{index:0});
                    }
                }
                await checkWidth(page,tag+" tab "+tab);
            }
            await page.click("#new-build");
            await page.waitForSelector("#retry-row:not([hidden])");
            assert.ok(await page.locator("#build-version option").count());
            await checkWidth(page,tag+" offline catalog");
            await page.click("#build-dialog .exit");
            await page.click(".repair-button");
            await checkWidth(page,tag+" repair");
            await page.click("#repair-apply");
            await page.waitForSelector(".toast.error");
            await page.waitForFunction(()=>[...document.querySelectorAll(".toast.error")].some(e=>e.textContent===t("network")));
            await page.click("#fps-build");
            await page.waitForSelector("#fps-dialog[open]");
            await checkWidth(page,tag+" FPS");
            await page.keyboard.press("Escape");
        }
    }
    assert.equal(await page.evaluate(()=>window.searchCount),2,"duplicate Modrinth search");
    console.log("Desktop UI: 4 sizes x 2 languages, 7 tabs, dialogs, retry, update checker and mock catalogs");
    await page.close();
}
async function testSite(browser) {
    const page=await browser.newPage({reducedMotion:"reduce",acceptDownloads:true});
    page.setDefaultTimeout(4500);
    page.on("pageerror",err=>failures.push(err.message));
    await page.route(/^https:\/\//,route=>route.abort());
    for (const [width,height] of [[1440,900],[820,1000],[360,740]]) {
        await page.setViewportSize({width,height});
        await page.goto(url(path.join(site,"index.html"))+"?lang=ru");
        const licenseLink=await page.locator('footer a[href="LICENSE.txt"]').getAttribute("href");
        assert.ok(fs.readFileSync(path.join(site,licenseLink)).equals(fs.readFileSync(path.join(__dirname,"../LICENSE"))));
        const click=selector=>page.locator(selector).click();
        const errors=await page.evaluate(()=>[...document.links].filter(a=>
            a.hash && !document.getElementById(a.hash.slice(1))).map(a=>a.hash));
        assert.deepEqual(errors,[]);
        for (const lang of ["en","ru"]) {
            await click(".language-toggle");
            await click("#languages [lang="+lang+"]");
            assert.equal(await page.locator('[data-t="releaseTitle"]').textContent(),lang==="ru"?"Релиз 1.0":"Release 1.0");
            assert.equal(await page.locator("html").getAttribute("lang"),lang);
            await checkNotice(page,'[data-t="independent"]',lang);
            for(const hash of ["home","features","downloads","news","faq"]) {
                if(await page.locator(".burger").isVisible()) await click(".burger");
                await click('#navigation [href="#'+hash+'"]');
                await page.waitForFunction(h=>location.hash==="#"+h,hash);
            }
            for(const summary of await page.locator("details summary").all()) {
                await summary.click();
                assert.ok(await summary.evaluate(e=>e.parentElement.open));
                await summary.click();
            }
            for (const open of ["#screens",".frame"]) {
                await click(open);
                await page.waitForSelector("#gallery[open]");
                for(const direction of ["next","prev"]) await click("#gallery ."+direction);
                for (const dot of await page.locator("#gallery .dots button:visible").all()) {
                    await dot.click();
                    assert.equal(await dot.getAttribute("aria-pressed"),"true");
                    await page.locator("#full-shot").evaluate(i=>i.decode());
                }
                await click("#gallery .close");
            }
            for(const el of await page.locator("main .slide-controls button:visible").all()) await el.click();
            for(const el of await page.locator('a[href="#home"]:visible:not(.skip),a[href="#downloads"]:visible').all()) {
                await el.click();
                assert.equal(await page.evaluate(()=>location.hash),await el.getAttribute("href"));
            }
            await page.locator(".skip").focus();
            await page.keyboard.press("Enter");
            await page.waitForFunction(()=>location.hash==="#home");
            await checkWidth(page,"Site "+lang+" "+width);
            assert.equal(await page.locator("[download]").count(),2);
            assert.ok(await page.evaluate(()=>[...document.querySelectorAll("[data-t]")].every(el=>el.textContent.trim())));
            for(const a of await page.locator("a[download]").all()) {
                const file=path.join(site,await a.getAttribute("href"));
                assert.equal(path.basename(file),"KrenexMC-Setup.exe");
                assert.ok(fs.existsSync(file));
                const [download]=await Promise.all([page.waitForEvent("download"),a.click()]);
                assert.equal(download.suggestedFilename(),path.basename(file));
                const bytes=fs.readFileSync(await download.path());
                assert.ok(bytes.equals(fs.readFileSync(file)));
                const hash=createHash("sha256").update(bytes).digest("hex");
                assert.equal(await page.locator("#archive-hash").textContent(),hash);
                const manifest=JSON.parse(fs.readFileSync(path.join(site,"updates.json")));
                assert.equal(manifest.sha256,hash);
                assert.equal(manifest.bytes,bytes.length);
                const size=(bytes.length/1e6).toFixed(1);
                const label=lang==="en"?size+" MB":size.replace(".",",")+" МБ";
                assert.deepEqual(await page.locator('[data-t="size"]').allTextContents(),[label,label]);
                await download.delete();
            }
        }
    }
    console.log("Website: 3 sizes x 2 languages, anchors, menus, FAQ, gallery, 12 local downloads");
    await page.close();
}
async function run() {
    const browser=await chromium.launch({channel:"msedge",headless:true});
    try {
        if (process.argv[3]!=="site") await testApp(browser);
        if (process.argv[3]!=="app") await testSite(browser);
        assert.deepEqual(failures,[]);
        console.log("PASS");
    } finally {await browser.close();}
}
run().catch(err=>{console.error(err.message, failures.slice(0,8)); process.exitCode=1;});
