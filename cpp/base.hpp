#pragma once
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
#include <shlwapi.h>
#include <bcrypt.h>
#include <wincrypt.h>
#include <winhttp.h>
#include <objbase.h>
#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <charconv>
#include <thread>
#include <filesystem>
#include <fstream>
#include <functional>
#include <future>
#include <iomanip>
#include <map>
#include <mutex>
#include <optional>
#include <regex>
#include <set>
#include <sstream>
#include <string>
#include <vector>
#include <json.hpp>
#include <miniz.h>

namespace km {
namespace fs = std::filesystem;
using Path = fs::path;
using Json = nlohmann::json;
using std::string;
using std::wstring;
using Strings = std::vector<string>;
using Set = std::set<string>;

struct Error : std::runtime_error { using runtime_error::runtime_error; };
inline void require(bool ok, const string& message) {
    if (!ok) throw Error(message);
}

inline wstring wide(const string& s) {
    if (s.empty()) return {};
    int n = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, s.data(), int(s.size()), nullptr, 0);
    require(n > 0, "Некорректная строка UTF-8.");
    wstring out(n, 0);
    MultiByteToWideChar(CP_UTF8, 0, s.data(), int(s.size()), out.data(), n);
    return out;
}

inline string utf8(const wstring& s) {
    if (s.empty()) return {};
    int n = WideCharToMultiByte(CP_UTF8, 0, s.data(), int(s.size()), nullptr, 0, nullptr, nullptr);
    string out(n, 0);
    WideCharToMultiByte(CP_UTF8, 0, s.data(), int(s.size()), out.data(), n, nullptr, nullptr);
    return out;
}

inline string str(const Path& p) { return utf8(p.wstring()); }
inline string lower(string s) {
    for (char& ch : s) if (ch >= 'A' && ch <= 'Z') ch += 32;
    return s;
}
inline bool sameName(const string& a, const string& b) {
    return CompareStringOrdinal(wide(a).c_str(), -1, wide(b).c_str(), -1, TRUE) == CSTR_EQUAL;
}
inline string trim(const string& s) {
    size_t i = s.find_first_not_of(" \r\n\t");
    return i == string::npos ? "" : s.substr(i, s.find_last_not_of(" \r\n\t") - i + 1);
}
inline string text(const Json& j, const string& key, const string& fallback = "") {
    auto it = j.find(key);
    return it != j.end() && it->is_string() ? it->get<string>() : fallback;
}
inline string arg(const Json& args, size_t i) {
    return i < args.size() && args[i].is_string() ? args[i].get<string>() : "";
}
inline Json ok() { return {{"success", true}}; }
inline Json failure(const string& message) { return {{"success", false}, {"error", message}}; }
inline void replaceAll(string& s, const string& from, const string& to) {
    if (from.empty()) return;
    size_t pos = 0;
    while ((pos = s.find(from, pos)) != string::npos) {
        s.replace(pos, from.size(), to);
        pos += to.size();
    }
}

struct Handle {
    HANDLE value;
    explicit Handle(HANDLE h = nullptr) : value(h) {}
    ~Handle() { reset(); }
    Handle(const Handle&) = delete;
    Handle& operator=(const Handle&) = delete;
    explicit operator bool() const { return value && value != INVALID_HANDLE_VALUE; }
    void reset() { if (*this) CloseHandle(value); value = nullptr; }
};

inline string hex(const unsigned char* bytes, size_t count) {
    static const char digits[] = "0123456789abcdef";
    string out(count * 2, '0');
    for (size_t i = 0; i < count; ++i) {
        out[i*2] = digits[bytes[i] >> 4];
        out[i*2+1] = digits[bytes[i] & 15];
    }
    return out;
}
inline string uniqueId() {
    unsigned char bytes[16];
    require(BCryptGenRandom(nullptr, bytes, 16, BCRYPT_USE_SYSTEM_PREFERRED_RNG) == 0,
            "Не удалось создать идентификатор.");
    bytes[6] = (bytes[6] & 15) | 64;
    bytes[8] = (bytes[8] & 63) | 128;
    return hex(bytes, 16);
}

