#pragma once
static string fixtureJar(const string& id) {
    auto metadata=Json{{"id",id},{"version","1.0"}}.dump();
    mz_zip_archive zip{};
    void* bytes=nullptr;
    size_t length=0;
    require(mz_zip_writer_init_heap(&zip,0,0) && mz_zip_writer_add_mem(&zip,"fabric.mod.json",
        metadata.data(),metadata.size(),0) && mz_zip_writer_finalize_heap_archive(&zip,&bytes,&length),"zip");
    mz_zip_writer_end(&zip);
    string result(static_cast<char*>(bytes),length);
    mz_free(bytes);
    return result;
}
static void dependencyTests(const Path& base) {
    using namespace km::mods;
    struct Memory : Catalog {
        std::map<string,Choices> projects;
        Choices list(const string& id) override {return projects.at(id);}
    } db;
    db.dir=base/"synthetic";
    std::map<string,string> payload;
    auto make=[&](string id,string version,std::vector<Edge> deps={}) {
        string key=id+version;
        auto& data=payload[key]=fixtureJar(id);
        Digest sum(BCRYPT_SHA1_ALGORITHM);
        sum.add(data.data(),data.size());
        return Candidate{id,version,id,{"https://test.invalid/"+key,db.dir/(key+".jar"),
            sum.finish(),data.size(),true},deps};
    };
    db.projects["root"]={make("root","1",{{"api","1"},{"mid",""},{"extra","",Relation::optional}})};
    db.projects["mid"]={make("mid","1",{{"api",""}})};
    db.projects["api"]={make("api","2"),make("api","1")};
    db.projects["extra"]={make("extra","1")};
    auto plan=[&](Set pick={}){return Resolver(db,pick).build("root");};
    auto a=plan();
    require(a.files.size()==3 && a.optional.size()==1 && a.files.at(0).dest.filename()=="api1.jar"
        && plan({"extra"}).files.size()==4,"pin / diamond / optional");
    auto rejects=[&](string cause) {
        try { plan(); } catch(const Error& e) {return string(e.what()).find(cause)!=string::npos;}
        return false;
    };
    auto& edges=db.projects["mid"][0].edges;
    edges.push_back({"root",""});
    require(rejects("Цикл"),"cycle");
    edges.back()={"api","",Relation::conflict};
    require(rejects("Конфликт"),"conflict");
    edges.back()={"api","2"};
    require(rejects("Конфликт"),"incompatible pins");
    edges.pop_back();
    int requests=0, percent=0;
    fakeResponse=[&](const string& url,const string&){
        if (++requests==2) throw HttpError(403);
        return payload.at(url.substr(url.rfind('/')+1));
    };
    Report progress=[&](string,int count,int total){require(total==10000 && count>=percent,"progress");percent=count;};
    writeFile(db.dir/"save.txt","keep");
    try { a.install(progress); throw Error("error ignored"); } catch(const HttpError&) {}
    require(fs::is_empty(db.dir)==false && std::distance(fs::directory_iterator(db.dir),fs::directory_iterator{})==1
        && fs::file_size(db.dir/"save.txt")==4 && percent>0 && percent<10000,"rollback");
    percent=0;
    a.install(progress);
    require(percent==10000,"progress end");
    fs::rename(db.dir/"api1.jar",db.dir/"renamed.jar");
    require(plan().files.empty(),"installed duplicate");
    std::cout<<"PASS recursive diamond, pins, optional, conflict, cycle, rollback, progress, renamed JAR\n";

    Launcher app(base/"launcher");
    call(app,"get_initial_data");
    call(app,"create_build",{"Test","1.20.1","Fabric"});
    // Two preset projects require the same transitive library. The provider
    // returns only synthetic metadata, including one incompatible release.
    fakeResponse=[&](const string& url,const string&)->string{
        auto prefix=mods::api+"/project/";
        require(url.starts_with(prefix),"wrong provider");
        auto id=url.substr(prefix.size(),url.find('/',prefix.size())-prefix.size());
        if (id!="AANobbMI" && id!="gvQqBUqZ" && id!="common" && id!="leaf") return "[]";
        Json r={{"project_id",id},{"id",id+"1"},{"version_type","release"},
            {"loaders",Json::array({"fabric"})},{"game_versions",Json::array({"1.20.1"})},
            {"dependencies",Json::array()},{"files",Json::array({{{"filename",id+".jar"},{"size",123},
                {"url","https://cdn.modrinth.com/data/"+id+".jar"},
                {"hashes",{{"sha512",string(128,id=="common"?'1':id=="leaf"?'2':id=="AANobbMI"?'3':'4')}}}}})}};
        if(id!="leaf") r["dependencies"].push_back({{"dependency_type","required"},
            {"project_id",id=="common"?"leaf":"common"}});
        auto bad=r;
        bad["loaders"]=Json::array({"forge"});
        bad["id"]="incompatible";
        bad["files"][0]["filename"]="bad.jar";
        return Json::array({bad,r}).dump();
    };
    auto preset=call(app,"preview_fps",{"Test"});
    require(preset.at("count")==4 && preset.dump().find("bad.jar")==string::npos,"FPS graph");
    auto mod=call(app,"preview_mod",{"Test","modrinth","AANobbMI","[]"});
    require(mod.at("count")==3,"Modrinth chain");
    std::cout<<"PASS shared recursive FPS graph, Modrinth preview, wrong loader filtered\n";
    int mode=0, downloads=0;
    fakeResponse=[&](const string& url,const string&)->string{
        if (mode==1) throw HttpError(429);
        if (url.starts_with("https://edge.forgecdn.net/")) {
            ++downloads;
            return payload.at(url.substr(url.rfind('/')+1));
        }
        require(url.starts_with(CurseForge::base),"unofficial host");
        auto path=url.substr(CurseForge::base.size());
        int id=path.starts_with("2")?2:1;
        Json meta={{"id",id},{"gameId",432},{"classId",6},{"name","test"},{"slug","test"},
                   {"allowModDistribution",mode!=2}};
        if (path.starts_with("search?") || path.find("/files?")!=string::npos) {
            require(path.find("gameVersion=1.20.1&modLoaderType=4")!=string::npos,"CF filters");
            if (path.starts_with("search?")) return Json{{"data",Json::array({meta})}}.dump();
            auto file=make(id==1?"root":"api","1").file;
            Json entry={{"gameId",432},{"id",123+id},{"modId",id},{"fileName",str(file.dest.filename())},
                {"gameVersions",Json::array({"Fabric","1.20.1"})},{"isAvailable",true},{"fileLength",file.size},
                {"downloadUrl","https://edge.forgecdn.net/"+str(file.dest.stem())},
                {"hashes",Json::array({{{"algo",1},{"value",file.digest}}})},{"dependencies",Json::array()}};
            if (id==1) entry["dependencies"].push_back({{"modId",2},{"relationType",3}});
            if (mode==3) entry["downloadUrl"]=nullptr;
            if (mode==4) entry["gameVersions"]=Json::array({"Forge","1.20.1"});
            if (mode==5) entry["hashes"][0]["value"]=string(40,'0');
            if (mode==6) entry["hashes"].push_back({{"algo",2},{"value",string(32,'0')}});
            if (mode==7) entry["downloadUrl"]="https://example.invalid/blocked";
            return Json{{"data",Json::array({entry})}}.dump();
        }
        return Json{{"data",meta}}.dump();
    };
    Json args={"Test","curseforge","1","[]"};
    require(call(app,"search_curseforge",{"test","1.20.1","fabric"}).size()==1,"search");
    for (mode=1;mode<=4;mode++) {
        auto r=app.invoke("preview_mod",args);
        require(!r.at("success") && (mode!=1 || r.at("status")==429),"CF restriction / filter");
    }
    require(downloads==0,"download before consent");
    auto apply=[&]{return app.invoke("install_mod_plan",{"Test",call(app,"preview_mod",args).at("token")});};
    require(!apply().at("success"),"invalid SHA1");
    mode=6;
    require(!apply().at("success"),"secondary digest");
    mode=7;
    require(!app.invoke("preview_mod",args).at("success"),"untrusted host");
    mode=0;
    require(apply().at("files").size()==2 && call(app,"preview_mod",args).at("count")==0,"CF dependencies");
    require(!app.invoke("install_mod_plan",{"Test","stale"}).at("success"),"invalid plan");
    fakeResponse={};
    std::cout<<"PASS CurseForge mock search, filters, HTTP 429, distribution, missing URL, SHA-1, dependencies, token\n";
}
