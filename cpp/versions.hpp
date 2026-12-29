#pragma once
#include "network.hpp"
#include "process.hpp"

namespace km::game {
const Set loaders{"Vanilla","Fabric","Forge","NeoForge","Quilt"};
const string versionsUrl = "https://piston-meta.mojang.com/mc/game/version_manifest_v2.json";
const string runtimeUrl = "https://launchermeta.mojang.com/v1/products/java-runtime/2ec0cc96c44e5a76b9c8b7c39df7210883d12871/all.json";
inline string version(const string& s) {
    static const std::regex pattern(R"(\d{1,3}\.\d{1,3}(\.\d{1,3})?)");
    require(std::regex_match(s,pattern),"Укажите версию Minecraft из каталога.");
    return s;
}
inline Path instance(const Path& root, const Json& profile) {
    auto id = text(profile,"id");
    static const std::regex valid("[0-9a-f]{32}");
    require(std::regex_match(id,valid),"Некорректный идентификатор сборки.");
    return child(root,"profiles/"+id);
}
inline Path metadata(const Path& root, const string& id) {
    return child(root,"versions/"+identifier(id)+"/"+id+".json");
}
inline Json versionCatalog() {
    using Clock=std::chrono::steady_clock;
    static std::mutex lock;
    static Json data;
    static Clock::time_point expires{};
    std::lock_guard guard(lock);
    if (Clock::now()>=expires) {
        auto fresh=Json::parse(request(versionsUrl));
        require(fresh.at("versions").is_array() && !fresh.at("versions").empty(),"Каталог версий пуст.");
        data=std::move(fresh);
        expires=Clock::now()+std::chrono::minutes(10);
    }
    return data;
}
inline Strings releases() {
    auto manifest = versionCatalog();
    Strings ids;
    for (auto& v : manifest.at("versions"))
        if (text(v,"type")=="release") ids.push_back(text(v,"id"));
    require(!ids.empty(),"Каталог версий пуст.");
    return ids;
}
inline Json vanilla(const Path& root, const string& mc, bool repair) {
    auto path = metadata(root,version(mc));
    if (repair || !fs::exists(path)) {
        auto manifest = versionCatalog();
        const auto& versions = manifest.at("versions");
        auto item = std::find_if(versions.begin(),versions.end(),[&](const Json& v){ return text(v,"id")==mc; });
        require(item != versions.end() && text(*item,"sha1").size()==40,"Версия не найдена в каталоге Mojang.");
        artifact(*item,path).install();
    }
    auto data = readJson(path);
    require(text(data,"id")==mc && data.contains("downloads"),"Проверьте файлы версии Minecraft.");
    return data;
}

inline int javaMajor(const Path& java) {
    if (!fs::is_regular_file(java)) return 0;
    try {
        auto result = run(java,{"-version"},java.parent_path());
        static const std::regex ver(R"rx(version "(?:1\.)?(\d+))rx");
        std::smatch m;
        if (result.code==0 && std::regex_search(result.output,m,ver)) return std::stoi(m[1].str());
    } catch (const Error&) {}
    return 0;
}
inline bool javaMatches(const Path& java, const Path& manifest) {
    if (!fs::is_regular_file(java) || !fs::is_regular_file(manifest)) return false;
    try {
        auto data=readJson(manifest);
        const auto& raw=data.at("files").at("bin/java.exe").at("downloads").at("raw");
        return artifact(raw,java).valid();
    } catch(const Json::exception&) { return false; }
      catch(const Error&) { return false; }
}
inline Path ensureJava(const Json& data, const Path& root, const Report& report, bool verify = false) {
    report("java",0,0);
    auto info = data.value("javaVersion",Json::object());
    string name = identifier(text(info,"component","jre-legacy"));
    int major = info.value("majorVersion",8);
    auto base = child(root,"runtime/"+name+"/windows-x64");
    auto dir = child(base,name);
    auto java = child(dir,"bin/java.exe");
    auto index = child(base,"manifest.json");
    if (!verify && javaMatches(java,index) && javaMajor(java)==major) return java;
    auto all = getJson(runtimeUrl);
    const auto& versions = all.at("windows-x64").at(name);
    require(!versions.empty(),"Нет подходящей Java для Windows x64.");
    const auto& meta = versions.at(0);
    artifact(meta.at("manifest"),index).install();
    auto contents = readJson(index);
    require(contents.at("files").contains("bin/java.exe"),"В манифесте Java нет исполняемого файла.");
    std::vector<File> files;
    for (const auto& [relative,entry] : contents.at("files").items()) {
        auto dest = child(dir,relative);
        if (text(entry,"type")=="directory") fs::create_directories(dest);
        else if (text(entry,"type")=="file") {
            auto f = artifact(entry.at("downloads").at("raw"),dest);
            require(f.digest.size()==40,"Нет контрольной суммы компонента Java.");
            files.push_back(f);
        }
    }
    installBatch(files,"java",report);
    require(javaMatches(java,index) && javaMajor(java)==major,"Не удалось запустить Java "+std::to_string(major)+".");
    writeFile(base/".version",text(meta.at("version"),"name"));
    return java;
}

inline bool allowed(const Json& item, bool quick = false) {
    if (!item.contains("rules")) return true;
    bool result = false;
    for (auto& rule : item.at("rules")) {
        if (rule.contains("os")) {
            auto& os = rule.at("os");
            if (text(os,"name","windows")!="windows") continue;
            auto arch = text(os,"arch","x86_64");
            if (arch!="x86_64" && arch!="amd64" && arch!="x64") continue;
            if (os.contains("version") && !std::regex_search("10.0",std::regex(text(os,"version")))) continue;
        }
        bool match = true;
        if (rule.contains("features")) for (auto& [key,flag] : rule.at("features").items()) {
            bool value = key=="is_quick_play_multiplayer" && quick;
            if (flag!=value) match=false;
        }
        if (match) result = text(rule,"action")=="allow";
    }
    return result;
}
inline string mavenPath(const string& coordinate) {
    string name=coordinate, ext="jar";
    auto at=name.find('@');
    if (at!=string::npos) { ext=identifier(name.substr(at+1)); name.resize(at); }
    std::istringstream input(name);
    Strings parts;
    for (string part; std::getline(input,part,':');) parts.push_back(identifier(part));
    require(parts.size()>=3,"Некорректное имя библиотеки.");
    replaceAll(parts[0],".","/");
    string file=parts[1]+"-"+parts[2];
    for (size_t i=3;i<parts.size();++i) file+="-"+parts[i];
    return parts[0]+"/"+parts[1]+"/"+parts[2]+"/"+file+"."+ext;
}

inline Json merged(Json base, const Json& loader) {
    // A loader can override the version of a library and append game/JVM arguments.
    Json libs = loader.at("libraries");
    Set replaced;
    auto key = [](string name){ return name.substr(0,name.find(':',name.find(':')+1)); };
    for (auto& lib : libs) replaced.insert(key(text(lib,"name")));
    for (auto& lib : base.at("libraries"))
        if (!replaced.contains(key(text(lib,"name")))) libs.push_back(lib);
    base["libraries"] = std::move(libs);
    for (auto& [k,v] : loader.items()) {
        if (k=="libraries") continue;
        if (k=="arguments") {
            for (auto& [kind,values] : v.items())
                for (auto& a : values) base[k][kind].push_back(a);
        } else base[k]=v;
    }
    return base;
}

struct Libraries {
    std::vector<File> files;
    std::vector<Path> extract;
    string classpath;
};
inline Libraries libraries(const Path& root,const Json& data) {
    Libraries out;
    Set seen;
    auto append = [&](File file) {
        auto path = str(file.dest);
        if (!seen.insert(lower(path)).second) return;
        out.files.push_back(file);
        out.classpath += path + ";";
    };
    for (const auto& lib : data.at("libraries")) {
        if (!allowed(lib)) continue;
        const auto downloads = lib.value("downloads",Json::object());
        if (downloads.contains("artifact")) {
            auto& info = downloads.at("artifact");
            auto path = text(info,"path",mavenPath(text(lib,"name")));
            append(artifact(info, child(root,"libraries/"+path),true));
        } else if (!downloads.contains("classifiers")) {
            string path = mavenPath(text(lib,"name"));
            string url = text(lib,"url","https://libraries.minecraft.net/");
            if (!url.ends_with("/")) url+="/";
            append({url+path,child(root,"libraries/"+path),text(lib,"sha1"),lib.value("size",uint64_t(0)),true});
        }
        if (lib.contains("natives") && lib.at("natives").contains("windows")) {
            string classifier = text(lib.at("natives"),"windows");
            replaceAll(classifier,"${arch}","64");
            const auto& info = downloads.at("classifiers").at(classifier);
            auto dest=child(root,"libraries/"+text(info,"path"));
            append(artifact(info,dest,true));
            out.extract.push_back(dest);
        }
    }
    return out;
}

inline void assets(const Json& data, const Path& root, const Report& report) {
    if (!data.contains("assetIndex")) return;
    report("assets",0,0);
    string name = identifier(text(data,"assets"));
    auto index = child(root,"assets/indexes/"+name+".json");
    artifact(data.at("assetIndex"),index).install();
    auto list = readJson(index);
    std::vector<File> files;
    Set seen;
    for (auto& entry : list.at("objects")) {
        string sha=text(entry,"hash");
        require(sha.size()==40 && sha.find_first_not_of("0123456789abcdef")==string::npos,
                "Неверная запись в индексе ресурсов.");
        if (!seen.insert(sha).second) continue;
        string rel=sha.substr(0,2)+"/"+sha;
        files.push_back({"https://resources.download.minecraft.net/"+rel,child(root,"assets/objects/"+rel),
                         sha,entry.at("size").get<uint64_t>()});
    }
    installBatch(files,"assets",report);
    if (list.value("virtual",false)) for (auto& [path,entry] : list.at("objects").items()) {
        string sha = text(entry,"hash");
        auto target = child(root,"assets/virtual/"+name+"/"+path);
        if (!fs::exists(target)) {
            fs::create_directories(target.parent_path());
            fs::copy_file(child(root,"assets/objects/"+sha.substr(0,2)+"/"+sha),target);
        }
    }
}
} // namespace km::game
