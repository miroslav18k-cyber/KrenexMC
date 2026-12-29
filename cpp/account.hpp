#pragma once
#include "network.hpp"

namespace km {
inline Json offline(const string& name) {
    static const std::regex valid("[A-Za-z0-9_]{3,16}");
    require(std::regex_match(name, valid), "Недопустимый никнейм.");
    return {{"username", name}, {"uuid", offlineId(name)}, {"account_type", "offline"}};
}

namespace ely {
inline string protect(const Json& tokens) {
    auto raw = tokens.dump();
    DATA_BLOB input{DWORD(raw.size()), reinterpret_cast<BYTE*>(raw.data())}, encrypted{};
    BOOL done = CryptProtectData(&input, L"KrenexMC", nullptr, nullptr, nullptr,
                                 CRYPTPROTECT_UI_FORBIDDEN, &encrypted);
    SecureZeroMemory(raw.data(), raw.size());
    require(done, "Не удалось сохранить сессию Ely.by.");
    std::unique_ptr<void, decltype(&LocalFree)> guard(encrypted.pbData, LocalFree);
    DWORD length = 0;
    constexpr DWORD flags = CRYPT_STRING_BASE64 | CRYPT_STRING_NOCRLF;
    require(CryptBinaryToStringA(encrypted.pbData, encrypted.cbData, flags, nullptr, &length),
            "Ошибка кодирования сессии.");
    string result(length, '\0');
    require(CryptBinaryToStringA(encrypted.pbData, encrypted.cbData, flags, result.data(), &length),
            "Ошибка кодирования сессии.");
    result.resize(length);
    return result;
}
inline Json decrypt(const Json& account) {
    const string error = "Войдите в Ely.by заново на этом компьютере.";
    auto encoded = text(account, "session");
    require(!encoded.empty() && encoded.size() < 65536, error);
    std::vector<BYTE> bytes(encoded.size());
    DWORD length = DWORD(bytes.size());
    require(CryptStringToBinaryA(encoded.c_str(), DWORD(encoded.size()), CRYPT_STRING_BASE64,
                                 bytes.data(), &length, nullptr, nullptr), error);
    DATA_BLOB input{length, bytes.data()}, raw{};
    require(CryptUnprotectData(&input, nullptr, nullptr, nullptr, nullptr, CRYPTPROTECT_UI_FORBIDDEN, &raw), error);
    struct Clear {
        DATA_BLOB& blob;
        ~Clear() { SecureZeroMemory(blob.pbData,blob.cbData); LocalFree(blob.pbData); }
    } clear{raw};
    Json data = Json::parse(raw.pbData, raw.pbData + raw.cbData, nullptr, false);
    require(!text(data, "clientToken").empty() && !text(data, "accessToken").empty(), error);
    return data;
}
inline Json call(const string& action, const Json& fields) {
    string response = request("https://authserver.ely.by/auth/" + action, fields.dump());
    if (response.empty() && action == "invalidate") return nullptr;
    return Json::parse(response);
}
inline Json account(const Json& result, const string& client) {
    auto profile = result.at("selectedProfile");
    require(text(result,"clientToken")==client && !text(result,"accessToken").empty() &&
            !text(profile,"name").empty() && !text(profile,"id").empty(), "Некорректный ответ Ely.by.");
    Json tokens{{"clientToken", client}, {"accessToken", result.at("accessToken")}};
    string id=lower(text(profile,"id"));
    replaceAll(id,"-","");
    require(id.size()==32 && id.find_first_not_of("0123456789abcdef")==string::npos,
            "Некорректный идентификатор Ely.by.");
    return {{"account_type","Ely.by"}, {"username",profile.at("name")}, {"uuid",id},
            {"session", protect(tokens)}};
}
inline Json login(const string& name, const string& password, const string& code) {
    require(!name.empty() && !password.empty(), "Введите логин и пароль Ely.by.");
    const auto client = uniqueId();
    auto response = call("authenticate", {{"username", name}, {"password", password + (code.empty() ? "" : ":"+code)},
        {"clientToken",client}, {"agent",{{"name","Minecraft"},{"version",1}}}, {"requestUser",true}});
    return account(response,client);
}
inline std::pair<Json, string> refresh(const Json& old) {
    auto tokens = decrypt(old);
    auto response = call("refresh", tokens);
    auto next = account(response, text(tokens,"clientToken"));
    auto oldId=lower(text(old,"uuid"));
    replaceAll(oldId,"-","");
    require(next.at("uuid")==oldId, "Ely.by вернул другой профиль.");
    next["uuid"]=old.at("uuid");
    return {next, text(response,"accessToken")};
}
inline Path agent(const Path& root) {
    auto meta = getJson("https://authlib-injector.yushi.moe/artifact/latest.json");
    string url = text(meta,"download_url");
    string hash = text(meta.at("checksums"),"sha256");
    require(httpsHost(url) == "authlib-injector.yushi.moe" && hash.size()==64, "Не удалось проверить источник Ely.by.");
    Path dest = child(root, "agents/authlib-injector-" + std::to_string(meta.at("build_number").get<int>()) + ".jar");
    File{url, dest, hash, 0, true}.install();
    return dest;
}
} // namespace ely
} // namespace km
