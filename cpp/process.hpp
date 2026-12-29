#pragma once
#include "base.hpp"

namespace km {
inline wstring quoteArg(const string& arg) {
    wstring result = L"\"";
    unsigned slashes = 0;
    for (auto c : wide(arg)) {
        if (c == L'\\') { ++slashes; continue; }
        result.append(c == L'"' ? 2*slashes+1 : slashes, L'\\');
        slashes = 0;
        result += c;
    }
    result.append(2*slashes,L'\\');
    return result + L"\"";
}
struct Execution {
    DWORD code;
    string output;
};

inline Execution run(const Path& exe, const Strings& args, const Path& cwd,
                     const Path& log = {}, const string& secret = "", const Report& started = {}) {
    wstring line = quoteArg(str(exe));
    for (const auto& a : args) line += L" " + quoteArg(a);
    require(line.size() < 32767,"Слишком длинный путь к игре или библиотекам.");
    SECURITY_ATTRIBUTES security{sizeof(SECURITY_ATTRIBUTES),nullptr,TRUE};
    Handle reader,writer;
    require(CreatePipe(&reader.value,&writer.value,&security,0) &&
            SetHandleInformation(reader.value,HANDLE_FLAG_INHERIT,0),"Не удалось открыть журнал процесса.");
    Handle input(CreateFileW(L"NUL",GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,&security,OPEN_EXISTING,0,nullptr));
    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    startup.dwFlags = STARTF_USESTDHANDLES;
    startup.hStdOutput = startup.hStdError = writer.value;
    startup.hStdInput = input.value;
    PROCESS_INFORMATION process{};
    BOOL done = CreateProcessW(exe.c_str(),line.data(),nullptr,nullptr,TRUE,CREATE_NO_WINDOW,
                                nullptr,cwd.c_str(),&startup,&process);
    SecureZeroMemory(line.data(),line.size()*sizeof(wchar_t));
    require(done,"Не удалось запустить Java. Проверьте установку.");
    Handle childProcess(process.hProcess), thread(process.hThread);
    writer.reset();
    if (started) started("playing",0,0);
    std::array<char,8192> buf;
    string pending;
    bool truncated=false;
    auto write = [&](string msg){
        if (secret.size()>1) replaceAll(msg,secret,"[hidden]");
        logLine(log,msg);
    };
    DWORD n=0;
    while (ReadFile(reader.value,buf.data(),DWORD(buf.size()),&n,nullptr) && n) {
        if (log.empty()) {
            if (pending.size() < 65536) pending.append(buf.data(),n);
        } else {
            pending.append(buf.data(),n);
            size_t end;
            while ((end=pending.find('\n'))!=string::npos) {
                write(truncated ? "[oversized line omitted]" : pending.substr(0,end));
                truncated=false;
                pending.erase(0,end+1);
            }
            if (pending.size()>1024*1024) { pending.clear(); truncated=true; }
        }
    }
    if (!log.empty() && !truncated && !pending.empty()) write(pending);
    WaitForSingleObject(childProcess.value,INFINITE);
    DWORD code=1;
    GetExitCodeProcess(childProcess.value,&code);
    return {code,std::move(pending)};
}
} // namespace km
