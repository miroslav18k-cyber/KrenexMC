#pragma once
#include "versions.hpp"
#include "account.hpp"

namespace km::game {
inline string metaUrl(const string& loader) {
    return loader=="Fabric" ? "https://meta.fabricmc.net/v2/versions/loader/" :
                               "https://meta.quiltmc.org/v3/versions/loader/";
}
inline std::vector<int> numbers(const string& s) {
    std::istringstream input(s);
    std::vector<int> out;
    for (string part; std::getline(input,part,'.');) {
        if (part.empty() || !std::isdigit((unsigned char)part[0])) break;
        out.push_back(std::stoi(part));
    }
    return out;
}
inline string latest(const string& loader,const string& mc) {
    string latest, fallback;
    auto consider = [&](const string& s,bool stable) {
        if (numbers(s)>numbers(fallback)) fallback=s;
        if (stable && numbers(s)>numbers(latest)) latest=s;
    };
    if (loader=="Fabric" || loader=="Quilt") {
        auto list = getJson(metaUrl(loader)+mc);
        for (auto& item : list) {
            auto& info=item.at("loader");
            auto v=text(info,"version");
            consider(v,info.value("stable",true) && v.find('-')==string::npos);
        }
    } else if (loader=="Forge") {
        string xml=retry([]{return request("https://maven.minecraftforge.net/net/minecraftforge/forge/maven-metadata.xml");});
        string prefix="<version>"+mc+"-";
        for (size_t i=0;(i=xml.find(prefix,i))!=string::npos;) {
            i+=prefix.size();
            consider(xml.substr(i,xml.find('<',i)-i),true);
        }
    } else {
        auto list=getJson("https://maven.neoforged.net/api/maven/versions/releases/net/neoforged/neoforge");
        auto parts=numbers(mc);
        string prefix=parts.at(0)==1 ? std::to_string(parts.at(1))+"."+
            std::to_string(parts.size()>2?parts[2]:0)+"." : mc+".";
        for (auto& item:list.at("versions")) {
            string v=item.get<string>();
            if (v.starts_with(prefix)) consider(v,v.find("beta")==string::npos);
        }
    }
    if (latest.empty()) latest=fallback;
    require(!latest.empty(),loader+" не поддерживает Minecraft "+mc+".");
    return identifier(latest);
}
inline string installedId(const string& loader,const string& mc,const string& pin) {
    if (loader=="Vanilla") return mc;
    if (loader=="NeoForge") return "neoforge-"+pin;
    if (loader=="Forge") return mc+"-forge-"+pin;
    return lower(loader)+"-loader-"+pin+"-"+mc;
}
inline void installLoader(const string& loader,const string& mc,const string& pin,const string& id,
                          const Path& root,const Path& java) {
    auto target=metadata(root,id);
    if (loader=="Fabric" || loader=="Quilt") {
        auto data=getJson(metaUrl(loader)+mc+"/"+pin+"/profile/json");
        require(text(data,"id")==id && text(data,"inheritsFrom")==mc && data.contains("libraries"),
                "Профиль загрузчика не соответствует сборке.");
        writeFile(target,data.dump(2));
        return;
    }
    bool forge=loader=="Forge";
    string v=forge ? mc+"-"+pin : pin;
    string prefix=forge ? "https://maven.minecraftforge.net/net/minecraftforge/forge/" :
                         "https://maven.neoforged.net/releases/net/neoforged/neoforge/";
    string filename=lower(loader)+"-"+v+"-installer.jar";
    string url=prefix+v+"/"+filename;
    string digest=trim(retry([&]{return request(url+".sha1");}));
    require(digest.size()==40,"Не удалось проверить установщик "+loader+".");
    auto installer=child(root,"installers/"+filename);
    File{url,installer,digest,0,true}.install();
    auto profiles=child(root,"launcher_profiles.json");
    if (!fs::exists(profiles)) writeFile(profiles,R"({"profiles":{},"version":3})");
    auto result=run(java,{"-jar",str(installer),forge?"--installClient":"--install-client",str(root)},
                    installer.parent_path(),root.parent_path()/"logs"/"installer.log");
    require(result.code==0 && fs::is_regular_file(target),
            "Не удалось установить "+loader+". Подробности в installer.log.");
}

struct Ready {
    Json profile;
    Json data;
    Path java, directory, natives, logConfig;
    string classpath;
};
inline Ready prepare(Json p,const Path& root,bool repair,const Report& report) {
    auto mc=version(text(p,"version"));
    auto loader=text(p,"loader");
    require(loaders.contains(loader),"Неизвестный загрузчик.");
    auto dir=instance(root,p);
    fs::create_directories(dir);
    report(repair?"repairing":"install",0,0);
    auto base=vanilla(root,mc,repair);
    auto java=ensureJava(base,root,report,repair);
    string pin=text(p,"loader_version");
    if (loader!="Vanilla") {
        report("loader",0,0);
        pin=pin.empty()?latest(loader,mc):identifier(pin);
    }
    auto id=installedId(loader,mc,pin);
    auto client=artifact(base.at("downloads").at("client"),child(root,"versions/"+mc+"/"+mc+".jar"),true);
    require(client.digest.size()==40,"Не удалось проверить версию Minecraft.");
    bool full = repair || text(p,"version_id")!=id || !fs::exists(client.dest);
    client.install();
    Json data=base;
    if (loader!="Vanilla") {
        auto meta=metadata(root,id);
        if (!fs::exists(meta) || repair) {
            installLoader(loader,mc,pin,id,root,java);
            full=true;
        }
        auto overlay=readJson(meta);
        require(text(overlay,"id")==id && text(overlay,"inheritsFrom")==mc,
                "Описание загрузчика повреждено. Нажмите «Починить сборку».");
        data=merged(base,overlay);
    }
    auto libs=libraries(root,data);
    auto natives=child(root,"versions/"+id+"/natives");
    fs::create_directories(natives);
    installBatch(libs.files,"libraries",report);
    for (auto& jar:libs.extract) Archive(jar).extractNatives(natives);
    if (full || (data.contains("assetIndex") &&
            !fs::exists(child(root,"assets/indexes/"+identifier(text(data,"assets"))+".json"))))
        assets(data,root,report);
    Path logging;
    if (data.contains("logging") && data.at("logging").contains("client")) {
        const auto& file=data.at("logging").at("client").at("file");
        logging=child(root,"assets/log_configs/"+safeName(text(file,"id")));
        artifact(file,logging).install();
    }
    report("verify",0,0);
    Path jar=client.dest;
    if (data.contains("jar")) {
        string other=identifier(text(data,"jar"));
        jar=child(root,"versions/"+other+"/"+other+".jar");
    }
    require(fs::is_regular_file(jar),"Отсутствует JAR клиента Minecraft.");
    { Archive verify(jar); }
    libs.classpath+=str(jar);
    p["version_id"]=id;
    p["loader_version"]=pin.empty()?Json(nullptr):Json(pin);
    return {p,data,java,dir,natives,logging,libs.classpath};
}

inline Strings arguments(const Ready& g,const Path& root,const Json& account,const string& token,
                         int ram,const string& server,const Path& agent) {
    string mc=text(g.profile,"version");
    bool quick=!server.empty() && numbers(mc)>=std::vector<int>{1,20};
    std::map<string,string> variables{
        {"natives_directory",str(g.natives)},{"launcher_name","KrenexMC"},{"launcher_version","1.0"},
        {"classpath",g.classpath},{"auth_player_name",text(account,"username")},{"version_name",text(g.data,"id")},
        {"game_directory",str(g.directory)},{"assets_root",str(root/"assets")},{"assets_index_name",text(g.data,"assets")},
        {"auth_uuid",text(account,"uuid")},{"auth_access_token",token},{"auth_session",token},{"user_type","msa"},
        {"version_type",text(g.data,"type","release")},{"user_properties","{}"},{"library_directory",str(root/"libraries")},
        {"classpath_separator",";"},{"game_assets",str(root/"assets"/"virtual"/"legacy")},
        {"quickPlayMultiplayer",server},{"path",str(g.logConfig)}
    };
    auto expand=[&](string value){
        for (auto& [k,v]:variables) replaceAll(value,"${"+k+"}",v);
        return value;
    };
    Strings out;
    if (!agent.empty()) out.push_back("-javaagent:"+str(agent)+"=ely.by");
    out.push_back("-Xms"+std::to_string(std::min(ram,512))+"M");
    out.push_back("-Xmx"+std::to_string(ram)+"M");
    out.push_back("-Dlog4j2.formatMsgNoLookups=true");
    auto append=[&](const Json& list) {
        for (auto& part:list) {
            if (part.is_string()) {
                auto value=part.get<string>();
                if (value=="${clientid}" || value=="${auth_xuid}") {
                    if (!out.empty() && (out.back()=="--clientId" || out.back()=="--xuid")) out.pop_back();
                } else out.push_back(expand(value));
            } else if (allowed(part,quick)) {
                auto& v=part.at("value");
                if (v.is_array()) for (auto& a:v) out.push_back(expand(a.get<string>()));
                else out.push_back(expand(v.get<string>()));
            }
        }
    };
    auto args=g.data.value("arguments",Json::object());
    if (args.contains("jvm")) append(args.at("jvm"));
    if (std::find(out.begin(),out.end(),"-cp")==out.end()) {
        out.push_back("-Djava.library.path="+str(g.natives));
        out.push_back("-cp"); out.push_back(g.classpath);
    }
    if (!g.logConfig.empty()) out.push_back(expand(text(g.data.at("logging").at("client"),"argument")));
    out.push_back(g.data.at("mainClass").get<string>());
    if (g.data.contains("minecraftArguments")) {
        std::istringstream old(text(g.data,"minecraftArguments"));
        for (string arg; old>>arg;) out.push_back(expand(arg));
    } else append(args.at("game"));
    if (!server.empty() && !quick) {
        auto i=server.find(':');
        out.insert(out.end(),{"--server",server.substr(0,i)});
        if (i!=string::npos) out.insert(out.end(),{"--port",server.substr(i+1)});
    }
    return out;
}
} // namespace km::game