// Windows CNG supplies the algorithms used by Mojang and Modrinth.
class Digest {
    BCRYPT_HASH_HANDLE hash = nullptr;
    DWORD length;
public:
    explicit Digest(LPCWSTR algorithm) {
        BCRYPT_ALG_HANDLE provider = nullptr;
        require(BCryptOpenAlgorithmProvider(&provider, algorithm, nullptr, 0) == 0,
                "Недоступен алгоритм проверки файлов.");
        DWORD used = 0;
        bool valid = BCryptGetProperty(provider, BCRYPT_HASH_LENGTH, reinterpret_cast<PUCHAR>(&length),
                                       sizeof length, &used, 0) == 0 &&
                     BCryptCreateHash(provider, &hash, nullptr, 0, nullptr, 0, 0) == 0;
        BCryptCloseAlgorithmProvider(provider, 0);
        require(valid, "Не удалось начать проверку файла.");
    }
    Digest(const Digest&) = delete;
    ~Digest() { if (hash) BCryptDestroyHash(hash); }
    void add(const char* data, size_t n) {
        require(BCryptHashData(hash, reinterpret_cast<PUCHAR>(const_cast<char*>(data)), ULONG(n), 0) == 0,
                "Ошибка чтения данных.");
    }
    string finish() {
        std::vector<unsigned char> bytes(length);
        require(BCryptFinishHash(hash, bytes.data(), length, 0) == 0, "Ошибка проверки файла.");
        return hex(bytes.data(), bytes.size());
    }
};
inline string offlineId(const string& nickname) {
    string s = "OfflinePlayer:" + nickname;
    Digest digest(BCRYPT_MD5_ALGORITHM);
    digest.add(s.data(), s.size());
    auto id = digest.finish();
    id[12] = '3';
    id[16] = "89ab"[std::stoi(id.substr(16, 1), nullptr, 16) & 3];
    return id;
}
inline string fileHash(const Path& path, size_t digits = 40) {
    require(digits == 32 || digits == 40 || digits == 64 || digits == 128, "Неверная контрольная сумма.");
    Digest digest(digits == 32 ? BCRYPT_MD5_ALGORITHM : digits == 40 ? BCRYPT_SHA1_ALGORITHM :
                  digits == 64 ? BCRYPT_SHA256_ALGORITHM : BCRYPT_SHA512_ALGORITHM);
    std::ifstream in(path, std::ios::binary);
    require(in.good(), "Не удалось прочитать файл.");
    std::vector<char> buf(128 * 1024);
    while (in.read(buf.data(), buf.size()) || in.gcount()) digest.add(buf.data(), size_t(in.gcount()));
    require(in.eof(), "Ошибка чтения файла.");
    return digest.finish();
}

