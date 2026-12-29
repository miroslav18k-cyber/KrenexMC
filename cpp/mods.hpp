#pragma once
#include "network.hpp"

namespace km::mods {
const string api = "https://api.modrinth.com/v2";
using Snapshot = std::map<string, std::pair<uintmax_t,fs::file_time_type>>;

inline Snapshot snapshot(const Path& dir) {
    checkPath(dir);
    Snapshot files;
    if (fs::exists(dir)) for (auto& f : fs::directory_iterator(dir)) {
        if (f.is_regular_file() && lower(str(f.path().extension()))==".jar") {
            checkPath(f.path());
            files[str(f.path().filename())] = {f.file_size(), f.last_write_time()};
        }
    }
    return files;
}
inline Set ids(const Path& jar, const string& original = "") {
    Set found;
    try {
        Archive zip(jar);
        for (auto file : {"fabric.mod.json","quilt.mod.json"}) {
            auto meta = zip.read(file);
            if (!meta) continue;
            Json data = Json::parse(*meta, nullptr, false);
            auto id = text(data.contains("quilt_loader") ? data.at("quilt_loader") : data, "id");
            if (!id.empty()) found.insert(lower(id));
        }
        for (auto file : {"META-INF/mods.toml","META-INF/neoforge.mods.toml"}) {
            auto meta = zip.read(file);
            if (!meta) continue;
            std::istringstream lines(*meta);
            string line;
            bool mod = false;
            static const std::regex key(R"rx(^modId\s*=\s*['"]([a-zA-Z0-9_-]+)['"])rx");
            while (std::getline(lines, line)) {
                line = trim(line);
                if (line.starts_with("[")) mod = line.starts_with("[[mods]]");
                std::smatch m;
                if (mod && std::regex_search(line,m,key)) found.insert(lower(m[1].str()));
            }
        }
    } catch (const Error&) { /* Some older mods only have a filename. */ }
    if (found.empty()) {
        auto name = lower(str((original.empty()?jar:Path(wide(original))).stem()));
        found.insert(name.starts_with("fabric-api") ? "fabric-api" : name.substr(0,name.find_first_of("-_.+")));
    }
    return found;
}

inline Json releases(const string& project, const string& mc, const string& loader) {
    return getJson(api + "/project/" + identifier(project) + "/version?loaders=" +
        encode(Json::array({loader}).dump()) + "&game_versions=" + encode(Json::array({mc}).dump()));
}
inline bool supports(const Json& item, const string& mc, const string& loader) {
    auto contains = [](const Json& list, const string& value) {
        return std::find(list.begin(),list.end(),value) != list.end();
    };
    return contains(item.at("game_versions"),mc) && contains(item.at("loaders"),loader);
}
inline File jar(const Json& release, const Path& dir) {
    Json primary;
    for (auto& f : release.at("files")) {
        if (!lower(text(f,"filename")).ends_with(".jar")) continue;
        if (primary.is_null() || f.value("primary",false)) primary = f;
    }
    require(!primary.is_null(),"В релизе отсутствует JAR-файл.");
    auto name = safeName(text(primary,"filename"));
    auto url = text(primary,"url");
    string digest = text(primary.at("hashes"),"sha512");
    require(httpsHost(url)=="cdn.modrinth.com" && digest.size()==128, "Не удалось проверить источник мода.");
    auto sha1=text(primary.at("hashes"),"sha1");
    if (!sha1.empty()) require(sha1.size()==40,"Некорректная SHA-1.");
    return {url,child(dir,name),digest,primary.at("size").get<uint64_t>(),true,sha1};
}

struct Plan {
    string token = uniqueId();
    string profile;
    string mc, loader;
    Path directory;
    Snapshot before;
    Json rows = Json::array(), optional = Json::array();
    uint64_t bytes() const { uint64_t n=0; for (auto& f: files) n+=f.size; return n; }
    std::vector<File> files;
    void row(const string& title, const string& status, const string& detail = "") {
        rows.push_back({{"title",title},{"status",status},{"detail",detail}});
    }
    Json preview() const {
        return {{"success",true},{"rows",rows},{"optional",optional},{"bytes",bytes()},{"token",token},{"count",files.size()}};
    }
    Json install(const Report& report) const {
        auto verify = [&]{
            require(snapshot(directory)==before,"Список модов изменился. Откройте подбор заново.");
        };
        verify();
        std::vector<std::pair<const File*,std::unique_ptr<TempFile>>> staged;
        Strings names;
        Set targets, installed;
        for (auto& [name,info]:before) installed.merge(ids(child(directory,name)));
        const auto total=bytes();
        uint64_t done=0;
        int last=-1;
        for (const auto& file : files) {
            auto progress=[&](uint64_t part){
                int v=total ? int(9999.0*(done+part)/total) : 0;
                if (v>last) report("mods",last=v,10000);
            };
            progress(0);
            auto name = str(file.dest.filename());
            require(targets.insert(lower(name)).second, "Повторяющееся имя файла мода.");
            names.push_back(name);
            if (file.valid()) { done+=file.size; continue; }
            require(!fs::exists(file.dest), "В папке уже есть другой файл " + name);
            auto temp = std::make_unique<TempFile>(file.dest);
            File toDownload = file;
            toDownload.dest = temp->path;
            toDownload.install(false,progress);
            done+=file.size;
            for (auto& id:ids(temp->path,name))
                require(installed.insert(id).second,"Конфликт установленных модов · "+id);
            staged.emplace_back(&file,std::move(temp));
        }
        verify();
        std::vector<const File*> published;
        published.reserve(staged.size());
        try {
            for (auto& [file,temp] : staged) {
                temp->publish(file->dest,false);
                published.push_back(file);
            }
        } catch (...) {
            for (auto* f : published) {
                try {
                    checkPath(directory);
                    if (!f->digest.empty() && f->valid()) fs::remove(f->dest);
                } catch (...) { /* Retain changed or inaccessible files. */ }
            }
            throw;
        }
        report("mods",10000,10000);
        return {{"success",true},{"files",names}};
    }
};

} // namespace km::mods
#include "dependencies.hpp"
namespace km::mods {
struct Project {
    string title, slug, id;
    Set conflicts;
};
inline Plan performance(const string& profile, const string& mc, const string& loader, const Path& dir) {
    require(loader!="vanilla","Для модов нужна сборка Fabric, Quilt, Forge или NeoForge.");
    Plan plan;
    plan.profile = profile;
    plan.mc=mc;
    plan.loader=loader;
    plan.directory = dir;
    plan.before = snapshot(dir);
    Set present;
    for (auto& [file, info] : plan.before) {
        auto found = ids(child(dir,file));
        present.insert(found.begin(),found.end());
    }
    Project sodium{"Sodium","AANobbMI","sodium",{"embeddium","rubidium","optifine","optifabric","vulkanmod","canvas"}};
    Project embeddium{"Embeddium","sk9rgfiA","embeddium",{"sodium","rubidium","optifine","optifabric","vulkanmod","canvas"}};
    std::vector<Project> projects;
    if (loader=="forge" || (loader=="neoforge" && present.contains("embeddium"))) projects.push_back(embeddium);
    else projects.push_back(sodium);
    if (loader!="forge") projects.push_back({"Lithium","gvQqBUqZ","lithium",{"canary","radium","radiumreforged"}});
    projects.push_back({"ImmediatelyFast","5ZwdcRci","immediatelyfast",{"optifine","optifabric","vulkanmod"}});
    projects.push_back({"Entity Culling","NNAgCjsB","entityculling",{"tlskincape"}});
    projects.push_back({"FerriteCore","uXXizFIs","ferritecore",{"hydrogen"}});
    Modrinth source;
    source.dir=dir;
    source.mc=mc;
    source.loader=loader;
    source.stableOnly=true;
    auto findRelease = [&](Project p) {
        Modrinth reader;
        reader.dir=dir;
        reader.mc=mc;
        reader.loader=loader;
        reader.stableOnly=true;
        auto list=reader.list(p.slug);
        std::erase_if(list,[&](const Candidate& c){return c.project!=p.slug;});
        for (auto& c:list) c.title=p.title;
        return list;
    };
    std::map<string,std::future<Choices>> queries;
    std::map<string,string> conflicts;
    for (auto& p : projects) {
        for (auto& id : p.conflicts) if (present.contains(id)) {
            if (!conflicts[p.id].empty()) conflicts[p.id] += ", ";
            conflicts[p.id] += id;
        }
        if (!present.contains(p.id) && !conflicts.contains(p.id))
            queries.emplace(p.id,std::async(std::launch::async,findRelease,p));
    }
    // Keep each compatible subset. A missing dependency of one preset mod
    // must not prevent the others from using a shared, consistent graph.
    Resolver resolver(source,{});
    std::vector<Edge> roots;
    Plan resolved;
    for (auto p:projects) {
        if (present.contains(p.id)) { plan.row(p.title,"present"); continue; }
        if (conflicts.contains(p.id)) { plan.row(p.title,"conflict",conflicts[p.id]); continue; }
        auto list=queries.at(p.id).get();
        if (list.empty() && p.id=="sodium" && loader=="neoforge") {
            p=embeddium;
            list=findRelease(p);
        }
        if (list.empty()) { plan.row(p.title,"unavailable"); continue; }
        source.prefetched[p.slug]=std::move(list);
        roots.push_back({p.slug,""});
        try {
            resolved=resolver.buildSet(roots);
        } catch(const HttpError&) { throw; }
          catch(const Error& e) {
            roots.pop_back();
            plan.row(p.title,"dependency",e.what());
        }
    }
    for (auto& row:resolved.rows) plan.rows.push_back(row);
    plan.files=std::move(resolved.files);
    require(plan.before==snapshot(dir),"Список модов изменился. Откройте подбор заново.");
    return plan;
}
} // namespace km::mods
