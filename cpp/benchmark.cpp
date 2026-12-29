// Standalone benchmark. Run with the path to a freshly built KrenexMC folder.
#define NOMINMAX
#include <windows.h>
#include <tlhelp32.h>
#include <psapi.h>
#include <filesystem>
#include <fstream>
#include <string>
#include <iostream>
#include <set>
#include <vector>
#include <stdexcept>

namespace fs = std::filesystem;
std::string read(const fs::path& path) {
    std::ifstream in(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(in), {}};
}
struct Child {
    PROCESS_INFORMATION info{};
    ~Child() {
        if (!info.hProcess) return;
        TerminateProcess(info.hProcess, 0); // Only this disposable benchmark child.
        WaitForSingleObject(info.hProcess, 5000);
        CloseHandle(info.hProcess);
        CloseHandle(info.hThread);
    }
};
void sample(DWORD pid, ULONGLONG ms) {
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    PROCESSENTRY32W entry{sizeof(entry)};
    std::vector<PROCESSENTRY32W> rows;
    if (Process32FirstW(snapshot,&entry)) do {
        if (!_wcsicmp(entry.szExeFile,L"msedgewebview2.exe")) rows.push_back(entry);
    } while (Process32NextW(snapshot,&entry));
    CloseHandle(snapshot);
    std::set<DWORD> ids{pid};
    size_t before;
    do {
        before = ids.size();
        for (auto& row: rows) if (ids.contains(row.th32ParentProcessID)) ids.insert(row.th32ProcessID);
    } while (before!=ids.size());
    SIZE_T total=0, host=0, resident=0;
    unsigned count=0;
    for (auto id:ids) {
        HANDLE h=OpenProcess(PROCESS_QUERY_INFORMATION|PROCESS_VM_READ,FALSE,id);
        if (!h) continue;
        PROCESS_MEMORY_COUNTERS_EX mem{};
        if (GetProcessMemoryInfo(h,reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&mem),sizeof(mem))) {
            ++count;
            total+=mem.PrivateUsage;
            if (id==pid) { host=mem.PrivateUsage; resident=mem.WorkingSetSize; }
        }
        CloseHandle(h);
    }
    std::cout << ms << "," << count << "," << host/1024 << "," << total/1024 << "," << resident/1024 << std::endl;
}
int wmain(int argc, wchar_t** argv) try {
    if (argc!=2) throw std::runtime_error("Specify the folder with KrenexMC.exe.");
    auto root=fs::temp_directory_path()/(L"KrenexMC-bench-"+std::to_wstring(GetTickCount64())+L"-"+std::to_wstring(GetCurrentProcessId()));
    if (!fs::create_directory(root)) throw std::runtime_error("New folder required");
    auto copy=root/L"app";
    fs::create_directory(copy);
    for (auto f: {L"assets",L"launcher.js",L"bridge.js",L"launcher.css",L"index.html",L"WebView2Loader.dll",L"KrenexMC.exe"})
        fs::copy(fs::path(argv[1])/f,copy/f,fs::copy_options::recursive);
    auto js=read(copy/"launcher.js");
    const std::string hook="setLang(readLocal(\"lang\", settings.lang || currentLang));";
    if (js.find(hook)==std::string::npos) throw std::runtime_error("Readiness hook missing");
    js.insert(js.find(hook)+hook.size(),"document.body.getBoundingClientRect(); await api.create_build('Benchmark','1.20.1','Vanilla',null);");
    std::ofstream(copy/"launcher.js",std::ios::binary)<<js;
    std::cout<<"ReadyMs,Processes,HostPrivateKiB,TreePrivateKiB,HostWorkingSetKiB\n";
    for (int i=0;i<3;++i) {
        auto data=root/std::to_wstring(i);
        if (!fs::create_directory(data) || !SetEnvironmentVariableW(L"LOCALAPPDATA",data.c_str()))
            throw std::runtime_error("Cannot isolate data");
        auto marker=data/L"KrenexMC"/L"launcher.json";
        STARTUPINFOW si{sizeof(si)};
        si.dwFlags=STARTF_USESHOWWINDOW;
        si.wShowWindow=SW_HIDE;
        Child child;
        auto start=GetTickCount64();
        if (!CreateProcessW((copy/L"KrenexMC.exe").c_str(),nullptr,nullptr,nullptr,FALSE,0,nullptr,copy.c_str(),&si,&child.info))
            throw std::runtime_error("Cannot start benchmark copy");
        WIN32_FILE_ATTRIBUTE_DATA meta{};
        while (!GetFileAttributesExW(marker.c_str(),GetFileExInfoStandard,&meta) || meta.nFileSizeLow<260) {
            if (GetTickCount64()-start>30000 || WaitForSingleObject(child.info.hProcess,10)==WAIT_OBJECT_0)
                throw std::runtime_error("Readiness timeout");
        }
        auto ms=GetTickCount64()-start;
        if (read(marker).find("\"Benchmark\"")==std::string::npos) throw std::runtime_error("Unexpected marker");
        Sleep(3000);
        sample(child.info.dwProcessId,ms);
    }
    Sleep(1500);
    std::error_code ec;
    fs::remove_all(root,ec);
    if (ec) std::cerr<<"Temporary files left in "<<root<<'\n';
    return 0;
} catch(const std::exception& ex) {
    std::cerr<<ex.what()<<'\n';
    return 1;
}
