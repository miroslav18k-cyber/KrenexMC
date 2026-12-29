#include "launcher.hpp"
#include "frame.hpp"
#include <WebView2.h>
#include <thread>

namespace {
using namespace km;
constexpr UINT Ready = WM_APP + 1;
HWND window = nullptr;
ICoreWebView2Controller* controller = nullptr;
ICoreWebView2* web = nullptr;
std::unique_ptr<Launcher> launcher;
std::atomic_int pending = 0;
wstring page;
WindowFrame frame;

void startupError() {
    MessageBoxW(window,L"Не удалось открыть интерфейс KrenexMC.\nУстановите или восстановите Microsoft Edge WebView2 Runtime (x64) с сайта Microsoft и заново откройте KrenexMC.",
                L"KrenexMC", MB_ICONERROR);
    PostMessageW(window, WM_CLOSE, 0, 0);
}

// Small COM event adapter. All WebView2 access stays on the window thread.
template<class Interface, class A, class B>
class Handler final : public Interface {
    std::atomic_ulong refs{1};
    IID type{};
    std::function<void(A,B)> fn;
public:
    Handler(const wchar_t* id, std::function<void(A,B)> callback) : fn(std::move(callback)) {
        IIDFromString(id, &type);
    }
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** result) override {
        if (!result) return E_POINTER;
        *result = nullptr;
        if (riid != IID_IUnknown && riid != type) return E_NOINTERFACE;
        *result = static_cast<Interface*>(this);
        AddRef();
        return S_OK;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return ++refs; }
    ULONG STDMETHODCALLTYPE Release() override {
        ULONG n = --refs;
        if (!n) delete this;
        return n;
    }
    HRESULT STDMETHODCALLTYPE Invoke(A a, B b) override {
        try { fn(a,b); return S_OK; }
        catch (...) { return E_FAIL; }
    }
};
void resize() {
    if (!controller || IsIconic(window)) return;
    RECT rect{};
    GetClientRect(window,&rect);
    rect.top = std::min<LONG>(frame.height(), rect.bottom);
    controller->put_Bounds(rect);
}
void reply(const Json& id, const Json& result) {
    auto packet = wide(Json{{"id",id},{"result",result}}.dump(-1,' ',false,Json::error_handler_t::replace));
    if (web) web->PostWebMessageAsJson(packet.c_str());
}
void onMessage(ICoreWebView2*, ICoreWebView2WebMessageReceivedEventArgs* args) {
    LPWSTR raw = nullptr;
    if (FAILED(args->get_Source(&raw))) return;
    bool local = raw && page == raw;
    CoTaskMemFree(raw);
    if (!local || FAILED(args->get_WebMessageAsJson(&raw)) || !raw) return;
    struct MessageBuffer {
        LPWSTR raw;
        wstring chars;
        string bytes;
        ~MessageBuffer() {
            SecureZeroMemory(raw,wcslen(raw)*sizeof(wchar_t));
            CoTaskMemFree(raw);
            SecureZeroMemory(chars.data(),chars.size()*sizeof(wchar_t));
            SecureZeroMemory(bytes.data(),bytes.size());
        }
    } buffer{raw,{},{}};
    if (wcslen(raw) > 1024*1024) return;
    buffer.chars=raw;
    buffer.bytes=utf8(buffer.chars);
    auto msg = Json::parse(buffer.bytes,[](int depth,Json::parse_event_t,Json&){
        if (depth>16) throw Error("Слишком сложный запрос.");
        return true;
    },false);
    if (!msg.is_object() || !msg["id"].is_number_unsigned() || !msg["args"].is_array()) return;
    auto method = text(msg,"method");
    const Json id=msg["id"];
    if (!accepts(method,msg.at("args"))) { reply(id,failure("Недопустимый запрос к KrenexMC.")); return; }
    if (method=="get_activity") { reply(msg["id"],launcher->activity.get()); return; }
    if (method=="toggle_fullscreen") { frame.toggleScreen(window); resize(); reply(msg["id"],ok()); return; }
    if (pending >= 8) { reply(msg["id"],failure("Дождитесь завершения операции.")); return; }
    ++pending;
    try {
        auto packet=std::make_unique<Json>(Json::array({id,failure("Ошибка выполнения операции.")}));
        std::thread([msg=std::move(msg),packet=std::move(packet)]() mutable {
            try {
                packet->at(1)=launcher->invoke(text(msg,"method"),msg.at("args"));
            } catch (...) { /* Return the preallocated failure to the waiting UI. */ }
            if (PostMessageW(window,Ready,0,reinterpret_cast<LPARAM>(packet.get()))) packet.release();
            else --pending;
        }).detach();
    } catch (...) { --pending; reply(id,failure("Не удалось начать операцию. Повторите попытку.")); }
}

