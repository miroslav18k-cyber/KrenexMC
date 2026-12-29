#define SETUP_TESTS
#include "setup.cpp"
#include <iostream>
using namespace setup;

template<class Fn> void rejected(Fn action) {
    try { action(); } catch(const Problem&){return;} catch(const Error&){return;}
    throw Error("Operation should have failed");
}

int wmain() {
    Com com;
    auto id=wide(uniqueId());
    auto base=fs::temp_directory_path()/(L"KrenexMC-test-"+id);
    auto leaf=L"Software\\KrenexMC-test-"+id;
    Config c{base/L"Тест KrenexMC",base/"Data",base/"desktop"/"KrenexMC.lnk",
        base/"menu"/"KrenexMC.lnk",leaf+L"\\App"};
    int result=1;
    try {
        require(fs::create_directory(base),"isolated dir");
        const Checks ok{true,true,spaceNeeded};
        for (auto test:{Checks{false,true,spaceNeeded},Checks{true,false,spaceNeeded},Checks{true,true,spaceNeeded-1}})
            rejected([&]{test.verify();});
        rejected([]{verify("changed",7,bundleHash);});
        auto bad=c;
        bad.dir=base/"Data"/"game";
        rejected([&]{bad.validate();});
        bad.dir=base/"occupied";
        writeFile(bad.dir/"keep.txt","important");
        rejected([&]{bad.validate();});
        std::cout<<"PASS OS, required runtime, disk, integrity, user-data path, occupied directory\n";
        writeFile(c.data/"launcher.json","fake-account");
        writeFile(c.data/"game"/"saves"/"world.dat","world");
        auto keep=fileHash(c.data/"launcher.json");
        auto stop=[](int step){if (step>=78) throw Error("cancel");};
        auto proceed=[](int){};
        rejected([&]{install(c,ok,stop);});
        require(!fs::exists(c.dir) && !c.registered(),"fresh rollback");
        writeFile(c.desktop,"foreign");
        rejected([&]{install(c,ok,proceed);});
        require(!fs::exists(c.dir) && !c.registered() && fs::file_size(c.desktop)==7,"foreign link");
        fs::remove(c.desktop);
        install(c,ok,proceed);
        require(c.registered() && c.get(L"DisplayVersion")==version && fs::exists(c.start) && fs::exists(c.desktop)
            && fileHash(c.dir/"Uninstall.exe",64)==removalHash,"fresh install");
        std::cout<<"PASS isolated install, real shell links, private HKCU key, foreign link, cancellation\n";
        auto exe=c.dir/"KrenexMC.exe";
        auto original=fileHash(exe,64);
        writeFile(exe,"previous");
        writeFile(c.dir/"unrelated.txt","unowned");
        fs::remove(c.dir/"launcher.css");
        io(RegSetKeyValueW(HKEY_CURRENT_USER,c.key.c_str(),L"DisplayVersion",REG_SZ,L"0.9",8)==ERROR_SUCCESS);
        c.en=true;
        c.desktopLink=false;
        rejected([&]{install(c,ok,[](int step){if(step==96) throw Error("cancel");});});
        require(fs::file_size(exe)==8 && fs::exists(c.desktop) && !fs::exists(c.dir/"launcher.css") &&
                c.get(L"DisplayVersion")==L"0.9","late rollback");
        install(c,ok,proceed);
        require(fileHash(exe,64)==original && fs::exists(c.dir/"launcher.css") && !fs::exists(c.desktop)
            && c.get(L"DisplayVersion")==version && c.get(L"Language")==L"en","upgrade");
        writeFile(c.dir/"bridge.js","broken");
        install(c,ok,proceed);
        require(fs::file_size(c.dir/"bridge.js")>100,"repair");
        {
            Handle busy(CreateFileW((c.dir/"launcher.js").c_str(),GENERIC_READ,0,nullptr,OPEN_EXISTING,0,nullptr));
            require(bool(busy),"lock");
            rejected([&]{uninstall(c);});
            require(fs::exists(exe) && c.registered() && fs::exists(c.start),"busy rollback");
        }
        uninstall(c);
        require(!c.registered() && !fs::exists(exe) && !fs::exists(c.start) && !fs::exists(c.dir/"Uninstall.exe")
            && fs::file_size(c.dir/"unrelated.txt")==7 && fileHash(c.data/"launcher.json")==keep &&
            fs::file_size(c.data/"game"/"saves"/"world.dat")==5,"uninstall preservation");
        std::cout<<"PASS update, repair, late rollback, locked file, uninstall, retained settings, saves and unowned files\n";
        std::cout<<"Machine checks OS="<<windowsReady()<<" WebView2="<<runtimeReady()<<" disk="<<(available(base)>=spaceNeeded)<<"\n";
        if (windowsReady() && runtimeReady() && available(base)>=spaceNeeded) {
            c.dir=base/"wizard";
            ui::Wizard w(c);
            w.create(GetModuleHandleW(nullptr));
            auto press=[&](int id){SendMessageW(w.window,WM_COMMAND,id,0);};
            press(ui::next);
            press(ui::first);
            require(!w.c.en && w.page==1,"Russian");
            press(ui::second);
            require(w.c.en,"English");
            press(ui::next);
            press(ui::next);
            press(ui::second);
            press(ui::next);
            require(w.page==4 && w.message.empty(),"system checks");
            press(ui::next);
            require(w.page==5,"progress");
            auto until=GetTickCount64()+15000;
            while(w.running && GetTickCount64()<until) {
                MSG msg{};
                while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)) DispatchMessageW(&msg);
                Sleep(10);
            }
            require(w.page==6 && w.success && w.shown==100 && !fs::exists(c.start),"wizard");
            press(ui::next);
            uninstall(w.c);
            require(!fs::exists(c.dir),"wizard cleanup");
            std::cout<<"PASS native wizard, RU/EN, 7 steps, worker, progress, finish\n";
        }
        auto exePath=module().parent_path()/"KrenexMC-Native-Setup.exe";
        writeFile(exePath.parent_path()/"native-tested.sha256",fileHash(exePath,64));
        std::cout<<"PASS resources of the final setup executable\n";
        result=0;
    } catch(const Problem& p) {std::cerr<<"FAIL "<<utf8(p.en)<<"\n";}
      catch(const std::exception& e) {std::cerr<<"FAIL "<<e.what()<<"\n";}
    RegDeleteKeyW(HKEY_CURRENT_USER,c.key.c_str());
    RegDeleteKeyW(HKEY_CURRENT_USER,leaf.c_str());
    if(base.parent_path()==fs::temp_directory_path() && base.filename()==L"KrenexMC-test-"+id)
        fs::remove_all(base);
    return result;
}
