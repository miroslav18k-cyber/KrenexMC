// Win32 contract tests. All messages target a private invisible test window.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include "frame.hpp"
#include <stdexcept>
#include <iostream>

namespace {
km::WindowFrame frame;
void check(bool ok, const char* label) {
    if (!ok) throw std::runtime_error(label);
}
LRESULT CALLBACK testWindow(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (auto result=frame.handle(h,m,w,l)) return *result;
    return DefWindowProcW(h,m,w,l);
}
void checkIcon(const wchar_t* file) {
    HMODULE module=LoadLibraryExW(file,nullptr,LOAD_LIBRARY_AS_IMAGE_RESOURCE|LOAD_LIBRARY_AS_DATAFILE);
    check(module!=nullptr,"Cannot read the EXE resources");
    HRSRC group=FindResourceW(module,MAKEINTRESOURCEW(1),RT_GROUP_ICON);
    check(group && SizeofResource(module,group)>=6,"Missing icon group");
    const auto* header=static_cast<const WORD*>(LockResource(LoadResource(module,group)));
    check(header && header[1]==1 && header[2]==16,"Expected 16 Windows icons");
    for (int size:{16,24,32,48,64,128,256}) {
        auto h=static_cast<HICON>(LoadImageW(module,MAKEINTRESOURCEW(1),IMAGE_ICON,size,size,0));
        check(h!=nullptr,"Cannot load icon");
        DestroyIcon(h);
    }
    FreeLibrary(module);
}
}
int wmain(int argc,wchar_t** argv) try {
    check(argc==2,"Specify the built EXE");
    checkIcon(argv[1]);
    WNDCLASSW cls{};
    cls.hInstance=GetModuleHandleW(nullptr);
    cls.lpfnWndProc=testWindow;
    cls.lpszClassName=L"KrenexFrameTest";
    check(RegisterClassW(&cls)!=0,"Test class");
    HWND h=CreateWindowExW(WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE,cls.lpszClassName,L"",WS_OVERLAPPEDWINDOW,
        100,100,1000,650,nullptr,nullptr,cls.hInstance,nullptr);
    check(h && !IsWindowVisible(h),"Test window");
    RECT bounds{};
    GetClientRect(h,&bounds);
    auto px=[&](int n){return MulDiv(n,GetDpiForWindow(h),96);};
    auto hit=[&](int x,int y){
        POINT pos{x,y};
        ClientToScreen(h,&pos);
        return SendMessageW(h,WM_NCHITTEST,0,MAKELPARAM(pos.x,pos.y));
    };
    check(frame.height()==px(40),"DPI scaling");
    check(hit(px(25),px(20))==HTSYSMENU && hit(px(200),px(20))==HTCAPTION,"Caption drag or menu");
    check(hit(1,1)==HTTOPLEFT && hit(150,1)==HTTOP && hit(bounds.right-1,1)==HTTOPRIGHT,"Top resize");
    check(hit(-1,160)==HTLEFT && hit(bounds.right,160)==HTRIGHT && hit(100,bounds.bottom)==HTBOTTOM,"Resize borders");
    check(hit(200,frame.height())==HTCLIENT,"WebView overlap");
    auto command=[&](int position, int expected, WPARAM action) {
        int x=bounds.right-px(position),y=px(20);
        check(hit(x,y)==expected,"Wrong caption button");
        SendMessageW(h,WM_NCLBUTTONDOWN,expected,0);
        SendMessageW(h,WM_LBUTTONUP,0,MAKELPARAM(x,y));
        MSG msg{};
        check(PeekMessageW(&msg,h,WM_SYSCOMMAND,WM_SYSCOMMAND,PM_REMOVE) && msg.wParam==action,"Wrong system command");
    };
    command(115,HTMINBUTTON,SC_MINIMIZE);
    command(69,HTMAXBUTTON,SC_MAXIMIZE);
    command(23,HTCLOSE,SC_CLOSE);
    check(!IsWindowVisible(h),"Unexpected UI");
    DestroyWindow(h);
    std::cout<<"PASS embedded icons, DPI, drag and resize regions, minimize/maximize/close commands\n";
    return 0;
} catch(const std::exception& e) {
    std::cerr<<"FAIL "<<e.what()<<'\n';
    return 1;
}
