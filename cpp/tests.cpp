#define KRENEX_TESTS
#include "launcher.hpp"
#include <iostream>

using namespace km;

static Json call(Launcher& api, string action, Json args = Json::array()) {
    auto result=api.invoke(action,args);
    if (result.is_object() && !result.value("success",true)) throw Error(text(result,"error"));
    return result;
}

#include "dependency-tests.hpp"

static void downloadTests(const Path& base) {
    auto target=base/"candidate.bin";
    writeFile(target,"good");
    const auto hash=fileHash(target,64);
    File file{"https://example.invalid/file",target,hash,4};
    int requests=0;
    fakeResponse=[&](auto&,auto&){ ++requests; return string("fail"); };
    require(!file.install() && !requests,"Existing verified file redownloaded");
    writeFile(target,"orig");
    auto original=fileHash(target);
    auto rejects=[&](auto action) {
        try { action(); } catch(const Error&) { return true; }
        return false;
    };
    require(rejects([&]{file.install();}) && fileHash(target)==original,"Wrong digest replaced good file");
    require(rejects([&]{file.install(false);}) && fileHash(target)==original,"No-replace guard");
    fakeResponse=[](auto&,auto&){return string("too long");};
    require(rejects([&]{file.install();}) && fileHash(target)==original,"Size limit ignored");
    requests=0;
    fakeResponse=[&](auto&,auto&)->string{if (++requests<3) throw HttpError(503); return "good";};
    require(file.install() && requests==3 && file.valid(),"Transient recovery");
    file.archive=true;
    require(!file.valid() && rejects([&]{file.install();}),"Invalid zip with correct digest");
    require(rejects([]{httpsHost("http://example.invalid/file");}),"Unencrypted transport");
    require(rejects([]{verifyDigest(string(40,'x'));}),"Malformed checksum");
    auto index=base/"manifest.json";
    Json java;
    java["files"]["bin/java.exe"]["downloads"]["raw"]={{"sha1",fileHash(target)},{"size",4}};
    writeFile(index,java.dump());
    require(game::javaMatches(target,index),"Runtime checksum");
    writeFile(target,"evil");
    require(!game::javaMatches(target,index),"Damaged Java accepted");
    for (auto& entry:fs::directory_iterator(base)) require(entry.path().extension()!=L".part","Orphan download");
    requests=0;
    fakeResponse=[&](auto&,auto&)->string{++requests;throw HttpError(0);};
    Launcher api(base/"offline");
    call(api,"get_initial_data");
    auto error=api.invoke("get_minecraft_versions");
    require(text(error,"code")=="network" && requests==1,"Offline error");
    call(api,"create_build",{"Local","1.20.1","Fabric"});
    auto failed=api.invoke("install_build",{"Local"});
    require(text(failed,"code")=="network" && api.activity.get().is_null(),"Failed install busy");
    call(api,"save_settings",{"1024","en"});
    requests=0;
    fakeResponse=[&](auto&,auto&){++requests;return string(R"({"versions":[{"type":"release","id":"1.20.1"}]})");};
    require(game::releases()==Strings{"1.20.1"} && game::releases().size()==1 && requests==1,"Catalog cache");
    fakeResponse={};
    std::cout<<"PASS offline, cache, busy state, HTTP retry, hash, ZIP, limits, atomic download\n";
}
static void modTests(const Path& base) {
    // A ZIP with metadata only, no executable code.
    std::string metadata=R"({"id":"fixture","version":"1.0"})";
    mz_zip_archive zip{};
    void* bytes=nullptr;
    size_t length=0;
    require(mz_zip_writer_init_heap(&zip,0,0) && mz_zip_writer_add_mem(&zip,"fabric.mod.json",
            metadata.data(),metadata.size(),0) && mz_zip_writer_finalize_heap_archive(&zip,&bytes,&length),
            "ZIP fixture");
    mz_zip_writer_end(&zip);
    std::string payload(static_cast<char*>(bytes),length);
    mz_free(bytes);
    Digest sum(BCRYPT_SHA512_ALGORITHM);
    sum.add(payload.data(),payload.size());
    const auto sha=sum.finish();
    const string url="https://cdn.modrinth.com/data/test/fixture.jar";
    Json release={{"project_id","fixture"},{"id","example"},{"version_type","release"},
        {"loaders",Json::array({"fabric"})},{"game_versions",Json::array({"1.20.1"})},
        {"dependencies",Json::array()},{"files",Json::array({{{"filename","fixture.jar"},
        {"url",url},{"size",length},{"hashes",{{"sha512",sha}}}}})}};
    fakeResponse=[&](const string& request,const string&)->string{
        if (request==url) return payload;
        if (request.starts_with(mods::api+"/project/fixture/version?")) return Json::array({release}).dump();
        if (request.starts_with(mods::api+"/project/")) return "[]";
        throw Error("Unmocked address");
    };
    Launcher api(base);
    call(api,"get_initial_data");
    auto p=call(api,"create_build",{"Test","1.20.1","Fabric"}).at("profile");
    auto preview=call(api,"preview_fps",{"Test"});
    call(api,"create_build",{"Test","1.20.2","Fabric","Test"});
    require(!api.invoke("install_fps",{"Test",preview.at("token")}).at("success"),"Stale FPS version");
    call(api,"create_build",{"Test","1.20.1","Fabric","Test"});
    call(api,"download_mod",{"fixture","Test","fabric"});
    auto dest=game::instance(base/"game",p)/"mods"/"fixture.jar";
    require(fileHash(dest,128)==sha && mods::ids(dest).contains("fixture"),"Mod checksum or metadata");
    require(call(api,"list_profile_mods",{"Test"}).size()==1,"Mod list");
    writeFile(dest,"user file");
    require(!api.invoke("download_mod",{"fixture","Test","fabric"}).at("success") && fs::file_size(dest)==9,
            "Existing mod overwritten");
    fakeResponse={};
    std::cout<<"PASS mock Modrinth, SHA-512, existing mod, stale FPS plan, metadata\n";
}

