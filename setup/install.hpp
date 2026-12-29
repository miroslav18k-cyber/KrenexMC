#pragma once
#include "core.hpp"

namespace setup {
#include "out/payload.hpp"
inline bool windowsReady() {
    using GetVersionFn=LONG (WINAPI*)(OSVERSIONINFOW*);
    auto fn=reinterpret_cast<GetVersionFn>(GetProcAddress(GetModuleHandleW(L"ntdll.dll"),"RtlGetVersion"));
    OSVERSIONINFOW os{sizeof(os)};
    SYSTEM_INFO info{};
    GetNativeSystemInfo(&info);
    return fn && fn(&os)==0 && os.dwMajorVersion>=10 && os.dwBuildNumber>=17763 &&
        info.wProcessorArchitecture==PROCESSOR_ARCHITECTURE_AMD64;
}
inline bool runtimeReady() {
    const wstring suffix=LR"(Microsoft\EdgeUpdate\Clients\{F3017226-FE2A-4295-8BDF-00C3A9A7E4C5})";
    for (auto& pv:{readValue(HKEY_LOCAL_MACHINE,L"SOFTWARE\\WOW6432Node\\"+suffix,L"pv"),
                   readValue(HKEY_CURRENT_USER,L"Software\\"+suffix,L"pv")})
        if (!pv.empty() && wcstoul(pv.c_str(),nullptr,10)>0) return true;
    return false;
}
inline uint64_t available(Path path) {
    while (!path.empty() && !fs::exists(path)) {
        if (path==path.parent_path()) return 0;
        path=path.parent_path();
    }
    ULARGE_INTEGER bytes{};
    return GetDiskFreeSpaceExW(path.c_str(),&bytes,nullptr,nullptr)?bytes.QuadPart:0;
}
struct Checks {
    bool os, runtime;
    uint64_t space;
    void verify() const {
        ensure(os,L"Нужна Windows 10 (1809) или новее, x64.",L"Windows 10 (1809) or newer, x64, is required.");
        ensure(runtime,L"Установите Microsoft Edge WebView2 Runtime и повторите проверку.",
                       L"Install Microsoft Edge WebView2 Runtime and check again.");
        ensure(space>=spaceNeeded,L"Недостаточно места на диске.",L"Not enough free disk space.");
    }
};
inline Checks checkSystem(const Config& c) {
    c.validate();
    return {windowsReady(),runtimeReady(),available(c.dir)};
}
inline void integrity(bool good) {
    ensure(good,L"Пакет повреждён. Загрузите установщик заново.",L"The package is damaged. Download the installer again.");
}
inline void verify(const char* data,size_t length,const string& expected) {
    Digest hash(BCRYPT_SHA256_ALGORITHM);
    hash.add(data,length);
    integrity(hash.finish()==expected);
}
inline std::string_view resource(int id,const string& expected) {
#ifdef SETUP_TESTS
    // Inspect resources of the actual self-extracting EXE without launching it.
    static HMODULE image=LoadLibraryExW((module().parent_path()/"KrenexMC-Native-Setup.exe").c_str(),
        nullptr,LOAD_LIBRARY_AS_DATAFILE_EXCLUSIVE|LOAD_LIBRARY_AS_IMAGE_RESOURCE);
    integrity(image!=nullptr);
#else
    HMODULE image=nullptr;
#endif
    auto item=FindResourceW(image,MAKEINTRESOURCEW(id),RT_RCDATA);
    integrity(item!=nullptr);
    auto len=SizeofResource(image,item);
    auto ptr=static_cast<const char*>(LockResource(LoadResource(image,item)));
    integrity(ptr && len);
    verify(ptr,len,expected);
    return {ptr,len};
}
struct Bundle {
    mz_zip_archive zip{};
    Bundle() {
        auto data=resource(101,bundleHash);
        integrity(mz_zip_reader_init_mem(&zip,data.data(),data.size(),0));
    }
    ~Bundle(){mz_zip_reader_end(&zip);}
    string read(const string& file) {
        string member="KrenexMC/"+file;
        int i=mz_zip_reader_locate_file(&zip,member.c_str(),nullptr,MZ_ZIP_FLAG_CASE_SENSITIVE);
        mz_zip_archive_file_stat stat{};
        integrity(i>=0 && mz_zip_reader_file_stat(&zip,i,&stat) && stat.m_uncomp_size<=spaceNeeded);
        string bytes(size_t(stat.m_uncomp_size),'\0');
        integrity(mz_zip_reader_extract_to_mem(&zip,i,bytes.data(),bytes.size(),0));
        return bytes;
    }
};
using Notify=std::function<void(int)>;
inline void install(const Config& c,const Checks& checks,const Notify& progress) {
    Exclusive guard(c);
    checks.verify();
    progress(2);
    Bundle bundle;
    auto removal=resource(102,removalHash);
    progress(8);
    bool created=!fs::exists(c.dir),assets=!fs::exists(c.dir/"assets");
    try {
        std::vector<std::pair<Path,std::unique_ptr<TempFile>>> prepared;
        auto stage=[&](const string& file,std::string_view data) {
            auto dest=child(c.dir,file);
            auto tmp=std::make_unique<TempFile>(dest);
            std::ofstream output(tmp->path,std::ios::binary);
            output.write(data.data(),data.size());
            output.close();
            io(output.good());
            verify(data.data(),data.size(),fileHash(tmp->path,64));
            prepared.emplace_back(dest,std::move(tmp));
            progress(8+int(60*prepared.size()/(std::size(owned)+1)));
        };
        for(auto file:owned) stage(file,bundle.read(file));
        stage("Uninstall.exe",removal);
        Transaction tx;
        int n=0;
        for (auto& [dest,tmp]:prepared) {
            tx.replace(dest,tmp->path);
            progress(68+int(24*++n/prepared.size()));
        }
        shortcuts(tx,c);
        progress(96);
        registration(c);
        tx.commit();
    } catch (...) {
        if(assets) RemoveDirectoryW((c.dir/"assets").c_str());
        if(created) RemoveDirectoryW(c.dir.c_str());
        throw;
    }
}
} // namespace setup