void onController(HRESULT hr, ICoreWebView2Controller* created) {
    if (FAILED(hr) || !created) return startupError();
    controller = created;
    controller->AddRef();
    if (FAILED(controller->get_CoreWebView2(&web))) return startupError();
    ICoreWebView2Settings* settings = nullptr;
    if (SUCCEEDED(web->get_Settings(&settings))) {
        settings->put_AreDevToolsEnabled(FALSE);
        settings->put_AreDefaultContextMenusEnabled(FALSE);
        settings->put_IsStatusBarEnabled(FALSE);
        settings->put_IsZoomControlEnabled(FALSE);
        settings->put_AreHostObjectsAllowed(FALSE);
        settings->Release();
    }
    EventRegistrationToken token{};
    auto* nav = new Handler<ICoreWebView2NavigationStartingEventHandler,ICoreWebView2*,ICoreWebView2NavigationStartingEventArgs*>(
        L"{9adbe429-f36d-432b-9ddc-f8881fbd76e3}", [](auto*,auto* event){
            LPWSTR url = nullptr;
            event->get_Uri(&url);
            if (!url || page != url) event->put_Cancel(TRUE);
            CoTaskMemFree(url);
        });
    hr = web->add_NavigationStarting(nav,&token);
    nav->Release();
    if (FAILED(hr)) return startupError();
    auto* popup = new Handler<ICoreWebView2NewWindowRequestedEventHandler,ICoreWebView2*,ICoreWebView2NewWindowRequestedEventArgs*>(
        L"{d4c185fe-c81c-4989-97af-2d3fa7ab5651}", [](auto*,auto* event){
            event->put_Handled(TRUE);
            LPWSTR url = nullptr;
            BOOL user = FALSE;
            event->get_IsUserInitiated(&user);
            event->get_Uri(&url);
            static const std::wregex modLink(LR"(https://(modrinth\.com/mod/|www\.curseforge\.com/minecraft/mc-mods/)[a-zA-Z0-9_-]{1,160})");
            if (user && url && std::regex_match(url,modLink))
                ShellExecuteW(nullptr,L"open",url,nullptr,nullptr,SW_SHOW);
            CoTaskMemFree(url);
        });
    hr=web->add_NewWindowRequested(popup,&token);
    popup->Release();
    if (FAILED(hr)) return startupError();
    auto* message = new Handler<ICoreWebView2WebMessageReceivedEventHandler,ICoreWebView2*,ICoreWebView2WebMessageReceivedEventArgs*>(
        L"{57213f19-00e6-49fa-8e07-898ea01ecbd2}",onMessage);
    hr = web->add_WebMessageReceived(message,&token);
    message->Release();
    resize();
    controller->put_IsVisible(TRUE);
    if (FAILED(hr) || FAILED(web->Navigate(page.c_str()))) startupError();
}
void onEnvironment(HRESULT hr, ICoreWebView2Environment* env) {
    if (FAILED(hr) || !env) return startupError();
    auto* callback = new Handler<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler,
        HRESULT,ICoreWebView2Controller*>(L"{6c4819f3-c9b7-4260-8127-c9f5bde7f68c}",onController);
    hr = env->CreateCoreWebView2Controller(window,callback);
    callback->Release();
    if (FAILED(hr)) startupError();
}
LRESULT CALLBACK procedure(HWND hwnd, UINT message, WPARAM w, LPARAM l) {
    if (auto result = frame.handle(hwnd,message,w,l)) return *result;
    switch (message) {
    case WM_SIZE: resize(); return 0;
    case WM_GETMINMAXINFO:
        reinterpret_cast<MINMAXINFO*>(l)->ptMinTrackSize = {760,520};
        return 0;
    case WM_DPICHANGED: {
        auto rect = reinterpret_cast<RECT*>(l);
        SetWindowPos(hwnd,nullptr,rect->left,rect->top,rect->right-rect->left,
                     rect->bottom-rect->top,SWP_NOZORDER|SWP_NOACTIVATE);
        resize();
        return 0;
    }
    case Ready: {
        std::unique_ptr<Json> data(reinterpret_cast<Json*>(l));
        --pending;
        reply(data->at(0),data->at(1));
        return 0;
    }
    case WM_CLOSE:
        if (pending) {
            if (text(launcher->activity.get(),"stage")=="playing") ShowWindow(hwnd,SW_MINIMIZE);
            else MessageBoxW(hwnd,L"Дождитесь завершения текущей операции.",L"KrenexMC",MB_OK);
            return 0;
        }
        if (controller) { controller->Close(); controller->Release(); controller=nullptr; }
        if (web) { web->Release(); web=nullptr; }
        DestroyWindow(hwnd);
        return 0;
    case WM_DESTROY: PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(hwnd,message,w,l);
}

int start(HINSTANCE instance) {
    wchar_t file[32768]{};
    GetModuleFileNameW(nullptr,file,DWORD(std::size(file)));
    Path dir = Path(file).parent_path();
    const auto env = _wgetenv(L"LOCALAPPDATA");
    require(env != nullptr,"Каталог LOCALAPPDATA недоступен.");
    Path base = Path(env) / "KrenexMC";
    checkPath(base);
    fs::create_directories(base);
    checkPath(base/"launcher.lock");
    checkPath(base/"WebView");
    Handle lock(CreateFileW((base/"launcher.lock").c_str(),GENERIC_READ|GENERIC_WRITE,
                             FILE_SHARE_READ|FILE_SHARE_WRITE,nullptr,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr));
    require(lock && LockFile(lock.value,0,0,1,0),"KrenexMC уже запущен или папка недоступна.");
    launcher = std::make_unique<Launcher>(base);
    for (const auto* fileName:{"index.html","bridge.js","launcher.js","launcher.css","assets/hero.png"})
        require(fs::is_regular_file(dir/fileName),"Отсутствуют файлы KrenexMC. Запустите установщик для восстановления.");
    DWORD count = DWORD(std::size(file));
    require(SUCCEEDED(UrlCreateFromPathW((dir/"index.html").c_str(),file,&count,0)),"Не удалось открыть интерфейс.");
    page = file;
    HMODULE loader = LoadLibraryExW((dir/"WebView2Loader.dll").c_str(),nullptr,
                                     LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_SYSTEM32);
    require(loader != nullptr,"Не удалось загрузить WebView2Loader.dll. Запустите установщик для восстановления файлов KrenexMC.");
    auto create = reinterpret_cast<decltype(&CreateCoreWebView2EnvironmentWithOptions)>(
        GetProcAddress(loader,"CreateCoreWebView2EnvironmentWithOptions"));
    require(create!=nullptr,"Не удалось загрузить WebView2.");
    WNDCLASSEXW cls{sizeof(WNDCLASSEXW)};
    cls.hInstance=instance;
    cls.lpszClassName=L"KrenexMCHost";
    cls.lpfnWndProc=procedure;
    cls.hCursor=LoadCursorW(nullptr,IDC_ARROW);
    cls.hIcon=LoadIconW(instance,MAKEINTRESOURCEW(1));
    cls.hIconSm=static_cast<HICON>(LoadImageW(instance,MAKEINTRESOURCEW(1),IMAGE_ICON,
                           GetSystemMetrics(SM_CXSMICON),GetSystemMetrics(SM_CYSMICON),LR_SHARED));
    cls.hbrBackground=CreateSolidBrush(RGB(16,17,22));
    require(RegisterClassExW(&cls)!=0,"Не удалось зарегистрировать окно KrenexMC.");
    RECT work{};
    SystemParametersInfoW(SPI_GETWORKAREA,0,&work,0);
    int width=std::min(1200,int(work.right-work.left)), height=std::min(760,int(work.bottom-work.top));
    window=CreateWindowW(cls.lpszClassName,L"KrenexMC",WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN,
        (work.left+work.right-width)/2,(work.top+work.bottom-height)/2,width,height,
        nullptr,nullptr,instance,nullptr);
    require(window!=nullptr,"Не удалось создать окно KrenexMC.");
    SetWindowPos(window,nullptr,0,0,0,0,SWP_FRAMECHANGED|SWP_NOMOVE|SWP_NOSIZE|SWP_NOZORDER);
    ShowWindow(window,SW_SHOWNORMAL);
    auto* callback = new Handler<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler,
        HRESULT,ICoreWebView2Environment*>(L"{4e8a3389-c9d8-4bd2-b6b5-124fee6cc14d}",onEnvironment);
    HRESULT hr = create(nullptr,(base/"WebView").c_str(),nullptr,callback);
    callback->Release();
    if (FAILED(hr)) startupError();
    MSG msg{};
    while (GetMessageW(&msg,nullptr,0,0)>0) { TranslateMessage(&msg); DispatchMessageW(&msg); }
    return 0;
}
} // namespace

int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,LPWSTR,int) {
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    if (FAILED(CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED))) return 1;
    int result = 1;
    try { result = start(instance); }
    catch (const Error& e) { MessageBoxW(nullptr,wide(e.what()).c_str(),L"KrenexMC",MB_ICONWARNING); }
    catch (...) { MessageBoxW(nullptr,L"Не удалось открыть каталог KrenexMC.",L"KrenexMC",MB_ICONERROR); }
    CoUninitialize();
    return result;
}