inline string safeName(const string& value) {
    static const std::regex reserved(R"(^(con|prn|aux|nul|com[0-9]|lpt[0-9])(\..*)?$)", std::regex::icase);
    require(!value.empty() && value.size() <= 255 && value.back() != '.' && value.back() != ' ' &&
            value.find_first_of("\\/:*?\"<>|") == string::npos && !std::regex_match(value, reserved) &&
            std::none_of(value.begin(), value.end(), [](unsigned char c){ return c < 32; }),
            "Некорректное имя файла.");
    return value;
}
inline string identifier(const string& s) {
    static const std::regex pattern(R"([a-zA-Z0-9._+~-]{1,160})");
    require(std::regex_match(s, pattern), "Недопустимый идентификатор.");
    return safeName(s);
}
inline void checkPath(const Path& path) {
    DWORD attrs = GetFileAttributesW(path.c_str());
    if (attrs == INVALID_FILE_ATTRIBUTES) {
        auto error = GetLastError();
        require(error == ERROR_FILE_NOT_FOUND || error == ERROR_PATH_NOT_FOUND,
                "Не удалось проверить доступ к каталогу или файлу.");
        return;
    }
    require(attrs == INVALID_FILE_ATTRIBUTES || !(attrs & FILE_ATTRIBUTE_REPARSE_POINT),
            "Ссылки на другие папки в каталоге игры не поддерживаются.");
}
inline Path child(Path base, const string& relative) {
    checkPath(base);
    std::istringstream input(relative);
    string component;
    require(!relative.empty(), "Пустой путь к файлу.");
    while (std::getline(input, component, '/')) {
        base /= wide(safeName(component));
        checkPath(base);
    }
    return base;
}
inline Json readJson(const Path& path) {
    std::ifstream in(path, std::ios::binary);
    require(in.good(), "Файл конфигурации не найден или недоступен.");
    return Json::parse(in);
}
struct TempFile {
    Path path;
    explicit TempFile(const Path& target) : path(target.parent_path() / (uniqueId()+".part")) {
        if (path.has_parent_path()) fs::create_directories(path.parent_path());
    }
    void publish(const Path& dest, bool replace = true) {
        DWORD flags = MOVEFILE_WRITE_THROUGH | (replace ? MOVEFILE_REPLACE_EXISTING : 0);
        for (int attempt=0; ; ++attempt) {
            checkPath(dest.parent_path());
            checkPath(dest);
            if (MoveFileExW(path.c_str(),dest.c_str(),flags)) return;
            auto code=GetLastError();
            if (attempt==4 || (code!=ERROR_SHARING_VIOLATION && code!=ERROR_ACCESS_DENIED))
                throw Error("Не удалось сохранить "+str(dest.filename())+" (Windows "+std::to_string(code)+").");
            Sleep(25u << attempt);
        }
    }
    ~TempFile() { std::error_code ec; fs::remove(path, ec); }
};
inline void writeFile(const Path& path, const string& bytes, bool replace=true) {
    TempFile temp(path);
    std::ofstream out(temp.path, std::ios::binary);
    out.write(bytes.data(), bytes.size());
    out.close();
    require(out.good(), "Не удалось записать файл. Проверьте свободное место.");
    temp.publish(path,replace);
}
inline string logText(string value) {
    for (char& c : value) if (static_cast<unsigned char>(c)<32) c=' ';
    auto normalized=lower(value);
    for (auto key:{"accesstoken","access_token","clienttoken","refresh_token","authorization",
                    "bearer ","password","api_key","apikey","sessionid","client_secret"})
        if (normalized.find(key)!=string::npos) return "[hidden]";
    return value.substr(0,4096);
}
inline void logLine(const Path& dest, const string& message) {
    static std::mutex mutex;
    std::lock_guard lock(mutex);
    try {
        checkPath(dest.parent_path());
        checkPath(dest);
        fs::create_directories(dest.parent_path());
        if (fs::exists(dest) && fs::file_size(dest) > 2000000) {
            Path old = dest; old += L".1";
            MoveFileExW(dest.c_str(), old.c_str(), MOVEFILE_REPLACE_EXISTING);
        }
        SYSTEMTIME tm;
        GetLocalTime(&tm);
        char time[40];
        snprintf(time, sizeof(time), "%04u-%02u-%02u %02u:%02u:%02u ", tm.wYear, tm.wMonth,
                 tm.wDay, tm.wHour, tm.wMinute, tm.wSecond);
        std::ofstream(dest, std::ios::app) << time << logText(message) << '\n';
    } catch (...) { /* A log failure should not interrupt the game. */ }
}

using Report = std::function<void(const string&, int, int)>;
struct Activity {
    std::mutex mutex;
    Json current;
    void set(const string& name, const string& stage, int value, int total) {
        std::lock_guard lock(mutex);
        current = {{"name", name}, {"stage", stage}, {"value", value}, {"total", total}};
    }
    void clear() { std::lock_guard lock(mutex); current = nullptr; }
    Json get() { std::lock_guard lock(mutex); return current; }
};
} // namespace km
