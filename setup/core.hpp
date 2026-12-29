#pragma once
#include "../cpp/base.hpp"
#include <shlobj.h>
#include <shobjidl.h>

namespace setup {
using namespace km;
#include "out/files.hpp"

struct Problem { const wchar_t *ru,*en; };
inline void ensure(bool ok,const wchar_t* ru,const wchar_t* en) {
    if (!ok) throw Problem{ru,en};
}
inline void io(bool ok) {
    ensure(ok,L"Не удалось изменить файлы. Закройте KrenexMC и проверьте права доступа.",
              L"Could not change files. Close KrenexMC and check folder permissions.");
}
struct Com {
    HRESULT hr=CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
    ~Com(){ if (SUCCEEDED(hr)) CoUninitialize(); }
};
struct Key {
    HKEY value=nullptr;
    ~Key(){if(value) RegCloseKey(value);}
};
inline wstring readValue(HKEY hive,const wstring& key,LPCWSTR name) {
    wchar_t buf[1024]{};
    DWORD bytes=sizeof(buf);
    auto rc=RegGetValueW(hive,key.c_str(),name,RRF_RT_REG_SZ,nullptr,buf,&bytes);
    return rc==ERROR_SUCCESS ? buf:L"";
}
inline Path known(REFKNOWNFOLDERID id) {
    PWSTR value=nullptr;
    io(SUCCEEDED(SHGetKnownFolderPath(id,KF_FLAG_DEFAULT,nullptr,&value)));
    Path path(value);
    CoTaskMemFree(value);
    return path;
}
inline Path module() {
    wchar_t exe[32768]{};
    io(GetModuleFileNameW(nullptr,exe,DWORD(std::size(exe)))>0);
    return exe;
}
inline bool same(const Path& a,const Path& b) {
    return _wcsicmp(a.lexically_normal().c_str(),b.lexically_normal().c_str())==0;
}
struct Config {
    Path dir,data,desktop,start;
    wstring key;
    bool desktopLink=true,startLink=true,en=false;
    wstring get(LPCWSTR name) const {return readValue(HKEY_CURRENT_USER,key,name);}
    bool registered() const {return get(L"Owner")==L"KrenexMC.Setup.1";}
    void load() {
        if (registered()) {
            dir=get(L"InstallLocation");
            desktopLink=get(L"Desktop")==L"1";
            startLink=get(L"Start")==L"1";
            en=get(L"Language")==L"en";
        }
    }
    static Config current() {
        auto local=known(FOLDERID_LocalAppData);
        Config c{local/"Programs"/"KrenexMC",local/"KrenexMC",
            known(FOLDERID_Desktop)/"KrenexMC.lnk",known(FOLDERID_Programs)/"KrenexMC.lnk",
            LR"(Software\Microsoft\Windows\CurrentVersion\Uninstall\KrenexMC)"};
        c.en=PRIMARYLANGID(GetUserDefaultUILanguage())!=LANG_RUSSIAN;
        c.load();
        return c;
    }
    void validate() const {
        auto path=dir.lexically_normal();
        ensure(dir.is_absolute() && !dir.filename().empty() && path==dir && dir.native().size()<196 &&
            dir.root_name().native().size()==2 && GetDriveTypeW(dir.root_path().c_str())==DRIVE_FIXED,
            L"Выберите папку на локальном диске.",L"Choose a folder on a local drive.");
        Path parent=dir.root_path();
        for(auto& part:dir.relative_path()) {
            safeName(str(part));
            parent/=part;
            checkPath(parent);
            io(!same(parent,data));
        }
        Key existing;
        auto result=RegOpenKeyExW(HKEY_CURRENT_USER,key.c_str(),0,KEY_READ,&existing.value);
        if (result==ERROR_SUCCESS) {
            ensure(registered() && same(dir,Path(get(L"InstallLocation"))),
                L"Используйте папку зарегистрированной установки.",L"Use the registered installation folder.");
        } else {
            io(result==ERROR_FILE_NOT_FOUND || result==ERROR_PATH_NOT_FOUND);
            ensure(!fs::exists(dir) || (fs::is_directory(dir) && fs::is_empty(dir)),
                L"Для новой установки выберите пустую папку.",L"Choose an empty folder for a new installation.");
        }
        checkPath(dir/"assets");
    }
};

// Each file is moved on its own volume. Never recursively erase the install
// directory. Retain backups if another program prevents rollback.
class Transaction {
    struct Entry { Path dest,backup; bool saved=false,published=false; };
    std::vector<Entry> changes;
    bool committed=false;
public:
    void replace(const Path& dest, const Path& source={}) {
        checkPath(dest.parent_path());
        checkPath(dest);
        auto& e=changes.emplace_back(Entry{dest,dest.parent_path()/(uniqueId()+".bak")});
        if (fs::exists(dest)) {
            io(fs::is_regular_file(dest));
            io(MoveFileExW(dest.c_str(),e.backup.c_str(),MOVEFILE_WRITE_THROUGH));
            e.saved=true;
        }
        if (!source.empty()) {
            io(MoveFileExW(source.c_str(),dest.c_str(),MOVEFILE_WRITE_THROUGH));
            e.published=true;
        }
    }
    void commit(){ committed=true; }
    ~Transaction() {
        for(auto it=changes.rbegin();it!=changes.rend();++it) {
            if (committed) {
                if (it->saved) DeleteFileW(it->backup.c_str());
            } else {
                if (it->published) DeleteFileW(it->dest.c_str());
                if (it->saved) MoveFileExW(it->backup.c_str(),it->dest.c_str(),MOVEFILE_WRITE_THROUGH);
            }
        }
    }
};

struct Link {
    IShellLinkW* link=nullptr;
    IPersistFile* file=nullptr;
    void init() {
        io(SUCCEEDED(CoCreateInstance(CLSID_ShellLink,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&link))));
        io(SUCCEEDED(link->QueryInterface(IID_PPV_ARGS(&file))));
    }
    ~Link(){ if (file) file->Release(); if(link) link->Release(); }
};
inline void shortcut(Transaction& tx,const Config& c,const Path& path,bool wanted,bool previouslyOwned) {
    if (!wanted && !previouslyOwned) return;
    checkPath(path.parent_path());
    checkPath(path);
    auto exe=c.dir/"KrenexMC.exe";
    if (fs::exists(path)) {
        Link current;
        current.init();
        wchar_t target[32768]{};
        bool ours=previouslyOwned && SUCCEEDED(current.file->Load(path.c_str(),STGM_READ)) &&
            current.link->GetPath(target,DWORD(std::size(target)),nullptr,SLGP_RAWPATH)==S_OK && same(target,exe);
        if (!ours && !wanted) return;
        ensure(ours,L"Ярлык с таким именем уже существует. Снимите соответствующий флажок.",
                    L"A different shortcut exists with this name. Clear its checkbox.");
    }
    if (!wanted) {
        if (previouslyOwned && fs::exists(path)) tx.replace(path);
        return;
    }
    TempFile staging(path);
    staging.path.replace_extension(".lnk");
    {
        Link s;
        s.init();
        io(SUCCEEDED(s.link->SetPath(exe.c_str())) && SUCCEEDED(s.link->SetWorkingDirectory(c.dir.c_str())) &&
            SUCCEEDED(s.link->SetIconLocation(exe.c_str(),0)) && SUCCEEDED(s.file->Save(staging.path.c_str(),TRUE)));
    }
    tx.replace(path,staging.path);
}
inline void shortcuts(Transaction& tx,const Config& c,bool remove=false) {
    shortcut(tx,c,c.desktop,!remove && c.desktopLink,c.get(L"Desktop")==L"1");
    shortcut(tx,c,c.start,!remove && c.startLink,c.get(L"Start")==L"1");
}

