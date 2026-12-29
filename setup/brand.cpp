// Build-time sidebar renderer. The icon is the launcher's Win32 resource.
#define NOMINMAX
#include <windows.h>
#include <fstream>
#include <cmath>

int main() {
    constexpr int w=480,h=918;
    BITMAPINFO info{};
    info.bmiHeader={sizeof(BITMAPINFOHEADER),w,-h,1,32,BI_RGB};
    DWORD* pixels=nullptr;
    auto dc=CreateCompatibleDC(nullptr);
    auto bitmap=CreateDIBSection(dc,&info,DIB_RGB_COLORS,reinterpret_cast<void**>(&pixels),nullptr,0);
    auto icon=HICON(LoadImageW(nullptr,L"..\\cpp\\KrenexMC.ico",IMAGE_ICON,256,256,LR_LOADFROMFILE));
    if(!dc || !bitmap || !icon) return 1;
    auto original=SelectObject(dc,bitmap);
    constexpr int cols[]{4,3,2,3,1,1,3,2,4,5};
    for(int y=0;y<h;++y) for(int x=0;x<w;++x) {
        int glow=int(38*std::exp(-((x-240.)*(x-240.)+(y-280.)*(y-280.))/150000));
        if(y>=h-cols[x/48]*48 && x%48<46 && (h-y)%48<46) glow+=12;
        pixels[y*w+x]=((11+glow/3)<<16)|((16+glow)<<8)|(19+glow*3/4);
    }
    DrawIconEx(dc,132,225,icon,216,216,0,nullptr,DI_NORMAL);
    SetBkMode(dc,TRANSPARENT);
    auto label=[&](int top,int size,int weight,COLORREF color,LPCWSTR text) {
        auto font=CreateFontW(-size,0,0,0,weight,FALSE,FALSE,FALSE,DEFAULT_CHARSET,0,0,
                              ANTIALIASED_QUALITY,0,L"Segoe UI");
        auto prev=SelectObject(dc,font);
        SetTextColor(dc,color);
        RECT bounds{0,top,w,top+90};
        DrawTextW(dc,text,-1,&bounds,DT_CENTER|DT_SINGLELINE);
        SelectObject(dc,prev);
        DeleteObject(font);
    };
    label(466,56,700,RGB(238,246,245),L"KrenexMC");
    label(558,24,600,RGB(104,240,188),L"WINDOWS   /   X64");
    GdiFlush();
    BITMAPFILEHEADER head{};
    head.bfType=0x4d42;
    head.bfOffBits=sizeof(head)+sizeof(info.bmiHeader);
    head.bfSize=head.bfOffBits+w*h*4;
    std::ofstream file("out/inno/wizard.bmp",std::ios::binary);
    file.write(reinterpret_cast<char*>(&head),sizeof(head));
    file.write(reinterpret_cast<char*>(&info.bmiHeader),sizeof(info.bmiHeader));
    file.write(reinterpret_cast<char*>(pixels),w*h*4);
    file.close();
    SelectObject(dc,original);
    DeleteObject(bitmap); DeleteDC(dc); DestroyIcon(icon);
    return file.good()?0:1;
}