static void persistenceTests(const Path& base) {
    const auto file=base/"launcher.json";
    const auto worldId=uniqueId();
    const auto accountId=uniqueId();
    const Json secret={{"clientToken",uniqueId()},{"accessToken",uniqueId()}};
    const auto encrypted=ely::protect(secret);
    Json data={{"schema",1},{"active_account",accountId},
        {"settings",{{"ram",1536},{"lang","en"},{"servers",Json::array()},{"private","hidden"}}},
        {"accounts",Json::array({{{"account_type","Ely.by"},{"uuid",accountId},{"username","Synthetic"},{"session",encrypted}}})},
        {"profiles",Json::array({{{"name","Мир"},{"loader","Fabric"},{"id",worldId},{"version","1.20.1"},{"private","hidden"}}})}};
    writeFile(file,data.dump(2));
    Launcher migrated(base);
    auto publicData=call(migrated,"get_initial_data",Json::array({Json{{"ram",512}}}));
    require(publicData.at("settings").at("ram")==1536 && publicData.at("profiles")[0].at("id")==worldId,"Schema 1 import");
    require(publicData.dump().find(encrypted)==string::npos && publicData.dump().find("hidden")==string::npos,"Private fields");
    require(ely::decrypt(data.at("accounts")[0])==secret,"Synthetic session");
    bool refused=false;
    try { ely::decrypt({{"session",encrypted.substr(0,12)}}); } catch(const Error&) {refused=true;}
    require(refused,"Damaged session");
    for(auto invalid:{"512x","-1","9999999999999","511","1.5"})
        require(!migrated.invoke("save_settings",{invalid,"en"}).at("success"),"Strict RAM validation");
    require(!accepts("save_settings",Json::array({true,"ru"})) && !accepts("unknown",Json::array()) &&
            !accepts("delete_build",Json::array({nullptr})) && !accepts("toggle_fullscreen",Json::array({1})),"Bridge contract");
    require(readJson(file)==data,"Invalid changes persisted");
    Handle reader(CreateFileW(file.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,0,nullptr));
    require(bool(reader),"Lock test setup");
    std::jthread release([&]{ Sleep(65); reader.reset(); });
    call(migrated,"save_settings",{"1024","ru"});
    release.join();
    auto updated=readJson(file);
    require(updated.at("accounts")==data.at("accounts") && updated.at("profiles")==data.at("profiles"),"Migration preservation");
    updated["external"]=true;
    writeFile(file,updated.dump());
    require(!migrated.invoke("delete_build",{"Мир"}).at("success") && readJson(file)==updated,"External edit overwritten");
    for(auto broken:{string("{"),string("{\"schema\":2}"),string("{\"schema\":1}")}) {
        writeFile(file,broken);
        Launcher reload(base);
        require(!reload.invoke("get_initial_data").at("success") && fs::file_size(file)==broken.size(),"Invalid file replaced");
    }
    Launcher old(base/"legacy");
    auto imported=call(old,"get_initial_data",Json::array({Json{{"lang","en"},{"ram","1024"},
        {"accounts",Json::array({{{"username","Local"},{"uuid","legacy"}}})},{"active_account","legacy"}}}));
    require(imported.at("active_account")==offlineId("Local"),"Legacy selection");
    require(logText("Authorization: example")=="[hidden]" && logText("x\nfake")=="x fake","Log sanitation");
    std::cout<<"PASS schema 1, legacy, private data, bridge, bad input, external changes, logging\n";
}
static void offlineTests(const Path& base) {
    Launcher api(base);
    Json original=call(api,"get_initial_data");
    require(original.at("profiles").empty(),"Unexpected profile");
    require(offlineId("Local")=="dfb82b93af2930b2b961e2e7cc05b764","UUID");
    auto account=call(api,"add_account_offline",{"Local"}).at("account");
    require(account.at("uuid")==offlineId("Local"),"Active account");
    Json tokens={{"accessToken","test"},{"clientToken","temporary"}};
    require(ely::decrypt({{"session",ely::protect(tokens)}})==tokens,"DPAPI");
    call(api,"add_server",{"Local","localhost:25565"});
    call(api,"save_settings",{"1024","en"});
    auto p=call(api,"create_build",{"Тест","1.20.1","Fabric",nullptr}).at("profile");
    auto folder=game::instance(base/"game",p);
    writeFile(folder/"saves"/"Test"/"level.dat","world");
    auto rename=call(api,"create_build",{"Тест 2","1.20.1","Fabric","Тест"}).at("profile");
    require(rename.at("id")==p.at("id"),"Rename");
    require(!api.invoke("create_build",{"Other","1.21.1","Fabric","Тест 2"}).at("success"),"Game version lock");
    require(!api.invoke("create_build",{"Bad","../x","Forge"}).at("success"),"Validation");
    require(!api.invoke("install_fps",{"Тест 2","wrong"}).at("success"),"Stale plan");
    auto result=call(api,"get_initial_data");
    require(result.at("settings").at("ram")==1024 && result.at("settings").at("lang")=="en","Settings");
    require(result.at("accounts").size()==1 && !result.at("accounts")[0].contains("session"),"Private credentials");
    call(api,"delete_build",{"Тест 2"});
    require(readJson(base/"launcher.json").at("removed_profiles")[0].at("id")==p.at("id"),"Profile recovery");
    call(api,"remove_server",{"localhost:25565"});
    call(api,"remove_account",{account.at("uuid")});
    Launcher reload(base);
    auto data=call(reload,"get_initial_data");
    require(data.at("profiles").empty() && data.at("accounts").empty() &&
            data.at("settings").at("servers").empty(),"Persistence");
    require(fs::is_regular_file(folder/"saves"/"Test"/"level.dat"),"User saves lost");
    require(game::mavenPath("org.lwjgl:lwjgl:3.3.2:natives-windows")==
            "org/lwjgl/lwjgl/3.3.2/lwjgl-3.3.2-natives-windows.jar","Maven classifier");
    require(game::installedId("NeoForge","1.20.2","20.2.3")=="neoforge-20.2.3","NeoForge");
    bool refused=false;
    try { child(base,"../../out"); } catch (const Error&) { refused=true; }
    require(refused,"Path traversal");
    require(quoteArg("C:\\Program Files\\") == L"\"C:\\Program Files\\\\\"","Windows quoting");
    std::cout<<"PASS settings, profile, servers, validation, UUID, DPAPI, save preservation, paths and quoting\n";
}

