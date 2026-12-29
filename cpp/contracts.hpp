#pragma once
#include "base.hpp"

namespace km {
inline int ramValue(const Json& value) {
    constexpr auto error = "Укажите целое количество МБ оперативной памяти.";
    if (value.is_number_integer()) {
        require(value>=0 && value<=INT_MAX,error);
        return value.get<int>();
    }
    require(value.is_string(),error);
    const auto& s = value.get_ref<const string&>();
    int n=0;
    auto [end,err]=std::from_chars(s.data(),s.data()+s.size(),n);
    require(err==std::errc{} && end==s.data()+s.size() && n>=0,error);
    return n;
}

// Native entry points are closed by default. Only the first migration accepts a JSON object.
inline bool accepts(const string& method, const Json& args) {
    static const std::map<string,std::pair<size_t,size_t>> arity = {
        {"set_update_repository",{1,1}}, {"check_updates",{0,1}}, {"open_updates",{0,0}},
        {"get_minecraft_versions",{0,0}}, {"get_activity",{0,0}}, {"toggle_fullscreen",{0,0}},
        {"save_settings",{2,2}}, {"add_account_offline",{1,1}}, {"start_elyby_login",{3,3}},
        {"switch_account",{1,1}}, {"remove_account",{1,1}}, {"add_server",{2,2}},
        {"remove_server",{1,1}}, {"create_build",{3,4}}, {"delete_build",{1,1}},
        {"install_build",{1,1}}, {"launch_build",{1,2}}, {"install_java",{0,1}},
        {"open_game_folder",{0,0}}, {"open_logs",{0,0}}, {"open_profile_mods",{1,1}},
        {"list_profile_mods",{1,1}}, {"download_mod",{3,3}}, {"preview_fps",{1,1}},
        {"install_fps",{2,2}}, {"search_curseforge",{3,3}}, {"preview_mod",{4,4}}, {"install_mod_plan",{2,2}}
    };
    if (!args.is_array()) return false;
    if (method=="get_initial_data") return args.empty() || (args.size()==1 && args[0].is_object());
    auto it=arity.find(method);
    if (it==arity.end() || args.size()<it->second.first || args.size()>it->second.second) return false;
    for (size_t i=0;i<args.size();i++) {
        if (args[i].is_null() && ((method=="create_build" && i==3) || method=="install_java")) continue;
        if (method=="save_settings" && i==0 && args[i].is_number_integer()) continue;
        if (!args[i].is_string()) return false;
        auto& s=args[i].get_ref<const string&>();
        if (s.size()>4096 || s.find('\0')!=string::npos) return false;
    }
    return true;
}

inline Json publicFields(const Json& data, std::initializer_list<const char*> fields) {
    Json out=Json::object();
    for (auto field:fields) if (data.contains(field)) out[field]=data.at(field);
    return out;
}
inline Json publicProfile(const Json& data) {
    return publicFields(data,{"name","id","version","loader","loader_version","version_id"});
}
} // namespace km
