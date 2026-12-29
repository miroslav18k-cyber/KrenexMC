#include "core.hpp"
using namespace setup;

// The installed image must exit before Windows permits removing it.
int WINAPI wWinMain(HINSTANCE,HINSTANCE,LPWSTR args,int) {
    SetDefaultDllDirectories(LOAD_LIBRARY_SEARCH_SYSTEM32);
    Com com;
    bool en=PRIMARYLANGID(GetUserDefaultUILanguage())!=LANG_RUSSIAN;
    try {
        auto c=Config::current();
        en=c.en;
        c.validate();
        io(c.registered());
        auto exe=c.dir/"Uninstall.exe";
        if (!*args) {
            io(same(module(),exe));
            if (MessageBoxW(nullptr,en?L"Remove KrenexMC? Accounts, builds and settings will be kept.":
                L"Удалить KrenexMC? Аккаунты, сборки и настройки сохранятся.",L"KrenexMC",
                MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON2)!=IDYES) return 0;
            auto helper=fs::temp_directory_path()/("KrenexMC-remove-"+uniqueId()+".exe");
            io(CopyFileW(exe.c_str(),helper.c_str(),TRUE));
            io(fileHash(exe,64)==fileHash(helper,64));
            auto command=L"\""+helper.native()+L"\" "+std::to_wstring(GetCurrentProcessId());
            STARTUPINFOW si{sizeof(si)};
            PROCESS_INFORMATION pi{};
            io(CreateProcessW(helper.c_str(),command.data(),nullptr,nullptr,FALSE,0,nullptr,
                helper.parent_path().c_str(),&si,&pi));
            CloseHandle(pi.hThread);
            CloseHandle(pi.hProcess);
            return 0;
        }
        io(!same(module(),exe) && same(module().parent_path(),fs::temp_directory_path()) &&
            module().filename().native().starts_with(L"KrenexMC-remove-") && fileHash(module(),64)==fileHash(exe,64));
        Handle parent(OpenProcess(SYNCHRONIZE,FALSE,wcstoul(args,nullptr,10)));
        if (parent) io(WaitForSingleObject(parent.value,10000)==WAIT_OBJECT_0);
        uninstall(c);
        MessageBoxW(nullptr,en?L"KrenexMC removed. Your data is safe.":L"KrenexMC удалён. Ваши данные сохранены.",
            L"KrenexMC",MB_OK|MB_ICONINFORMATION);
        return 0;
    } catch(...) {
        MessageBoxW(nullptr,en?L"Removal failed. Close KrenexMC and check folder permissions.":
            L"Удаление не удалось. Закройте KrenexMC и проверьте права на папку.",L"KrenexMC",MB_OK|MB_ICONERROR);
        return 1;
    }
}
