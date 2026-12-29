#pragma once
// Included after Plan in mods.hpp. Providers translate their metadata into
// these records. The resolver and transaction never see a provider response.
namespace km::mods {
enum class Relation { required, optional, conflict };
struct Edge {
    string project, pin;
    Relation kind=Relation::required;
};
struct Candidate {
    string project, version, title;
    File file;
    std::vector<Edge> edges;
};
using Choices = std::vector<Candidate>;
struct Catalog {
    string mc,loader;
    Path dir;
    virtual Choices list(const string& id)=0;
    virtual string label(const string& id) { return id; }
    virtual ~Catalog()=default;
};

struct Modrinth : Catalog {
    std::map<string,string> labels,owners;
    bool stableOnly=false;
    std::map<string,Choices> prefetched;
    string label(const string& id) override {
        if (!labels.contains(id)) labels[id]=text(getJson(api+"/project/"+identifier(id)),"title");
        return labels.at(id);
    }
    Choices list(const string& id) override {
        if (prefetched.contains(id)) return std::move(prefetched.at(id));
        Choices stable,other;
        for (const auto& item : releases(id,mc,loader)) {
            if (!supports(item,mc,loader) || (stableOnly && text(item,"version_type")!="release")) continue;
            Candidate c{identifier(text(item,"project_id")),identifier(text(item,"id")),text(item,"name")};
            bool hasJar=false;
            for (auto& f:item.at("files")) if (lower(text(f,"filename")).ends_with(".jar")) hasJar=true;
            if (!hasJar) continue;
            c.file=jar(item,dir);
            if (c.title.empty()) c.title=str(c.file.dest.filename());
            for (auto& d:item.at("dependencies")) {
                auto kind=text(d,"dependency_type");
                if (kind!="required" && kind!="optional" && kind!="incompatible") continue;
                auto project=text(d,"project_id"),pin=text(d,"version_id");
                if (!pin.empty()) {
                    identifier(pin);
                    if (project.empty()) {
                        if (!owners.contains(pin))
                            owners[pin]=text(getJson(api+"/version/"+pin),"project_id");
                        project=owners.at(pin);
                    }
                }
                if (project.empty() && kind=="optional") continue;
                require(!project.empty(),"В зависимости не указан проект Modrinth.");
                c.edges.push_back({identifier(project),pin,kind=="required"?Relation::required:
                    kind=="optional"?Relation::optional:Relation::conflict});
            }
            (text(item,"version_type")=="release"?stable:other).push_back(std::move(c));
        }
        stable.insert(stable.end(),other.begin(),other.end());
        return stable;
    }
};

struct CurseForge : Catalog {
    static inline const string base="https://api.curseforge.com/v1/mods/";
    std::map<string,Json> projects;
    static string numeric(const string& id) {
        require(!id.empty() && id.size()<=10 && id.find_first_not_of("0123456789")==string::npos,"cf_id");
        return id;
    }
    static string filters(const string& mc, const string& loader) {
        static const std::map<string,int> types{{"forge",1},{"fabric",4},{"quilt",5},{"neoforge",6}};
        require(types.contains(loader),"Выберите сборку с загрузчиком модов.");
        return "gameVersion="+encode(identifier(mc))+"&modLoaderType="+std::to_string(types.at(loader));
    }
    static Json search(const string& query,const string& mc,const string& loader) {
        require(query.size()<=256,"Слишком длинный запрос.");
        auto response=getJson(base+"search?gameId=432&classId=6&pageSize=20&"+filters(mc,loader)+
                              "&searchFilter="+encode(query));
        Json results=Json::array();
        for (const auto& m:response.at("data")) {
            if (m.at("gameId")!=432 || m.at("classId")!=6) continue;
            results.push_back({{"id",numeric(m.at("id").dump())},{"name",text(m,"name")},
                {"slug",text(m,"slug")},{"summary",text(m,"summary")},
                {"icon_url",m.contains("logo")?text(m.at("logo"),"thumbnailUrl"):""},
                {"blocked",m.contains("allowModDistribution") && m.at("allowModDistribution")==false}});
        }
        return results;
    }
    const Json& meta(const string& id) {
        if (!projects.contains(id)) {
            auto m=getJson(base+numeric(id)).at("data");
            require(m.at("id").dump()==id && m.at("gameId")==432 && m.at("classId")==6,"cf_id");
            projects[id]=std::move(m);
        }
        return projects.at(id);
    }
    string label(const string& id) override { return text(meta(id),"name"); }
    Choices list(const string& id) override {
        auto& project=meta(id);
        bool blocked=project.contains("allowModDistribution") && project.at("allowModDistribution")==false;
        Choices all;
        int index=0;
        do {
            auto page=getJson(base+id+"/files?"+filters(mc,loader)+"&pageSize=50&index="+std::to_string(index));
            auto& data=page.at("data");
            for (auto& item:data) {
                if (item.at("modId").dump()!=id || item.at("gameId")!=432) continue;
                Set tags;
                for (auto& tag:item.at("gameVersions")) tags.insert(lower(tag.get<string>()));
                if (!tags.contains(lower(mc)) || !tags.contains(loader)) continue;
                auto name=safeName(text(item,"fileName"));
                if (!lower(name).ends_with(".jar")) continue;
                auto url=text(item,"downloadUrl");
                if (blocked || !item.value("isAvailable",false)) url.clear();
                if (!url.empty()) {
                    auto host=httpsHost(url);
                    require(host=="edge.forgecdn.net" || host=="mediafilez.forgecdn.net" ||
                            host=="media.forgecdn.net","cf_host");
                }
                string sha,md5;
                for (auto& hash:item.at("hashes")) {
                    if (hash.at("algo")==1) sha=text(hash,"value");
                    if (hash.at("algo")==2) md5=text(hash,"value");
                }
                require(md5.empty() || md5.size()==32,"Некорректная MD5.");
                if (sha.size()!=40) continue;
                verifyDigest(sha);
                Candidate c{id,numeric(item.at("id").dump()),text(project,"name"),
                    {url,child(dir,name),lower(sha),item.at("fileLength").get<uint64_t>(),true,md5}};
                for (auto& edge:item.at("dependencies")) {
                    int type=edge.at("relationType");
                    if (type==2 || type==3 || type==5)
                        c.edges.push_back({numeric(edge.at("modId").dump()),"", type==2?Relation::optional:
                            type==3?Relation::required:Relation::conflict});
                }
                all.push_back(std::move(c));
            }
            index+=int(data.size());
            if (data.empty() || !page.contains("pagination") || index>=page.at("pagination").at("totalCount")) break;
            require(index<500,"cf_limit");
        } while (true);
        return all;
    }
};

// One cache per preview. Try installed versions first, then the provider's
// preferred versions. Backtrack if a later edge pins a different version.
class Resolver {
    Catalog& catalog;
    Set enabled;
    Plan plan;
    std::map<string,Choices> cache;
    std::map<string,const Candidate*> chosen;
    std::map<std::pair<string,size_t>,string> hashes;
    Set localIds;
    string reason;
    int attempts=0;
    bool present(const Candidate& c) {
        for (auto& [name,info]:plan.before) {
            if (info.first!=c.file.size) continue;
            auto& hash=hashes[{name,c.file.digest.size()}];
            if (hash.empty()) hash=fileHash(child(plan.directory,name),c.file.digest.size());
            if (hash!=lower(c.file.digest)) continue;
            if (!c.file.secondary.empty()) {
                auto& extra=hashes[{name,c.file.secondary.size()}];
                if(extra.empty()) extra=fileHash(child(plan.directory,name),c.file.secondary.size());
                require(extra==lower(c.file.secondary),"Ошибка контрольной суммы · "+name);
            }
            return true;
        }
        return false;
    }
    Choices& choices(const string& id) {
        if (!cache.contains(id)) {
            require(cache.size()<100,"Слишком много зависимостей.");
            auto list=catalog.list(id);
            for (auto& c:list) {
                require(c.project==list.front().project && c.file.size && c.file.size<=1024ull*1024*1024 &&
                        c.edges.size()<=128,"Некорректный файл мода.");
                verifyDigest(c.file.digest);
            }
            if (std::any_of(list.begin(),list.end(),[&](auto& c){return present(c);}))
                std::erase_if(list,[&](auto& c){return !present(c);});
            cache.emplace(id,std::move(list));
        }
        return cache.at(id);
    }
    static bool matches(const Edge& e, const Candidate& c) {
        return e.project==c.project && (e.pin.empty() || e.pin==c.version);
    }
    bool reject(const string& msg) { reason=msg; return false; }
    bool compatible(const Candidate& c) {
        if (!present(c)) {
            if (c.file.url.empty()) return reject("cf_blocked");
            if (fs::exists(c.file.dest)) return reject("Конфликт файла · "+str(c.file.dest.filename()));
        }
        for (auto& [id,other]:chosen) {
            for (auto& e:other->edges)
                if (e.kind==Relation::conflict && matches(e,c)) return reject("Конфликт модов · "+id+" / "+c.project);
            if (lower(str(c.file.dest))==lower(str(other->file.dest)) && c.file.digest!=other->file.digest)
                return reject("Конфликт файла · "+str(c.file.dest.filename()));
        }
        for (auto& e:c.edges) if (e.kind==Relation::conflict) {
            bool conflict=chosen.contains(e.project) && matches(e,*chosen.at(e.project));
            if (!plan.before.empty()) {
                if (e.pin.empty() && localIds.contains(lower(e.project))) conflict=true;
                for (auto& installed:choices(e.project)) if (matches(e,installed) && present(installed)) conflict=true;
            }
            if (conflict) return reject("Конфликт модов · "+c.project+" / "+e.project);
        }
        return true;
    }
    bool active(const Edge& e) const {
        return e.kind==Relation::required || (e.kind==Relation::optional && enabled.contains(e.project));
    }
    bool acyclic(const string& id,Set& visiting,Set& done) {
        if (done.contains(id)) return true;
        if (!visiting.insert(id).second) return reject("Цикл зависимостей · "+id);
        for (auto& e:chosen.at(id)->edges)
            if (active(e) && !acyclic(e.project,visiting,done)) return false;
        visiting.erase(id);
        done.insert(id);
        return true;
    }
    bool solve(std::vector<Edge> pending) {
        while (!pending.empty()) {
            auto edge=pending.back();
            pending.pop_back();
            if (chosen.contains(edge.project)) {
                if (!matches(edge,*chosen.at(edge.project))) return reject("Конфликт версий · "+edge.project);
                continue;
            }
            auto& list=choices(edge.project);
            if (list.empty()) return reject("Нет совместимой версии · "+edge.project);
            bool found=false;
            for (auto& c:list) {
                if (!edge.pin.empty() && edge.pin!=c.version) continue;
                found=true;
                require(++attempts<=2048 && chosen.size()<64 && pending.size()<512,"Слишком много зависимостей.");
                if (!compatible(c)) continue;
                auto rest=pending;
                for (auto& e:c.edges) if (active(e)) rest.push_back(e);
                chosen[c.project]=&c;
                if (solve(std::move(rest))) return true;
                chosen.erase(c.project);
            }
            return found ? false : reject("Конфликт версий · "+edge.project);
        }
        Set visiting,done;
        for (auto& [id,c]:chosen) if (!acyclic(id,visiting,done)) return false;
        return true;
    }
public:
    Resolver(Catalog& source,Set selected):catalog(source),enabled(std::move(selected)) {}
    Plan build(const string& root) { return buildSet({{root,""}},true); }
    Plan buildSet(std::vector<Edge> roots,bool optional=false) {
        chosen.clear();
        attempts=0;
        if (plan.directory.empty()) {
            plan.directory=catalog.dir;
            plan.before=snapshot(plan.directory);
            for (auto& [name,info]:plan.before) localIds.merge(ids(child(plan.directory,name)));
        }
        plan.files.clear();
        plan.rows=Json::array();
        plan.optional=Json::array();
        plan.mc=catalog.mc;
        plan.loader=catalog.loader;
        if (!solve(std::move(roots))) throw Error(reason);
        Set offered,seen;
        for (auto& [id,c]:chosen) {
            bool exists=present(*c);
            if (seen.insert(lower(c->file.digest)).second) {
                plan.row(c->title,exists?"present":"add",str(c->file.dest.filename()));
                if (!exists) plan.files.push_back(c->file);
            }
            if (optional) for (auto& e:c->edges) if (e.kind==Relation::optional && offered.insert(e.project).second) {
                require(offered.size()<=50,"Слишком много зависимостей.");
                string title=e.project;
                try { title=catalog.label(e.project); } catch (const HttpError& ex) {
                    if (ex.status!=404) throw;
                }
                plan.optional.push_back({{"id",e.project},{"title",title},{"selected",enabled.contains(e.project)}});
            }
        }
        return plan;
    }
};
inline Plan resolve(const string& project,const string& mc,const string& loader,const Path& dir,
                    const string& source="modrinth",const Json& selected=Json::array()) {
    require(loader!="vanilla","Выберите сборку с загрузчиком модов.");
    require(selected.is_array() && selected.size()<=50,"Неверный список зависимостей.");
    Set enabled;
    for (auto& id:selected) enabled.insert(identifier(id.get<string>()));
    Modrinth mr;
    CurseForge cf;
    require(source=="modrinth" || source=="curseforge","Неизвестный каталог.");
    Catalog& catalog=source=="modrinth"?static_cast<Catalog&>(mr):static_cast<Catalog&>(cf);
    catalog.mc=mc;
    catalog.loader=loader;
    catalog.dir=dir;
    return Resolver(catalog,enabled).build(identifier(project));
}
} // namespace km::mods
