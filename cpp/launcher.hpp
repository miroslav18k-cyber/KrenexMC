#pragma once
#include "game.hpp"
#include "mods.hpp"
#include "contracts.hpp"
#include "updates.hpp"

namespace km {
class Launcher {
    Path base,root,config,log;
    int maxRam;
    Json state;
    std::mutex guard, work;
    std::optional<mods::Plan> preset, selection;
    static Json publicAccount(const Json& item) {
        return {{"username",item.at("username")},{"uuid",item.at("uuid")},{"account_type",item.at("account_type")}};
    }
    static Json::iterator find(Json& items,const string& key,const string& value) {
        auto it=std::find_if(items.begin(),items.end(),[&](const Json& j){return text(j,key)==value;});
        require(it!=items.end(),"Запись не найдена. Обновите список.");
        return it;
    }
    void validate(const Json& data) const {
        constexpr auto invalid="Проверьте формат launcher.json. Файл сохранён без изменений.";
        require(data.value("schema",0)==1 && data.at("profiles").is_array() &&
                data.at("accounts").is_array() && data.at("settings").is_object(),invalid);
        const auto& settings=data.at("settings");
        require(settings.at("servers").is_array() && settings.at("ram").is_number_integer() &&
                ramValue(settings.at("ram"))>=512 && (text(settings,"lang")=="ru" || text(settings,"lang")=="en"),invalid);
        Set ids,accounts;
        auto less=[](const wstring& a,const wstring& b) {
            return CompareStringOrdinal(a.c_str(),-1,b.c_str(),-1,TRUE)==CSTR_LESS_THAN;
        };
        std::set<wstring,decltype(less)> names(less);
        for (const auto& p:data.at("profiles")) {
            auto name=text(p,"name");
            require(!trim(name).empty() && name.find('\0')==string::npos && game::loaders.contains(text(p,"loader")) &&
                    ids.insert(text(p,"id")).second,invalid);
            require(names.insert(wide(name)).second,invalid);
            game::version(text(p,"version"));
            game::instance(root,p);
            for (auto field:{"version_id","loader_version"})
                if (p.contains(field) && !p.at(field).is_null()) identifier(text(p,field));
        }
        for (const auto& a:data.at("accounts")) {
            auto id=text(a,"uuid"), type=text(a,"account_type");
            require(!id.empty() && accounts.insert(id).second && !text(a,"username").empty() &&
                    (type=="offline" || type=="Ely.by"),invalid);
        }
        require(data.at("active_account").is_null() || accounts.contains(text(data,"active_account")),invalid);
        for (const auto& s:settings.at("servers")) server(text(s,"name"),text(s,"ip"));
    }
    void save(Json data) {
        validate(data);
        checkPath(config);
        if (!state.is_null())
            require(fs::exists(config) && readJson(config)==state,
                    "Настройки изменены извне. Перезапустите KrenexMC. Файл сохранён без изменений.");
        writeFile(config,data.dump(2),!state.is_null());
        state=std::move(data);
    }
    static Json profile(string name,const string& version,const string& loader) {
        name=trim(name);
        require(!name.empty() && name.find_first_of("\r\n")==string::npos && wide(name).size()<=60 && game::loaders.contains(loader),
                "Проверьте название и загрузчик сборки.");
        return {{"name",name},{"id",uniqueId()},{"version",game::version(version)},{"loader",loader}};
    }
    static Json server(string name,string ip) {
        name=trim(name); ip=trim(ip);
        require(!name.empty() && wide(name).size()<=70 && !ip.empty() && ip.size()<=255,
                "Укажите название и адрес сервера.");
        return {{"name",name},{"ip",ip}};
    }
    void initialize(const Json& legacy) {
        if (!state.is_null()) return;
        if (fs::exists(config)) {
            auto data=readJson(config);
            validate(data);
            state=std::move(data);
            return;
        }
        Json accounts=Json::array(), profiles=Json::array(),servers=Json::array(),active=nullptr;
        for (auto& a:legacy.value("accounts",Json::array())) {
            auto entry=offline(text(a,"username"));
            if (text(a,"uuid")==text(legacy,"active_account")) active=entry.at("uuid");
            accounts.push_back(entry);
        }
        for (auto& p:legacy.value("profiles",Json::array()))
            profiles.push_back(profile(text(p,"name"),text(p,"version"),text(p,"loader")));
        for (auto& s:legacy.value("servers",Json::array())) servers.push_back(server(text(s,"name"),text(s,"ip")));
        int ram=legacy.contains("ram") ? ramValue(legacy.at("ram")) : 4096;
        Json settings={{"lang",text(legacy,"lang")=="en"?"en":"ru"},{"ram",std::clamp(ram,512,maxRam)},{"servers",servers}};
        save({{"schema",1},{"accounts",accounts},{"active_account",active},{"profiles",profiles},{"settings",settings}});
    }
    Json initial() {
        Json accounts=Json::array(), profiles=Json::array();
        const auto& stored=state.at("settings");
        Json settings=publicFields(stored,{"lang","ram"});
        settings["servers"]=Json::array();
        for (const auto& s:stored.at("servers"))
            settings["servers"].push_back(publicFields(s,{"ip","name"}));
        for (auto& a:state.at("accounts")) accounts.push_back(publicAccount(a));
        for (const auto& p:state.at("profiles")) {
            auto entry=publicProfile(p);
            entry["has_files"]=fs::exists(game::instance(root,p));
            profiles.push_back(std::move(entry));
        }
        settings["ram_max"]=maxRam;
        settings["mc_dir"]=str(root);
        return {{"accounts",accounts},{"profiles",profiles},{"settings",settings},
                {"active_account",state.at("active_account")},{"cf_enabled",true},{"app_version",updates::current},
                {"update_repository",updates::configured(base)}};
    }
    static void openFolder(const Path& path) {
        fs::create_directories(path);
        require(INT_PTR(ShellExecuteW(nullptr,L"open",path.c_str(),nullptr,nullptr,SW_SHOW))>32,"Не удалось открыть папку.");
    }
    Json execute(const string& method,const Json& args) {
        auto name=arg(args,0),second=arg(args,1),third=arg(args,2);
        if (method=="search_curseforge") return mods::CurseForge::search(name,second,third);
        if (method=="set_update_repository") {
            std::scoped_lock lock(guard);
            updates::configure(base,name);
            return {{"success",true},{"repository",updates::configured(base)}};
        }
        if (method=="check_updates") return updates::check(base,args);
        if (method=="open_updates") {
            auto site=updates::site(base);
            require(!site.empty(),"update_source");
            require(INT_PTR(ShellExecuteW(nullptr,L"open",wide(site+(updates::github(site)?"releases/latest":"#downloads")).c_str(),nullptr,nullptr,SW_SHOW))>32,
                    "Не удалось открыть страницу загрузки.");
            return ok();
        }
        if (method=="get_minecraft_versions") return game::releases();
        Json account;
        if (method=="start_elyby_login") account=ely::login(trim(name),second,trim(third));
        if (method=="add_account_offline") account=offline(name);
        std::unique_lock lock(guard);
        if (method=="get_initial_data") {
            initialize(!args.empty() && args[0].is_object() ? args[0]:Json::object());
            return initial();
        }
        require(!state.is_null(),"Сначала загрузите профиль.");
        Json next=state;
        auto& profiles=next.at("profiles");
        auto& accounts=next.at("accounts");
        auto& settings=next.at("settings");
        auto& servers=settings.at("servers");
        if (method=="save_settings") {
            int ram=ramValue(args.at(0));
            require(second=="ru" || second=="en","Выберите язык интерфейса.");
            require(ram>=512 && ram<=maxRam,"Проверьте объём оперативной памяти.");
            settings["ram"]=ram;
            settings["lang"]=second=="en"?"en":"ru";
        } else if (!account.is_null()) {
            auto uuid=account.at("uuid");
            accounts.erase(std::remove_if(accounts.begin(),accounts.end(),
                [&](const Json& a){return a.at("uuid")==uuid;}),accounts.end());
            accounts.push_back(account);
            next["active_account"]=uuid;
            save(std::move(next));
            return {{"success",true},{"account",publicAccount(account)}};
        } else if (method=="switch_account") {
            next["active_account"]=find(accounts,"uuid",name)->at("uuid");
        } else if (method=="remove_account") {
            auto it=find(accounts,"uuid",name);
            Json old=*it;
            accounts.erase(it);
            if (text(next,"active_account")==name) next["active_account"]=nullptr;
            save(std::move(next));
            lock.unlock();
            if (text(old,"account_type")=="Ely.by") {
                try { ely::call("invalidate",ely::decrypt(old)); }
                catch (...) { logLine(log,"Remote session invalidation unavailable"); }
            }
            return ok();
        } else if (method=="add_server") {
            auto entry=server(name,second);
            for (auto& s:servers) require(!sameName(text(s,"ip"),text(entry,"ip")),"Сервер уже добавлен.");
            servers.push_back(entry);
        } else if (method=="remove_server") {
            servers.erase(find(servers,"ip",name));
        } else if (method=="create_build") {
            auto orig=arg(args,3);
            auto fresh=profile(name,second,third);
            for (auto& p:profiles)
                require(!sameName(text(p,"name"),text(fresh,"name")) || text(p,"name")==orig,
                        "Сборка с таким названием уже есть.");
            if (!orig.empty()) {
                auto p=find(profiles,"name",orig);
                require(text(activity.get(),"name")!=orig,"Дождитесь завершения операции.");
                if (text(*p,"version")==second && text(*p,"loader")==third) {
                    (*p)["name"]=trim(name);
                    fresh=*p;
                } else {
                    require(text(*p,"version_id").empty() && !fs::exists(game::instance(root,*p)),
                            "Для смены версии или загрузчика создайте новую сборку.");
                    fresh["id"]=p->at("id");
                    *p=fresh;
                }
            } else profiles.push_back(fresh);
            save(std::move(next));
            return {{"success",true},{"profile",publicProfile(fresh)}};
        } else if (method=="delete_build") {
            require(text(activity.get(),"name")!=name,"Дождитесь завершения операции.");
            auto removed=find(profiles,"name",name);
            next["removed_profiles"].push_back(*removed);
            profiles.erase(removed);
        } else if (method=="open_game_folder" || method=="open_logs") {
            openFolder(method=="open_logs"?base/"logs":root);
            return ok();
        } else {
            auto target=method=="download_mod"?second:name;
            Json p;
            Path modsDir;
            if (method!="install_java" || !target.empty()) {
                p=*find(profiles,"name",target);
                modsDir=child(game::instance(root,p),"mods");
            }
            if (method=="open_profile_mods") {openFolder(modsDir); return ok();}
            if (method=="list_profile_mods") {
                lock.unlock();
                Json files=Json::array();
                for (auto& [file,info]:mods::snapshot(modsDir)) {
                    std::ostringstream size;
                    size<<std::fixed<<std::setprecision(2)<<info.first/1048576.0<<" MB";
                    files.push_back({{"name",file},{"size",size.str()}});
                }
                return files;
            }
            std::unique_lock job(work,std::try_to_lock);
            require(job.owns_lock(),"Дождитесь завершения текущей операции.");
            Report report=[this,target](auto stage,int value,int total){activity.set(target,stage,value,total);};
            report("install",0,0);
            struct Reset { Activity& a; ~Reset(){a.clear();} } reset{activity};
            lock.unlock();
            auto mc=text(p,"version"),loader=lower(text(p,"loader"));
            if (method=="install_java") {
                if (mc.empty()) mc=game::releases().front();
                auto data=game::vanilla(root,mc,false);
                auto java=game::ensureJava(data,root,report);
                return {{"success",true},{"version",mc},{"major",game::javaMajor(java)}};
            }
            if (method=="download_mod") {
                require(loader==lower(third),"Проверьте загрузчик выбранной сборки.");
                report("mods",0,0);
                return mods::resolve(name,mc,loader,modsDir).install(report);
            }
            if (method=="preview_mod") {
                report("mods",0,0);
                selection.reset();
                selection=mods::resolve(third,mc,loader,modsDir,second,Json::parse(arg(args,3)));
                selection->profile=text(p,"id");
                return selection->preview();
            }
            if (method=="install_mod_plan") {
                require(selection && selection->token==second && selection->profile==text(p,"id") &&
                        selection->mc==mc && selection->loader==loader && selection->directory==modsDir,
                        "Сборка изменилась. Откройте подбор заново.");
                auto plan=std::move(*selection);
                selection.reset();
                return plan.install(report);
            }
            if (method=="preview_fps") {
                report("fps_scan",0,0);
                preset=mods::performance(text(p,"id"),mc,loader,modsDir);
                return preset->preview();
            }
            if (method=="install_fps") {
                require(preset && preset->token==second && preset->profile==text(p,"id") &&
                        preset->mc==mc && preset->loader==loader
                        && preset->directory==modsDir,"Сборка изменилась. Откройте подбор заново.");
                auto result=preset->install(report);
                preset.reset();
                return result;
            }
            bool play=method=="launch_build";
            require(play || method=="install_build","Неизвестная операция.");
            if (play) {
                account=*find(accounts,"uuid",text(next,"active_account"));
                if (!second.empty()) {
                    find(servers,"ip",second);
                    require(std::regex_match(second,std::regex(R"([a-zA-Z0-9_][a-zA-Z0-9_.-]*(:\d{1,5})?)")),
                            "Проверьте адрес сервера.");
                }
            }
            auto gameData=game::prepare(p,root,!play && !text(p,"version_id").empty(),report);
            if (gameData.profile!=p) {
                std::lock_guard update(guard);
                Json saved=state;
                *find(saved.at("profiles"),"id",text(p,"id"))=gameData.profile;
                save(std::move(saved));
            }
            logLine(log,"Ready: "+text(gameData.profile,"version_id"));
            if (play) {
                string token="0";
                Path agent;
                if (text(account,"account_type")=="Ely.by") {
                    report("auth",0,0);
                    agent=ely::agent(root);
                    auto result=ely::refresh(account);
                    std::lock_guard update(guard);
                    Json saved=state;
                    *find(saved.at("accounts"),"uuid",text(account,"uuid"))=result.first;
                    save(std::move(saved));
                    account=result.first;
                    token=result.second;
                }
                int ram=std::clamp(settings.at("ram").get<int>(),512,maxRam);
                auto command=game::arguments(gameData,root,account,token,ram,second,agent);
                report("launch",0,0);
                auto result=run(gameData.java,command,gameData.directory,base/"logs"/"minecraft.log",token,report);
                require(result.code==0,"Minecraft завершился с кодом "+std::to_string(result.code)+". Откройте minecraft.log в настройках.");
            }
            return {{"success",true},{"profile",publicProfile(gameData.profile)}};
        }
        save(std::move(next));
        return ok();
    }
public:
    Activity activity;
    explicit Launcher(const Path& location):base(location),root(child(base,"game")),config(child(base,"launcher.json")),
                                           log(child(base,"logs/launcher.log")) {
        MEMORYSTATUSEX mem{};
        mem.dwLength=sizeof(mem);
        maxRam=GlobalMemoryStatusEx(&mem)?std::max(512,int(mem.ullTotalPhys/1048576)-1024):4096;
    }
    Json invoke(const string& method,const Json& args=Json::array()) {
        string message;
        if (!accepts(method,args)) return failure("Недопустимый запрос к KrenexMC.");
        try { return execute(method,args); }
        catch (const HttpError& e) {
            logLine(log,method+": network error "+std::to_string(e.status));
            auto result=failure(e.what());
            result["code"]="network";
            result["status"]=e.status;
            return result;
        }
        catch (const Error& e) { message=e.what(); }
        catch (const fs::filesystem_error& e) { message="Ошибка файловой системы ("+std::to_string(e.code().value())+"). Проверьте место на диске и права доступа."; }
        catch (const Json::exception& e) { message="Некорректный формат данных ("+std::to_string(e.id)+")."; }
        catch (...) { message="Не удалось выполнить операцию. Проверьте launcher.log."; }
        logLine(log,method+": "+message);
        return failure(message);
    }
};
} // namespace km