inline void registration(const Config& c) {
    auto slash=c.key.rfind(L'\\');
    auto name=c.key.substr(slash+1), ready=wide(uniqueId()), old=wide(uniqueId());
    Key parent;
    io(RegCreateKeyExW(HKEY_CURRENT_USER,c.key.substr(0,slash).c_str(),0,nullptr,0,KEY_READ|KEY_WRITE,
        nullptr,&parent.value,nullptr)==ERROR_SUCCESS);
    bool saved=false;
    try {
        {
            Key key;
            io(RegCreateKeyExW(parent.value,ready.c_str(),0,nullptr,0,KEY_WRITE,nullptr,&key.value,nullptr)==ERROR_SUCCESS);
            auto put=[&](LPCWSTR field,const wstring& v){
                io(RegSetValueExW(key.value,field,0,REG_SZ,reinterpret_cast<const BYTE*>(v.c_str()),
                    DWORD((v.size()+1)*sizeof(wchar_t)))==ERROR_SUCCESS);
            };
            put(L"Owner",L"KrenexMC.Setup.1");
            put(L"DisplayName",L"KrenexMC");
            put(L"DisplayVersion",version);
            put(L"Publisher",L"Krenex Team");
            put(L"InstallLocation",c.dir.native());
            put(L"DisplayIcon",(c.dir/"KrenexMC.exe").native());
            put(L"UninstallString",L"\""+(c.dir/"Uninstall.exe").native()+L"\"");
            put(L"Language",c.en?L"en":L"ru");
            put(L"Desktop",c.desktopLink?L"1":L"0");
            put(L"Start",c.startLink?L"1":L"0");
            DWORD flag=1;
            for(auto field:{L"NoModify",L"NoRepair"})
                io(RegSetValueExW(key.value,field,0,REG_DWORD,reinterpret_cast<BYTE*>(&flag),sizeof(flag))==ERROR_SUCCESS);
        }
        if (c.registered()) {
            io(RegRenameKey(parent.value,name.c_str(),old.c_str())==ERROR_SUCCESS);
            saved=true;
        }
        io(RegRenameKey(parent.value,ready.c_str(),name.c_str())==ERROR_SUCCESS);
    } catch(...) {
        if(saved) RegRenameKey(parent.value,old.c_str(),name.c_str());
        RegDeleteKeyW(parent.value,ready.c_str());
        throw;
    }
    if(saved) RegDeleteKeyW(parent.value,old.c_str());
}

struct Exclusive {
    Handle mutex{CreateMutexW(nullptr,FALSE,L"Local\\KrenexMC.Setup.1")};
    Handle app;
    explicit Exclusive(const Config& c) {
        io(mutex && GetLastError()!=ERROR_ALREADY_EXISTS);
        c.validate();
        auto lock=c.data/"launcher.lock";
        if(fs::exists(lock)) {
            checkPath(lock);
            app.value=CreateFileW(lock.c_str(),GENERIC_READ,0,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
            ensure(bool(app),L"Сначала закройте KrenexMC.",L"Close KrenexMC first.");
        }
    }
};
inline void uninstall(const Config& c) {
    Exclusive guard(c);
    io(c.registered());
    {
        Transaction tx;
        for(auto file:owned) tx.replace(child(c.dir,file));
        tx.replace(c.dir/"Uninstall.exe");
        shortcuts(tx,c,true);
        io(RegDeleteKeyW(HKEY_CURRENT_USER,c.key.c_str())==ERROR_SUCCESS);
        tx.commit();
    }
    RemoveDirectoryW((c.dir/"assets").c_str());
    RemoveDirectoryW(c.dir.c_str());
}
} // namespace setup
