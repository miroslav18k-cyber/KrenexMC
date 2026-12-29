#pragma once
#include "network.hpp"

namespace km::updates {
inline constexpr char current[]="1.0";
inline constexpr size_t limit=4096;
using Version=std::array<unsigned,4>;

inline Version parse(const string& value) {
    Version result{};
    require(!value.empty() && value.back()!='.',"update_invalid");
    std::istringstream input(value);
    string component;
    size_t n=0;
    while(std::getline(input,component,'.')) {
        require(n<result.size() && !component.empty() && component.size()<=5 &&
                component.find_first_not_of("0123456789")==string::npos,"update_invalid");
        unsigned number=std::stoul(component);
        require(number<=65535,"update_invalid");
        result[n++]=number;
    }
    require(n>=2,"update_invalid");
    return result;
}
inline Json inspect(const string& bytes,bool online) {
    require(!bytes.empty() && bytes.size()<=limit,"update_invalid");
    auto data=Json::parse(bytes,[](int depth,Json::parse_event_t,Json&){
        require(depth<=3,"update_invalid");
        return true;
    },false);
    require(data.is_object() && text(data,"product")=="KrenexMC" &&
            text(data,"platform")=="windows-x64" && data.contains("schema") && data["schema"]==1,"update_invalid");
    auto version=text(data,"version"),sha=lower(text(data,"sha256"));
    require(sha.size()==64 && sha.find_first_not_of("0123456789abcdef")==string::npos,"update_invalid");
    auto target=parse(version),installed=parse(current);
    return {{"success",true},{"current",current},{"version",version},{"sha256",sha},
            {"state",target>installed?"newer":target==installed?"current":"older"},{"online",online}};
}
inline string readSmall(const Path& file) {
    checkPath(file);
    require(fs::is_regular_file(file) && fs::file_size(file)<=limit,"update_invalid");
    std::ifstream in(file,std::ios::binary);
    string data(limit+1,'\0');
    in.read(data.data(),data.size());
    require(in.eof() && in.gcount()<=limit,"update_invalid");
    data.resize(size_t(in.gcount()));
    if (data.starts_with("\xef\xbb\xbf")) data.erase(0,3);
    return data;
}
// A release response cannot choose an executable, command or website.
inline string normalizeRepo(string repo) {
    repo=trim(repo);
    constexpr char prefix[]="https://github.com/";
    if(repo.starts_with(prefix)) repo.erase(0,sizeof(prefix)-1);
    if(repo.ends_with('/')) repo.pop_back();
    if(repo.ends_with(".git")) repo.resize(repo.size()-4);
    static const std::regex name(R"([A-Za-z0-9][A-Za-z0-9-]{0,38}/[A-Za-z0-9_-]{1,100})");
    require(std::regex_match(repo,name),"update_source");
    return repo;
}
inline void configure(const Path& base,const string& name) {
    auto repo=trim(name);
    auto address=repo.empty()?string():"https://github.com/"+normalizeRepo(repo);
    writeFile(child(base,"update-source.txt"),address);
}
inline bool github(const string& url) {return url.starts_with("https://github.com/");}
inline string site(const Path& base) {
    auto file=child(base,"update-source.txt");
#if defined(KRENEX_BUILD_REPO) && !defined(KRENEX_TESTS)
    constexpr char defaultSite[]="https://github.com/" KRENEX_BUILD_REPO;
#else
    constexpr char defaultSite[]="";
#endif
    auto url=fs::exists(file)?trim(readSmall(file)):string(defaultSite);
    if (url.empty()) return {};
    if (!url.ends_with('/')) url+='/';
    static const std::regex pattern(R"(^https://[a-zA-Z0-9.-]+/([a-zA-Z0-9_-]+/)*$)");
    static const std::regex repository(R"(^https://github\.com/[A-Za-z0-9-]{1,39}/[A-Za-z0-9_-]{1,100}/$)");
    require(url.size()<512 && (!github(url) || std::regex_match(url,repository)) && std::regex_match(url,pattern) &&
            httpsHost(url)!="api.curseforge.com","update_source");
    return url;
}
inline string configured(const Path& base) {
    try {
        auto address=site(base);
        if (github(address)) return normalizeRepo(address);
    } catch(...) { /* A bad source must not block startup. */ }
    return {};
}
inline Json check(const Path& base,const Json& args) {
    if (!args.empty()) return inspect(arg(args,0),false);
    auto url=site(base);
    if (github(url)) {
        constexpr char prefix[]="https://github.com/";
        auto raw=request("https://api.github.com/repos/"+url.substr(sizeof(prefix)-1)+"releases/latest","",nullptr,512*1024);
        auto release=Json::parse(raw,[](int depth,Json::parse_event_t,Json&){
            require(depth<=12,"update_invalid");
            return true;
        },false);
        require(release.is_object() && release.contains("draft") && release["draft"]==false &&
                release.contains("prerelease") && release["prerelease"]==false &&
                release.contains("assets") && release["assets"].is_array(),"update_invalid");
        string version=text(release,"tag_name");
        if(version.starts_with("v")) version.erase(0,1);
        bool found=false;
        for(auto& item:release.at("assets"))
            if(text(item,"name")=="KrenexMC-Setup.exe" && text(item,"state")=="uploaded") found=true;
        auto target=parse(version),installed=parse(current);
        require(target<=installed || found,"update_asset");
        return {{"success",true},{"current",current},{"version",version},{"online",true},
                {"state",target>installed?"newer":target==installed?"current":"older"}};
    }
    if (!url.empty()) return inspect(request(url+"updates.json","",nullptr,limit),true);
    auto file=child(base,"updates.json");
    if (fs::exists(file)) return inspect(readSmall(file),false);
    return {{"success",true},{"current",current},{"state","unconfigured"}};
}
} // namespace km::updates