// Optional integration test. Only use an isolated copy with a synthetic profile.
static void copiedProfile(const Path& base) {
    Launcher api(base);
    auto state=call(api,"get_initial_data");
    auto p=state.at("profiles").at(0);
    require(text(p,"name")=="Тест Fabric" && state.at("accounts").empty(),"Expected isolated test copy");
    auto g=game::prepare(p,base/"game",false,[](auto,int,int){});
    auto args=game::arguments(g,base/"game",offline("Local"),"0",1024,"localhost:25565",{});
    require(std::find(args.begin(),args.end(),"-Xmx1024M")!=args.end(),"Memory");
    require(std::find(args.begin(),args.end(),"--quickPlayMultiplayer")!=args.end(),"Quick play");
    for (auto& s:args) require(s.find("$" "{")==string::npos,"Unresolved Java argument");
    auto mods=call(api,"list_profile_mods",{p.at("name")});
    std::cout<<"PASS installed profile, Java, arguments, "<<mods.size()<<" mods\n"<<std::flush;
    fakeResponse=[](const string& url,const string&)->string {
        require(url.starts_with(mods::api+"/project/"),"Unexpected service in FPS test");
        return "[]";
    };
    auto preview=call(api,"preview_fps",{p.at("name")});
    std::cout<<"PASS Modrinth preset: "<<preview.at("rows").size()<<" rows\n";
}

