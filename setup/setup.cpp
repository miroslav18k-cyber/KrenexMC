#include "install.hpp"
#include <dwmapi.h>

namespace ui {
using namespace setup;
constexpr auto mint=RGB(97,240,190),paper=RGB(238,243,244),gray=RGB(153,166,178),
    panel=RGB(23,28,33),black=RGB(13,16,20),line=RGB(38,45,53);
constexpr UINT finished=WM_APP+1;
enum Id {next=101,back,cancel,pick,first,second,minimize,closeBox,launch,runtime};
constexpr int width=716,height=466;
struct Wizard {
    Config c;
    HWND window{};
    HICON logo{};
    int page=0,dpi=96,shown=0,shift=0;
    bool running=false,existing=false,animations=true;
    std::atomic<bool> stop{false};
    std::atomic<int> progress{0};
    std::thread task;
    wstring message,workerError;
    bool success=false;
    Checks checks{};
    explicit Wizard(Config config):c(std::move(config)),existing(c.registered()) {}
    ~Wizard(){if(task.joinable()) task.join();}
    LPCWSTR tr(LPCWSTR ru,LPCWSTR en) const {return c.en?en:ru;}
    int px(int x) const {return MulDiv(x,dpi,96);}
    void box(HDC dc,int x,int y,int w,int h,COLORREF color,int radius=0) {
        auto brush=CreateSolidBrush(color);
        auto old=SelectObject(dc,brush);
        auto pen=SelectObject(dc,GetStockObject(NULL_PEN));
        RoundRect(dc,px(x),px(y),px(x+w)+1,px(y+h)+1,px(radius),px(radius));
        SelectObject(dc,pen); SelectObject(dc,old); DeleteObject(brush);
    }
    void label(HDC dc,const wstring& value,int x,int y,int w,int h,int size,COLORREF color,
               int weight=400,UINT style=DT_LEFT|DT_SINGLELINE|DT_VCENTER) {
        RECT rect{px(x),px(y),px(x+w),px(y+h)};
        auto font=CreateFontW(-px(size),0,0,0,weight,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,
            CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
        auto old=SelectObject(dc,font);
        SetBkMode(dc,TRANSPARENT);
        SetTextColor(dc,color);
        DrawTextW(dc,value.c_str(),-1,&rect,style|DT_NOPREFIX|DT_END_ELLIPSIS);
        SelectObject(dc,old);
        DeleteObject(font);
    }
    void paint(HDC dc) {
        box(dc,0,0,width,height,black);
        box(dc,0,0,208,height,panel);
        DrawIconEx(dc,px(20),px(23),logo,px(38),px(38),0,nullptr,DI_NORMAL);
        label(dc,L"KrenexMC",68,18,139,32,21,paper,700);
        label(dc,wstring(L"Setup   /   ")+version,69,47,128,18,12,gray,500);
        LPCWSTR steps[]={tr(L"Начало",L"Welcome"),tr(L"Язык",L"Language"),tr(L"Папка",L"Location"),
            tr(L"Ярлыки",L"Shortcuts"),tr(L"Проверка",L"Requirements"),tr(L"Установка",L"Installation"),
            tr(L"Готово",L"Finish")};
        for (int i=0;i<7;i++) {
            int y=103+43*i;
            if (page==i) box(dc,13,y-6,182,37,RGB(28,54,48),15);
            box(dc,27,y,24,24,page>=i?mint:line,24);
            label(dc,page>i?L"✓":std::to_wstring(i+1),27,y,24,24,13,page>=i?black:gray,700,DT_SINGLELINE|DT_CENTER|DT_VCENTER);
            label(dc,steps[i],63,y-3,131,30,15,i==page?mint:i<page?paper:gray,550);
        }
        label(dc,L"Krenex Team",28,412,160,32,13,gray);
        LPCWSTR titles[]={tr(L"Добро пожаловать",L"Welcome to KrenexMC"),tr(L"Выберите язык",L"Choose a language"),
            tr(L"Папка установки",L"Installation folder"),tr(L"Быстрый доступ",L"Quick access"),
            tr(L"Проверка системы",L"System check"),tr(L"Установка KrenexMC",L"Installing KrenexMC"),
            tr(L"Всё готово",L"You're all set")};
        LPCWSTR details[]={
            existing?tr(L"Установщик обновит или восстановит KrenexMC. Настройки, аккаунты и сборки сохранятся.",
                L"Update or repair KrenexMC. Your settings, accounts and builds will be kept."):
                tr(L"Установите KrenexMC для своей учётной записи Windows. Права администратора не требуются.",
                   L"Install KrenexMC for your Windows account. Administrator rights are not required."),
            tr(L"Язык установки и удаления приложения.",L"Language for setup and removal."),
            existing?tr(L"Файлы будут восстановлены в текущей папке.",L"Files will be restored in the current folder."):
                tr(L"Выберите пустую папку на локальном диске.",L"Choose an empty folder on a local drive."),
            tr(L"Где создать ярлыки KrenexMC?",L"Where should we create shortcuts?"),
            tr(L"Установка для текущего пользователя",L"Installation for the current user"),
            tr(L"Проверяем пакет и устанавливаем файлы.",L"Verifying the package and installing files."),
            tr(L"Можно запустить KrenexMC. Данные игры хранятся отдельно от приложения.",
                L"KrenexMC is ready to launch. Game data is stored separately from the app.")};
        int y=shift;
        label(dc,L"WINDOWS   /   X64",244,53+y,420,21,12,mint,650);
        label(dc,titles[page],242,80+y,460,48,31,paper,700);
        label(dc,details[page],244,137+y,430,82,17,gray,400,DT_WORDBREAK);
        if (page==0 || page==6) {
            box(dc,244,232+y,434,86,panel,23);
            DrawIconEx(dc,px(261),px(247+y),logo,px(56),px(56),0,nullptr,DI_NORMAL);
            label(dc,L"KrenexMC",337,245+y,301,34,23,paper,700);
            label(dc,wstring(tr(L"Версия ",L"Version "))+version+L"   ·   Windows x64",338,280+y,315,23,14,mint,500);
        } else if(page==2) {
            box(dc,244,193,434,60,panel,16);
            label(dc,c.dir.native(),258,201,402,44,15,paper,400,DT_WORDBREAK|DT_EDITCONTROL);
        } else if(page==4) {
            auto check=[&](int n,bool good,const wstring& s) {
                label(dc,good?L"✓":L"×",244,178+n*33,28,31,18,good?mint:RGB(255,161,125),700);
                label(dc,s,275,178+n*33,405,31,15,paper);
            };
            check(0,checks.os,L"Windows 10 (1809)+   ·   x64");
            check(1,checks.runtime,L"Microsoft Edge WebView2 Runtime");
            check(2,checks.space>=spaceNeeded,wstring(tr(L"Место на диске   ·   ",L"Disk space   ·   "))+
                std::to_wstring((spaceNeeded+999999)/1000000)+tr(L" МБ",L" MB"));
        } else if(page==5) {
            label(dc,std::to_wstring(shown)+L"%",242,196,400,64,42,mint,650);
            box(dc,244,275,434,9,line,9);
            if(shown) box(dc,244,275,434*shown/100,9,mint,9);
            label(dc,stop?tr(L"Отменяем изменения…",L"Rolling back…"):
                shown<8?tr(L"Проверка SHA-256",L"Checking SHA-256"):shown<68?tr(L"Распаковка",L"Extracting"):
                    tr(L"Сохранение файлов и ярлыков",L"Saving files and shortcuts"),244,297,434,29,15,gray);
        }
        label(dc,message,244,330,434,62,14,RGB(255,171,134),400,DT_WORDBREAK);
        box(dc,244,393,434,1,line);
    }

    void button(int id,LPCWSTR title,int x,int y,int w,int h) {
        auto ctl=GetDlgItem(window,id);
        if (!ctl) ctl=CreateWindowW(L"BUTTON",title,WS_CHILD|WS_TABSTOP|BS_OWNERDRAW,0,0,0,0,
            window,HMENU(INT_PTR(id)),GetModuleHandleW(nullptr),nullptr);
        SetWindowTextW(ctl,title);
        MoveWindow(ctl,px(x),px(y),px(w),px(h),TRUE);
        ShowWindow(ctl,SW_SHOW);
        InvalidateRect(ctl,nullptr,FALSE);
    }
    void draw(DRAWITEMSTRUCT& b) {
        int id=b.CtlID;
        bool chosen=(page==1 && ((id==first && !c.en)||(id==second && c.en))) ||
            (page==3 && ((id==first && c.desktopLink)||(id==second && c.startLink)));
        bool primary=id==next;
        int w=MulDiv(b.rcItem.right,96,dpi),h=MulDiv(b.rcItem.bottom,96,dpi);
        wchar_t text[140]{};
        GetWindowTextW(b.hwndItem,text,140);
        box(b.hDC,0,0,w,h,black);
        auto bg=primary?mint:chosen?RGB(29,61,53):line;
        if (b.itemState & ODS_SELECTED) bg=primary?RGB(54,192,149):RGB(55,70,80);
        box(b.hDC,0,0,w-1,h-1,bg,14);
        label(b.hDC,(chosen?wstring(L"✓   "):L"")+text,2,0,w-4,h,15,primary?black:chosen?mint:paper,600,
              DT_SINGLELINE|DT_CENTER|DT_VCENTER);
        if ((b.itemState&ODS_FOCUS) && !(b.itemState&ODS_NOFOCUSRECT)) {
            RECT r=b.rcItem; InflateRect(&r,-4,-4); DrawFocusRect(b.hDC,&r);
        }
    }
    void show(int n,bool animate=true) {
        page=n;
        for(int i=next;i<=runtime;++i) ShowWindow(GetDlgItem(window,i),SW_HIDE);
        button(closeBox,L"×",660,12,40,32);
        button(minimize,L"−",614,12,40,32);
        if (page==1 || page==3) {
            button(first,page==1?L"Русский":tr(L"На рабочем столе",L"Desktop"),244,191,434,49);
            button(second,page==1?L"English":tr(L"В меню «Пуск»",L"Start menu"),244,251,434,49);
        }
        if (page==2 && !existing) button(pick,tr(L"Выбрать папку",L"Choose folder"),244,269,166,44);
        if (page==4 && !checks.runtime) button(runtime,L"WebView2   ↗",244,286,162,37);
        if (page>0 && page<5) button(back,tr(L"Назад",L"Back"),349,406,102,42);
        if (page!=6) button(cancel,tr(L"Отмена",L"Cancel"),244,406,96,42);
        else button(launch,tr(L"Запустить KrenexMC",L"Launch KrenexMC"),244,406,206,42);
        if (page!=5) {
            auto title=tr(L"Далее",L"Next");
            if (page==4) title=!message.empty()?tr(L"Проверить ещё раз",L"Check again"):
                existing?tr(L"Обновить / восстановить",L"Update / repair"):tr(L"Установить",L"Install");
            if (page==6) title=tr(L"Завершить",L"Finish");
            button(next,title,463,406,215,42);
            SetFocus(GetDlgItem(window,next));
        }
        shift=animate && animations?10:0;
        if (shift || running) SetTimer(window,1,16,nullptr);
        InvalidateRect(window,nullptr,FALSE);
    }
    void chooseFolder() {
        IFileOpenDialog* dialog=nullptr;
        io(SUCCEEDED(CoCreateInstance(CLSID_FileOpenDialog,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&dialog))));
        dialog->SetOptions(FOS_PICKFOLDERS|FOS_FORCEFILESYSTEM|FOS_PATHMUSTEXIST|FOS_DONTADDTORECENT);
        IShellItem* item=nullptr;
        if (SUCCEEDED(dialog->Show(window)) && SUCCEEDED(dialog->GetResult(&item))) {
            PWSTR path=nullptr;
            if (SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH,&path))) {
                c.dir=path;
                CoTaskMemFree(path);
            }
            item->Release();
        }
        dialog->Release();
    }
    wstring failure() const {
        try {throw;}
        catch(const Problem& reason){return tr(reason.ru,reason.en);}
        catch(...){return tr(L"Проверьте папку, свободное место и права доступа.",
                            L"Check the installation folder, disk space and permissions.");}
    }
    void begin() {
        stop=false;
        progress=shown=0;
        success=false;
        workerError.clear();
        task=std::thread([this]{
            Com com;
            try {
                install(c,checkSystem(c),[&](int pct) {
                    progress=pct;
                    if(stop.load()) throw Problem{L"Установка отменена.",L"Installation cancelled."};
                });
                success=true;
            } catch(...) {workerError=failure();}
            PostMessageW(window,finished,0,0);
        });
        running=true;
        show(5);
    }
    void action(int id) {
        if (id==cancel || id==closeBox) {
            if (!running) DestroyWindow(window);
            else if (progress<96) stop=true;
            return;
        }
        if (id==minimize) {ShowWindow(window,SW_MINIMIZE);return;}
        if (running) return;
        message.clear();
        try {
            if (id==runtime) {
                io(INT_PTR(ShellExecuteW(window,L"open",L"https://developer.microsoft.com/microsoft-edge/webview2/",
                    nullptr,nullptr,SW_SHOW))>32);
                return;
            }
            if(id==launch && page==6) {
                io(INT_PTR(ShellExecuteW(window,L"open",(c.dir/"KrenexMC.exe").c_str(),
                                         nullptr,c.dir.c_str(),SW_SHOW))>32);
                DestroyWindow(window);
                return;
            }
            if(id==pick) chooseFolder();
            if(id==first || id==second) {
                if(page==1) c.en=id==second;
                if(page==3) {
                    if(id==first) c.desktopLink=!c.desktopLink;
                    else c.startLink=!c.startLink;
                }
            }
            if(id==back && page>0) return show(page-1);
            if(id==next) {
                if (page==6) {DestroyWindow(window);return;}
                if (page==2) c.validate();
                if (page==3) {
                    checks=checkSystem(c);
                    page=4;
                    checks.verify();
                    return show(4);
                }
                if (page==4) {
                    checks=checkSystem(c);
                    checks.verify();
                    return begin();
                }
                return show(page+1);
            }
        } catch(...) {message=failure();}
        show(page,false);
        if (id==first || id==second) SetFocus(GetDlgItem(window,id));
    }
    void tick() {
        if (shift) shift-=2;
        if (running && (progress>=96 || stop)) {
            ShowWindow(GetDlgItem(window,cancel),SW_HIDE);
            ShowWindow(GetDlgItem(window,closeBox),SW_HIDE);
        }
        if (running && progress>shown) shown+=animations?std::max(1,(progress-shown)/5):progress-shown;
        if (!shift && !running) KillTimer(window,1);
        if (running && !task.joinable() && shown==100) {
            running=false;
            show(6);
        }
        InvalidateRect(window,nullptr,FALSE);
    }
    static LRESULT CALLBACK proc(HWND hwnd,UINT msg,WPARAM w,LPARAM l) {
        auto self=reinterpret_cast<Wizard*>(GetWindowLongPtrW(hwnd,GWLP_USERDATA));
        if(msg==WM_NCCREATE) {
            self=static_cast<Wizard*>(reinterpret_cast<CREATESTRUCTW*>(l)->lpCreateParams);
            SetWindowLongPtrW(hwnd,GWLP_USERDATA,LONG_PTR(self));
            self->window=hwnd;
        }
        if (!self) return DefWindowProcW(hwnd,msg,w,l);
        switch (msg) {
        case WM_NCHITTEST: {
            POINT pt{short(LOWORD(l)),short(HIWORD(l))};
            ScreenToClient(hwnd,&pt);
            if (pt.y<self->px(50) && pt.x<self->px(610)) return HTCAPTION;
            break;
        }
        case WM_ERASEBKGND:return 1;
        case WM_PAINT: {
            PAINTSTRUCT ps{};
            HDC dc=BeginPaint(hwnd,&ps),mem=CreateCompatibleDC(dc);
            int x=self->px(width),y=self->px(height);
            auto bmp=CreateCompatibleBitmap(dc,x,y);
            auto old=SelectObject(mem,bmp);
            self->paint(mem);
            BitBlt(dc,0,0,x,y,mem,0,0,SRCCOPY);
            SelectObject(mem,old);DeleteObject(bmp);DeleteDC(mem);
            EndPaint(hwnd,&ps);
            return 0;
        }
        case WM_DRAWITEM:self->draw(*reinterpret_cast<DRAWITEMSTRUCT*>(l));return TRUE;
        case WM_TIMER:self->tick();return 0;
        case WM_COMMAND:self->action(LOWORD(w));return 0;
        case WM_CLOSE:self->action(cancel);return 0;
        case WM_DESTROY:PostQuitMessage(0);return 0;
        case finished:
            self->task.join();
            if(self->success) self->progress=100;
            else {
                self->running=false;
                self->message=self->workerError;
                self->show(4);
            }
            return 0;
        }
        return DefWindowProcW(hwnd,msg,w,l);
    }

    void create(HINSTANCE instance) {
        WNDCLASSW cls{};
        cls.hInstance=instance;
        cls.lpszClassName=L"KrenexMC.Setup";
        cls.hCursor=LoadCursorW(nullptr,IDC_ARROW);
        cls.hIcon=logo=LoadIconW(instance,MAKEINTRESOURCEW(1));
        cls.lpfnWndProc=proc;
        io(RegisterClassW(&cls)!=0);
        RECT r{};
        SystemParametersInfoW(SPI_GETWORKAREA,0,&r,0);
        BOOL motion=TRUE;
        SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION,0,&motion,0);
        animations=motion;
        dpi=std::min<int>({int(GetDpiForSystem()),int(96*(r.right-r.left)/width),int(96*(r.bottom-r.top)/height)});
        io(CreateWindowExW(WS_EX_APPWINDOW,cls.lpszClassName,L"KrenexMC Setup",
            WS_POPUP|WS_SYSMENU|WS_MINIMIZEBOX|WS_CLIPCHILDREN,
            (r.left+r.right-px(width))/2,(r.top+r.bottom-px(height))/2,px(width),px(height),
            nullptr,nullptr,instance,this)!=nullptr);
        SetWindowRgn(window,CreateRoundRectRgn(0,0,px(width)+1,px(height)+1,px(23),px(23)),TRUE);
        show(0);
    }
    int run(HINSTANCE instance) {
        create(instance);
        ShowWindow(window,SW_SHOW);
        MSG msg{};
        while(GetMessageW(&msg,nullptr,0,0)>0) {
            if(msg.message==WM_KEYDOWN && msg.wParam==VK_ESCAPE) action(cancel);
            else if(msg.message==WM_KEYDOWN && msg.wParam==VK_RETURN) {
                if(auto ctl=GetFocus();ctl && GetParent(ctl)==window) SendMessageW(ctl,BM_CLICK,0,0);
            } else if(!IsDialogMessageW(window,&msg)) {
                TranslateMessage(&msg);DispatchMessageW(&msg);
            }
        }
        return success?0:1;
    }
};
} // namespace ui
#ifndef SETUP_TESTS
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,LPWSTR,int) {
    SetDefaultDllDirectories(LOAD_LIBRARY_SEARCH_SYSTEM32);
    setup::Com com;
    try {return ui::Wizard(setup::Config::current()).run(instance);}
    catch (...) {
        MessageBoxW(nullptr,PRIMARYLANGID(GetUserDefaultUILanguage())==LANG_RUSSIAN?
            L"Не удалось открыть установщик. Проверьте доступ к папкам пользователя.":
            L"Could not open setup. Check access to your user folders.",L"KrenexMC",MB_ICONERROR);
        return 1;
    }
}
#endif
