#pragma once
#include "base.hpp"
#include <wincred.h>

namespace km {
struct Internet {
    HINTERNET value;
    explicit Internet(HINTERNET h) : value(h) {}
    ~Internet() { if (value) WinHttpCloseHandle(value); }
    Internet(const Internet&) = delete;
};
struct HttpError : Error {
    DWORD status;
    explicit HttpError(DWORD s) : Error(s ? "Ошибка сети. HTTP " + std::to_string(s) :
        "Нет ответа от сервера. Проверьте подключение к интернету."), status(s) {}
};
inline string encode(const string& value) {
    string out;
    static constexpr char digits[] = "0123456789ABCDEF";
    for (unsigned char c : value) {
        if (std::isalnum(c) || c == '-' || c == '_' || c == '.') out += char(c);
        else { out += '%'; out += digits[c >> 4]; out += digits[c & 15]; }
    }
    return out;
}

inline string httpsHost(const string& url) {
    require(url.starts_with("https://") && url.find_first_of("\\\r\n\t") == string::npos &&
            url.find('\0') == string::npos, "Требуется защищённый адрес загрузки.");
    auto slash = url.find('/', 8);
    string host = lower(url.substr(8, slash - 8));
    require(!host.empty() && slash != string::npos &&
            host.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789.-") == string::npos,
            "Недопустимый адрес сервера.");
    return host;
}

#ifdef KRENEX_TESTS
inline std::function<string(const string&,const string&)> fakeResponse;
#endif
using Progress = std::function<void(uint64_t)>;

// Only the native HTTPS client ever sees the generic Windows credential.
inline void addCatalogKey(HINTERNET request) {
    PCREDENTIALW entry = nullptr;
    require(CredReadW(L"KrenexMC/CurseForge", CRED_TYPE_GENERIC, 0, &entry), "cf_key");
    struct Secret {
        PCREDENTIALW value;
        ~Secret() {
            SecureZeroMemory(value->CredentialBlob,value->CredentialBlobSize);
            CredFree(value);
        }
    } secret{entry};
    auto n = entry->CredentialBlobSize;
    require(n && n%sizeof(wchar_t)==0,"cf_key");
    wstring header = L"x-api-key: ";
    header.append(reinterpret_cast<wchar_t*>(entry->CredentialBlob),n/sizeof(wchar_t));
    const bool valid = std::all_of(header.begin()+11,header.end(),[](auto c){return c>32 && c<127;});
    const bool added = valid && WinHttpAddRequestHeaders(request,header.c_str(),DWORD(header.size()),WINHTTP_ADDREQ_FLAG_ADD);
    SecureZeroMemory(header.data(),header.size()*sizeof(wchar_t));
    require(added,"cf_key");
}
inline string request(const string& url, const string& body = "", std::ostream* output = nullptr,
                      uint64_t limit = 32 * 1024 * 1024, const Progress& progress = {}) {
    auto host = wide(httpsHost(url));
#ifdef KRENEX_TESTS
    require(bool(fakeResponse),"Unexpected network request in offline test");
    auto payload=fakeResponse(url,body);
    require(payload.size()<=limit,"Размер загрузки превышает ожидаемый.");
    if (!output) return payload;
    output->write(payload.data(),payload.size());
    if (progress) progress(payload.size());
    return {};
#endif
    auto uri = wide(url.substr(url.find('/', 8)));
    thread_local Internet session(WinHttpOpen(L"KrenexMC/1.0 (Windows x64)",
        WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0));
    if (!session.value) throw HttpError(0);
    Internet conn(WinHttpConnect(session.value, host.c_str(), INTERNET_DEFAULT_HTTPS_PORT, 0));
    if (!conn.value) throw HttpError(0);
    Internet req(WinHttpOpenRequest(conn.value, body.empty() ? L"GET" : L"POST", uri.c_str(),
        nullptr, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE));
    if (!req.value) throw HttpError(0);
    if (!WinHttpSetTimeouts(req.value,5000,8000,15000,output ? 45000 : 15000)) throw HttpError(0);
    DWORD disabled = WINHTTP_DISABLE_COOKIES | WINHTTP_DISABLE_REDIRECTS;
    if (!WinHttpSetOption(req.value, WINHTTP_OPTION_DISABLE_FEATURE, &disabled, sizeof disabled))
        throw HttpError(0);
    DWORD decompress = WINHTTP_DECOMPRESSION_FLAG_GZIP | WINHTTP_DECOMPRESSION_FLAG_DEFLATE;
    WinHttpSetOption(req.value, WINHTTP_OPTION_DECOMPRESSION, &decompress, sizeof decompress);
    if (host==L"api.curseforge.com" && body.empty() && uri.starts_with(L"/v1/mods/")) addCatalogKey(req.value);
    LPCWSTR headers = body.empty() ? L"" : L"Content-Type: application/json\r\n";
    if (!WinHttpSendRequest(req.value, headers, DWORD(-1), body.empty() ? nullptr :
            const_cast<char*>(body.data()), DWORD(body.size()), DWORD(body.size()), 0)
        || !WinHttpReceiveResponse(req.value, nullptr)) throw HttpError(0);
    DWORD status = 0, size = sizeof status;
    if (!WinHttpQueryHeaders(req.value, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                              nullptr, &status, &size, nullptr)) throw HttpError(0);
    if (status == 204 && !body.empty()) return {};
    if (status != 200 && (body.empty() || (status != 400 && status != 401 && status != 403)))
        throw HttpError(status);
    string data;
    std::vector<char> buf(64*1024);
    uint64_t total = 0;
    for (;;) {
        DWORD n = 0;
        if (!WinHttpReadData(req.value, buf.data(), DWORD(buf.size()), &n)) throw HttpError(0);
        if (!n) break;
        total += n;
        require(total <= limit, "Размер загрузки превышает ожидаемый.");
        if (output) {
            output->write(buf.data(), n);
            if (progress) progress(total);
            require(output->good(), "Недостаточно места для установки.");
        } else data.append(buf.data(), n);
    }
    if (status != 200) {
        if (lower(data).find("two factor") != string::npos)
            throw Error("Введите код двухфакторной аутентификации Ely.by.");
        throw Error("Ely.by отклонил вход. Проверьте данные аккаунта.");
    }
    return data;
}

template<class Fn> auto retry(Fn fn) {
    for (int attempt = 0;; ++attempt) {
        try { return fn(); }
        catch (const HttpError& ex) {
            if (attempt == 2 || (ex.status != 0 && ex.status < 500 && ex.status != 429)) throw;
#ifndef KRENEX_TESTS
            Sleep(500u << attempt);
#endif
        }
    }
}
inline Json getJson(const string& url) {
    return Json::parse(retry([&]{ return request(url); }));
}
inline void verifyDigest(const string& hash) {
    require((hash.size()==40 || hash.size()==64 || hash.size()==128) &&
            hash.find_first_not_of("0123456789abcdefABCDEF")==string::npos,
            "Отсутствует или повреждена контрольная сумма файла.");
}

class Archive {
    mz_zip_archive zip{};
    FILE* file = nullptr;
public:
    explicit Archive(const Path& path) {
        file = _wfopen(path.c_str(), L"rb");
        if (!file || !mz_zip_reader_init_cfile(&zip, file, 0, 0)) {
            if (file) fclose(file);
            throw Error("Повреждён архив " + str(path.filename()));
        }
    }
    Archive(const Archive&) = delete;
    ~Archive() { mz_zip_reader_end(&zip); fclose(file); }
    std::optional<string> read(const string& name, size_t limit = 524288) {
        int i = mz_zip_reader_locate_file(&zip, name.c_str(), nullptr, MZ_ZIP_FLAG_CASE_SENSITIVE);
        if (i < 0) return {};
        mz_zip_archive_file_stat stat{};
        require(mz_zip_reader_file_stat(&zip, i, &stat) && stat.m_uncomp_size <= limit,
                "Недопустимый размер файла в архиве.");
        string data(size_t(stat.m_uncomp_size), '\0');
        require(mz_zip_reader_extract_to_mem(&zip, i, data.data(), data.size(), 0), "Ошибка чтения архива.");
        return data;
    }
    void extractNatives(const Path& out) {
        for (mz_uint i=0; i<mz_zip_reader_get_num_files(&zip); ++i) {
            mz_zip_archive_file_stat stat{};
            if (!mz_zip_reader_file_stat(&zip, i, &stat)) throw Error("Ошибка чтения библиотеки.");
            string name = stat.m_filename;
            if (lower(name).ends_with(".dll") && !name.starts_with("META-INF/")) {
                auto dest = child(out, name);
                writeFile(dest, read(name, 128*1024*1024).value());
            }
        }
    }
};

struct File {
    string url;
    Path dest;
    string digest;
    uint64_t size = 0;
    bool archive = false;
    string secondary;
    bool valid() const {
        checkPath(dest);
        if (!fs::is_regular_file(dest) || !fs::file_size(dest)) return false;
        if (size && fs::file_size(dest) != size) return false;
        if (!digest.empty() && fileHash(dest, digest.size()) != lower(digest)) return false;
        if (!secondary.empty() && fileHash(dest,secondary.size()) != lower(secondary)) return false;
        if (archive) {
            try { Archive check(dest); } catch (const Error&) { return false; }
        }
        return true;
    }
    bool install(bool replace = true, const Progress& progress = {}) const {
        if (!digest.empty()) verifyDigest(digest);
        if (valid()) return false;
        require(replace || !fs::exists(dest), "Уже существует другой файл " + str(dest.filename()));
        require(!url.empty(), "Отсутствует " + str(dest.filename()) + ". Запустите восстановление.");
        if (digest.empty()) {
            // Older loader metadata only supplies Maven coordinates. Resolve the
            // publisher's checksum before accepting any new executable archive.
            require(archive,"Не указана контрольная сумма файла.");
            static const Set repositories{"libraries.minecraft.net","maven.fabricmc.net","maven.quiltmc.org",
                "maven.minecraftforge.net","files.minecraftforge.net","maven.neoforged.net",
                "repo1.maven.org","repo.maven.apache.org","repo.spongepowered.org"};
            require(repositories.contains(httpsHost(url)),"Неизвестный источник библиотеки без контрольной суммы.");
            File verified=*this;
            auto response=trim(retry([&]{return request(url+".sha1","",nullptr,4096);}));
            verified.digest=response.substr(0,response.find_first_of(" \r\n\t"));
            verifyDigest(verified.digest);
            return verified.install(replace);
        }
        TempFile temp(dest);
        retry([&]{
            std::ofstream out(temp.path, std::ios::binary);
            request(url, "", &out, size ? size : 1024ull*1024*1024, progress);
            out.close();
            require(out.good(), "Ошибка записи загруженного файла.");
        });
        File copy = *this;
        copy.dest = temp.path;
        require(copy.valid(), "Файл не прошёл проверку: " + str(dest.filename()));
        temp.publish(dest, replace);
        return true;
    }
};
inline File artifact(const Json& info, const Path& dest, bool archive = false) {
    if (!archive || !text(info,"sha1").empty()) verifyDigest(text(info,"sha1"));
    return {text(info,"url"), dest, text(info,"sha1"), info.value("size", uint64_t(0)), archive};
}

inline void installBatch(const std::vector<File>& files, const string& stage, const Report& report) {
    if (files.empty()) return;
    std::atomic_size_t cursor{0};
    std::atomic_bool stop{false};
    int done = 0;
    std::mutex progress;
    report(stage, 0, int(files.size()));
    auto work = [&] {
        try {
            while (!stop) {
                size_t i = cursor++;
                if (i >= files.size()) break;
                files[i].install();
                std::lock_guard lock(progress);
                ++done;
                if (done == int(files.size()) || done % 10 == 0) report(stage, done, int(files.size()));
            }
        } catch (...) { stop = true; throw; }
    };
    std::vector<std::future<void>> workers;
    for (size_t i=0; i<std::min<size_t>(4, files.size()); ++i)
        workers.push_back(std::async(std::launch::async, work));
    for (auto& f : workers) f.get();
}
} // namespace km