static void updateTests(const Path& base) {
    Launcher app(base);
    require(call(app,"check_updates").at("state")=="unconfigured","unexpected update source");
    Json data={{"product","KrenexMC"},{"platform","windows-x64"},{"schema",1},
               {"version",updates::current},{"sha256",string(64,'a')}};
    require(call(app,"check_updates",{data.dump()}).at("state")=="current","version equality");
    require(updates::parse("1.10")>updates::parse("1.9.99") &&
            updates::parse("1.0.0.0")==updates::parse("1.0"),"numeric comparison");
    data["version"]="0.9";
    writeFile(base/"updates.json",data.dump());
    require(call(app,"check_updates").at("state")=="older","downgrade");
    data["version"]="1.2.0";
    data["url"]="file:///ignore.exe";
    auto source=base/"update-source.txt";
    writeFile(source,"http://example.invalid");
    require(!app.invoke("check_updates").at("success"),"insecure update source");
    writeFile(source,"https://example.invalid/releases");
    fakeResponse=[&](const string& url,const string& body) {
        require(url=="https://example.invalid/releases/updates.json" && body.empty(),"update origin");
        return data.dump();
    };
    auto result=call(app,"check_updates");
    require(result.at("state")=="newer" && result.at("online") && !result.contains("url"),"manifest");
    for(auto bad:{"-2.0","1.0-beta","1.","1..0","2.0.0.0.1","65536.1"}) {
        data["version"]=bad;
        require(!app.invoke("check_updates",{data.dump()}).at("success"),"bad version");
    }
    require(!app.invoke("set_update_repository",{"http://malformed/owner/path"}).at("success"),"bad owner");
    require(call(app,"set_update_repository",{"Example/Test"}).at("repository")=="Example/Test","save owner");
    require(updates::configured(base)=="Example/Test","read owner");
    Json release={{"tag_name","v2.0"},{"draft",false},{"prerelease",false},{"assets",Json::array()}};
    fakeResponse=[&](const string& url,const string&) {
        require(url=="https://api.github.com/repos/Example/Test/releases/latest","GitHub API path");
        return release.dump();
    };
    require(!app.invoke("check_updates").at("success"),"no asset");
    release["assets"].push_back({{"name","KrenexMC-Setup.exe"},{"state","uploaded"}});
    require(call(app,"check_updates").at("state")=="newer","GitHub release");
    release["prerelease"]=true;
    require(!app.invoke("check_updates").at("success"),"prerelease");
    fakeResponse=[](const string&,const string&)->string{throw HttpError(0);};
    require(text(app.invoke("check_updates"),"code")=="network","offline update");
    fakeResponse={};
    std::cout<<"PASS updates: local, HTTPS, GitHub, version ordering, missing EXE, offline, invalid input\n";
}

int main(int argc,char** argv) {
    const auto temp=fs::temp_directory_path()/("KrenexMC-test-"+uniqueId());
    try {
        require(fs::create_directory(temp),"Expected new temporary directory");
        persistenceTests(temp/"migration");
        offlineTests(temp);
        downloadTests(temp/"network");
        modTests(temp/"mods");
        dependencyTests(temp/"resolution");
        updateTests(temp/"updater");
        fs::remove_all(temp);
        if (argc==2) copiedProfile(fs::absolute(argv[1]));
        return 0;
    } catch (const std::exception& e) {
        std::cerr<<"FAIL "<<e.what()<<'\n';
        return 1;
    }
}
