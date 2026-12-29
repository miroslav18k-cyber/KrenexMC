"use strict";

const I18N = {
    ru: {
        update_repo:"Репозиторий GitHub Releases", update_repo_hint:"владелец/репозиторий",
        update_missing:"Репозиторий или публичный релиз не найден.",
        updates:"Обновления KrenexMC", check_updates:"Проверить обновления", update_file:"Выбрать updates.json",
        update_open:"Открыть страницу загрузки", update_installed:"Установлена версия", update_checking:"Проверяем обновления…",
        update_current:"Версия актуальна", update_older:"Установленная версия новее", update_newer:"Доступна версия",
        update_unconfigured:"Сервер обновлений не задан. Можно проверить локальный файл updates.json.",
        update_invalid:"Не удалось проверить данные о версии.", update_source:"Укажите GitHub в формате владелец/репозиторий.",
        update_asset:"У новой версии пока нет установщика.", update_local:"По локальному файлу",
        mod_plan:"Установка модов", optional_mods:"Дополнительно", mod_ready:"Все выбранные моды уже установлены.",
        cf_key:"Для CurseForge нужен API-ключ. Добавьте его в диспетчере учётных данных Windows как общие учётные данные KrenexMC/CurseForge. Используйте имя CurseForge и вставьте ключ в поле пароля.",
        cf_blocked:"Автор или каталог ограничил загрузку файла.", cf_host:"Недопустимый сервер CurseForge.",
        cf_limit:"Слишком много версий файла.", cf_id:"Некорректный ответ CurseForge.",
        cf_auth:"CurseForge отклонил запрос. Проверьте ключ и разрешения.", rate_limit:"Лимит запросов исчерпан. Повторите позже.",
        release:"Релиз",
        game_caption:"для Minecraft Java Edition", independent:"KrenexMC — неофициальный проект Krenex Team для Minecraft. Он не связан с Mojang или Microsoft и не одобрен ими.",
        network:"Сервер недоступен. Проверьте интернет и повторите попытку.",
        timeout:"KrenexMC не отвечает. Повторите попытку.",
        start_error:"Не удалось загрузить данные. Изменения отключены, чтобы сохранить ваши сборки.",
        fps:"МАКСИМАЛЬНЫЙ FPS", fps_scan:"Подбор модов…", fps_add:"К установке",
        fps_present:"Уже есть", fps_conflict:"Конфликт", fps_unavailable:"Нет релиза",
        fps_dependency:"Нет совместимой зависимости", fps_done:"Установлено",
        fps_all:"Все моды набора уже есть в сборке.", fps_none:"Нет подходящих модов для добавления.",
        fps_vanilla:"Для модов выберите сборку Fabric, Quilt, Forge или NeoForge.",
        fps_hint:"Моды с Modrinth будут добавлены в эту сборку. Существующие файлы сохранятся.",
        fps_finish:"Моды установлены. Запустите сборку, чтобы применить изменения.",
        nav_home:"Главная", appearance:"Оформление", language:"Язык", fullscreen:"На весь экран",
        guest:"Гость", profile:"Войти в аккаунт", auth:"Тип аккаунта", no_accounts:"Нет аккаунтов",
        latest:"Последний релиз", loader:"Загрузчик", version:"Версия Minecraft", source:"Источник модов",
        prev:"Предыдущий фон", next:"Следующий фон", choose_bg:"Выбрать свой фон",
        hero:"Закат в долине", dawn:"Летящие острова", night:"Северное сияние", custom:"Мой фон",
        config_note:"Здесь сохраняются настройки сборки. Установка и запуск игры в этой версии пока недоступны.",
        local_account:"Офлайн-профиль хранится только на этом устройстве.",
        edit:"Изменить", edit_build:"Настроить сборку", configure:"Настроить", added:"Сборка добавлена", saved:"Сохранено",
        confirm:"Удалить из списка", cancel:"Закрыть", duplicate:"Такая запись уже есть",
        waiting:"Ожидание подтверждения…", success_ely:"Вход через Ely.by выполнен",
        choose_build:"Выберите сборку", need_auth:"Сначала выберите аккаунт",
        no_installed:"В этой сборке пока нет модов", view_mod:"Открыть на Modrinth",
        retry:"Повторить", loading:"Загрузка…", versions_error:"Каталог недоступен. Показаны версии для работы без сети.",
        failed:"Не удалось выполнить действие", storage_error:"Не удалось сохранить данные на устройстве",
        bg_error:"Выберите изображение JPG, PNG или WebP до 2 МБ", empty_field:"Заполните все поля",
        nickname_error:"Используйте 3–16 латинских букв, цифр или знаков подчёркивания",
        nav_builds:"Мои сборки", nav_account:"Аккаунт", nav_mods:"Моды", nav_servers:"Серверы",
        nav_ai:"Krenex AI", nav_settings:"Настройки",
        discord:"Discord", skins:"Скины Ely.by",
        create_build:"Новая сборка", build_name_ph:"Название сборки", btn_create:"Создать сборку",
        accounts_list:"Ваши аккаунты", add_account:"Добавить аккаунт",
        login_offline:"Офлайн", login_ely:"Войти через Ely.by", nickname_ph:"Никнейм", btn_login:"Добавить",
        ely_user:"Никнейм или почта Ely.by", password:"Пароль", totp:"Код из приложения, если включена двухфакторная защита",
        install:"Установить", verify:"Проверка файлов", libraries:"Библиотеки", assets:"Ресурсы", java:"Java",
        launch:"Запуск", playing:"Игра запущена", mods:"Загрузка модов", repair:"Починить сборку",
        repair_hint:"KrenexMC проверит файлы игры, загрузчик и Java. Для восстановления нужен интернет. Миры, моды и настройки останутся на месте.",
        repair_start:"Начать восстановление", repairing:"Восстановление", repaired:"Проверка и восстановление завершены",
        ready:"Установлено", logs:"Журналы", java_hint:"При запуске Java подбирается автоматически под версию Minecraft.",
        busy:"Дождитесь завершения текущей операции.", preparing:"Установка", installed_mod:"Моды установлены",
        version_locked:"Для другой версии или загрузчика создайте новую сборку. Так миры и моды останутся в прежней папке.",
        search_mods:"Поиск модов...", btn_search:"Искать",
        download_to:"Скачивать в сборку", btn_open_mods:"Папка mods", btn_installed:"Установленные",
        server_name_ph:"Название сервера", server_ip_ph:"IP адрес", btn_add:"Добавить сервер",
        ai_hello:"Привет! Задай вопрос по Minecraft или лаунчеру.", ai_ph:"Задай вопрос...", btn_send:"Отправить",
        mc_path:"Папка Minecraft", btn_browse:"Обзор", ram:"RAM (MB)",
        api_key:"API-ключ DeepSeek (ИИ)", btn_save:"Сохранить",
        btn_shortcut:"Ярлык", btn_open_folder:"Папка игры", btn_java:"Установить Java", btn_bg:"Фон",
        enter_code:"Введите код на сайте:",
        no_builds:"Нет сборок", no_servers:"Нет серверов", no_mods:"Ничего не найдено",
        popular_mods:"Популярные моды", run:"Играть", connect:"Играть",
        switch:"Выбрать", remove:"Удалить", active:"Активен", you:"Вы", error:"Ошибка",
        mods_folder:"Папка mods", delete:"Удалить"
    },
    en: {
        update_repo:"GitHub Releases repository", update_repo_hint:"owner/repository",
        update_missing:"Repository or public release not found.",
        updates:"KrenexMC updates", check_updates:"Check for updates", update_file:"Select updates.json",
        update_open:"Open download page", update_installed:"Installed version", update_checking:"Checking for updates…",
        update_current:"Up to date", update_older:"Your version is newer", update_newer:"Update available",
        update_unconfigured:"No update server configured. You can check a local updates.json file.",
        update_invalid:"Could not verify the release information.", update_source:"Enter the GitHub owner/repository.",
        update_asset:"The latest release has no installer yet.", update_local:"Local file",
        mod_plan:"Install mods", optional_mods:"Optional mods", mod_ready:"All selected mods are already installed.",
        cf_key:"CurseForge requires an API key. In Windows Credential Manager add a generic credential named KrenexMC/CurseForge. Use CurseForge as the username and the API key as the password.",
        cf_blocked:"The author or catalog restricts this download.", cf_host:"Invalid CurseForge download host.",
        cf_limit:"Too many file versions.", cf_id:"Invalid CurseForge response.",
        cf_auth:"CurseForge denied access. Check the API key and permissions.", rate_limit:"Request limit reached. Try again later.",
        release:"Release",
        game_caption:"for Minecraft Java Edition", independent:"KrenexMC is an unofficial Minecraft project by Krenex Team. It is not affiliated with or approved by Mojang or Microsoft.",
        network:"Server unavailable. Check your connection and try again.",
        timeout:"KrenexMC is not responding. Please retry.",
        start_error:"Could not load your data. Changes are disabled to protect your builds.",
        fps:"MAXIMUM FPS", fps_scan:"Checking mods…", fps_add:"To install",
        fps_present:"Already installed", fps_conflict:"Conflict", fps_unavailable:"No release",
        fps_dependency:"Missing compatible dependency", fps_done:"Installed",
        fps_all:"All mods from this preset are already installed.", fps_none:"No compatible mods to add.",
        fps_vanilla:"Select a Fabric, Quilt, Forge or NeoForge build to install mods.",
        fps_hint:"Mods from Modrinth will be added to this build. Existing files will be kept.",
        fps_finish:"Mods installed. Launch the build to apply the changes.",
        nav_home:"Home", appearance:"Appearance", language:"Language", fullscreen:"Full screen",
        guest:"Guest", profile:"Add account", auth:"Account type", no_accounts:"No accounts",
        latest:"Latest release", loader:"Loader", version:"Minecraft version", source:"Mod source",
        prev:"Previous background", next:"Next background", choose_bg:"Custom background",
        hero:"Valley sunset", dawn:"Floating islands", night:"Northern lights", custom:"My background",
        config_note:"Build settings are saved here. Installing and launching the game is not available in this version yet.",
        local_account:"Offline profiles are stored on this device only.",
        edit:"Edit", edit_build:"Edit build", configure:"Edit build", added:"Build added", saved:"Saved",
        confirm:"Remove from the list", cancel:"Close", duplicate:"This entry already exists",
        waiting:"Waiting for confirmation…", success_ely:"Signed in with Ely.by",
        choose_build:"Select a build", need_auth:"Select an account first",
        no_installed:"No mods in this build yet", view_mod:"Open on Modrinth",
        retry:"Retry", loading:"Loading…", versions_error:"Catalog unavailable. Showing offline versions.",
        failed:"Could not complete the action", storage_error:"Could not save data on this device",
        bg_error:"Choose a JPG, PNG or WebP up to 2 MB", empty_field:"Complete all fields",
        nickname_error:"Use 3–16 letters A–Z, digits or underscores",
        nav_builds:"My builds", nav_account:"Account", nav_mods:"Mods", nav_servers:"Servers",
        nav_ai:"Krenex AI", nav_settings:"Settings",
        discord:"Discord", skins:"Ely.by Skins",
        create_build:"New build", build_name_ph:"Build name", btn_create:"Create build",
        accounts_list:"Your accounts", add_account:"Add account",
        login_offline:"Offline", login_ely:"Sign in with Ely.by", nickname_ph:"Nickname", btn_login:"Add",
        ely_user:"Ely.by username or email", password:"Password", totp:"Authenticator code if two-factor authentication is enabled",
        install:"Install", verify:"Verifying files", libraries:"Libraries", assets:"Assets", java:"Java",
        launch:"Starting", playing:"Game running", mods:"Downloading mods", repair:"Repair build",
        repair_hint:"KrenexMC will check game files, the loader and Java. Repair requires an internet connection. Your worlds, mods and settings will be kept.",
        repair_start:"Start repair", repairing:"Repairing", repaired:"Check and repair complete",
        ready:"Installed", logs:"Logs", java_hint:"The required Java version is selected automatically when you play.",
        busy:"Wait for the current operation to finish.", preparing:"Installing", installed_mod:"Mods installed",
        version_locked:"Create a new build to switch version or loader and keep your worlds and mods separate.",
        search_mods:"Search mods...", btn_search:"Search",
        download_to:"Download to build", btn_open_mods:"Mods folder", btn_installed:"Installed",
        server_name_ph:"Server name", server_ip_ph:"IP address", btn_add:"Add server",
        ai_hello:"Hi! Ask about Minecraft or the launcher.", ai_ph:"Ask...", btn_send:"Send",
        mc_path:"Minecraft folder", btn_browse:"Browse", ram:"RAM (MB)",
        api_key:"DeepSeek API key", btn_save:"Save",
        btn_shortcut:"Shortcut", btn_open_folder:"Game folder", btn_java:"Install Java", btn_bg:"Background",
        enter_code:"Enter this code:",
        no_builds:"No builds", no_servers:"No servers", no_mods:"Nothing found",
        popular_mods:"Popular mods", run:"Play", connect:"Join",
        switch:"Select", remove:"Remove", active:"Active", you:"You", error:"Error",
        mods_folder:"Mods folder", delete:"Delete"
    }
};

let currentLang = "ru";
const t = (k) => (I18N[currentLang] && I18N[currentLang][k]) || k;


const byId = id => document.getElementById(id);
const all = selector => document.querySelectorAll(selector);
const storagePrefix = "krenex.ui.v1.";
const wallpapers = ["hero", "dawn", "night"];
let pyApi = null;
let profiles = [];
let servers = [];
let accounts = [];
let activeAccountId = null;
let selectedName = "";
let selectedLoader = "Vanilla";
let editing = null;
let background = "hero";
let modRequest = 0;
let nativeBusy = false;
const statuses = new Map();

function readLocal(key, fallback) {
    try {
        return JSON.parse(localStorage.getItem(storagePrefix + key)) ?? fallback;
    } catch {
        return fallback;
    }
}

function storeLocal(key, value) {
    try {
        localStorage.setItem(storagePrefix + key, JSON.stringify(value));
    } catch {
        throw new Error(t("storage_error"));
    }
}

function showToast(message, isError = false) {
    const modal = document.querySelector("dialog[open]");
    const toast = document.createElement("div");
    toast.className = isError ? "toast error" : "toast";
    toast.textContent = message;
    if (modal) {
        modal.querySelector(".toast")?.remove();
        toast.setAttribute("role", "alert");
        modal.append(toast);
    } else {
        byId("toast-wrap").replaceChildren(toast);
    }
    setTimeout(() => toast.remove(), 4200);
}

function showError(message) { showToast(message, true); }
function showNotification(message) { showToast(message); }

async function perform(action, control) {
    if (control?.disabled) return;
    if (control) control.disabled = true;
    try {
        await action();
    } catch (error) {
        showError(error.message || t("failed"));
    } finally {
        if (control) control.disabled = false;
    }
}

function localModError(message) {
    if (currentLang !== "en" || typeof message !== "string") return message;
    const translations = {
        "Цикл зависимостей":"Dependency cycle", "Конфликт версий":"Version conflict",
        "Конфликт файла":"File conflict", "Конфликт модов":"Mod conflict",
        "Нет совместимой версии":"No compatible version",
        "Конфликт установленных модов":"Installed mod conflict",
        "Ошибка контрольной суммы":"Checksum mismatch",
        "Слишком много зависимостей.":"Too many dependencies.",
        "Список модов изменился. Откройте подбор заново.":"The mods folder changed. Review the plan again.",
        "Сборка изменилась. Откройте подбор заново.":"The build changed. Review the plan again.",
        "Не удалось проверить источник мода.":"Could not verify the mod source."
    };
    const [prefix,...details] = message.split(" · ");
    if (translations[prefix]) return [translations[prefix],...details].join(" · ");
    if (message.startsWith("Файл не прошёл проверку")) return "Downloaded file failed verification.";
    return message;
}

function checked(result) {
    if (result?.success === false && result.error?.startsWith("cf_")) throw new Error(t(result.error));
    if (result?.status === 429) throw new Error(t("rate_limit"));
    if (result?.success === false && ["network","timeout"].includes(result.code)) {
        throw new Error(t(result.code) + (result.status ? " (HTTP " + result.status + ")" : ""));
    }
    if (result === false || result?.success === false) throw new Error(localModError(result?.error) || t("failed"));
    return result;
}

async function track(action) {
    if (nativeBusy) throw new Error(t("busy"));
    nativeBusy = true;
    const activity = byId("activity");
    const bar = byId("activity-progress");
    let active = true;
    let timer;
    async function poll() {
        const job = await pyApi.get_activity().catch(() => null);
        if (!active) return;
        if (job && job.success !== false) {
            activity.hidden = false;
            byId("activity-name").textContent = job.name || "KrenexMC";
            const stage = job.stage === "install" ? "preparing" : job.stage;
            const percent = job.total ? Math.round(job.value * 100 / job.total) : null;
            byId("activity-status").textContent = t(stage) + (percent === null ? "" : " · " + percent + "%");
            bar.hidden = stage === "playing";
            if (percent === null) bar.removeAttribute("value");
            else bar.value = percent / 100;
            if (byId("plan-dialog").open && !byId("plan-progress").hidden && percent !== null) {
                byId("plan-progress").value = percent / 100;
                byId("plan-summary").textContent = byId("activity-status").textContent;
            }
        }
        timer = setTimeout(poll, job?.stage === "playing" ? 3000 : 500);
    }
    if (pyApi.get_activity) timer = setTimeout(poll, 120);
    try {
        return checked(await action());
    } finally {
        active = false;
        clearTimeout(timer);
        nativeBusy = false;
        activity.hidden = true;
    }
}

function bindClick(id, action) {
    const control = byId(id);
    control.addEventListener("click", () => perform(action, control));
}

function bindForm(id, action) {
    byId(id).addEventListener("submit", event => {
        event.preventDefault();
        perform(action, event.submitter);
    });
}

function icon(name) {
    const svg = document.createElementNS("http://www.w3.org/2000/svg", "svg");
    svg.setAttribute("class", "icon");
    svg.setAttribute("viewBox", "0 0 24 24");
    svg.setAttribute("aria-hidden", "true");
    const use = document.createElementNS(svg.namespaceURI, "use");
    use.setAttribute("href", "#" + name);
    svg.append(use);
    return svg;
}

function writeLabel(el, text, glyph) {
    const label = document.createElement("span");
    label.textContent = text;
    el.replaceChildren(label);
    if (glyph) el.prepend(icon(glyph));
    if (el.classList.contains("nav-btn")) el.title = text;
}

function button(label, action, glyph, iconOnly = false) {
    const control = document.createElement("button");
    control.type = "button";
    if (iconOnly) {
        control.title = label;
        control.setAttribute("aria-label", label);
        control.append(icon(glyph));
    } else {
        writeLabel(control, label, glyph);
    }
    control.addEventListener("click", () => perform(action, control));
    return control;
}

function item(title, detail, glyph) {
    const row = document.createElement("div");
    row.className = "list-item";
    const copy = document.createElement("div");
    copy.className = "profile-copy";
    const name = document.createElement("b");
    name.textContent = title;
    const sub = document.createElement("small");
    sub.textContent = detail;
    copy.append(name, sub);
    row.append(icon(glyph), copy);
    return row;
}

function message(id, text) {
    const p = document.createElement("p");
    p.className = "empty";
    p.textContent = text;
    byId(id).replaceChildren(p);
}

function removeButton(action) {
    const remove = button(t("remove"), action, "trash", true);
    remove.classList.add("danger");
    return remove;
}

let updateState = {current:"1.0"};
function renderUpdates() {
    const info = updateState;
    let status = t("update_installed") + " " + info.current;
    if (info.message) status += " · " + t(info.message);
    else if (info.state) {
        status += " · " + t("update_" + info.state);
        if (info.state === "newer") status += " " + info.version;
        if (info.online === false) status += " · " + t("update_local");
    }
    byId("update-status").textContent = status;
    byId("update-file").hidden = !!info.online || info.message === "update_checking";
    byId("update-open").hidden = !(info.state === "newer" && info.online && pyApi?.open_updates);
}
async function checkUpdates(automatic = false, file = null) {
    const control = byId("check-updates");
    if (!pyApi?.check_updates || control.disabled) return;
    const current = updateState.current;
    control.disabled = byId("update-save").disabled = true;
    updateState = {current, message:"update_checking"};
    renderUpdates();
    try {
        if (file && file.size > 4096) throw Error();
        const result = await pyApi.check_updates(...(file ? [await file.text()] : []));
        if (result?.success !== true || !result.state) {
            const code = result?.error;
            updateState = {current, message:result?.status === 404 ? "update_missing" :
                [403,429].includes(result?.status) ? "rate_limit" :
                result?.code === "network" ? "network" :
                ["update_source","update_asset"].includes(code) ? code : "update_invalid"};
        } else {
            updateState = result;
            if (automatic && result.state === "newer") showToast(t("update_newer") + " " + result.version);
            if (!file && result.online) {
                try { storeLocal("updateChecked",Date.now()); } catch {}
            }
        }
    } catch {
        updateState = {current, message:"update_invalid"};
    } finally {
        control.disabled = byId("update-save").disabled = false;
        renderUpdates();
    }
}
function setLang(lang) {
    currentLang = lang === "en" ? "en" : "ru";
    document.documentElement.lang = currentLang;
    byId("lang-text").textContent = currentLang.toUpperCase();
    byId("setting-lang").value = currentLang;
    for (const key of ["ru", "en"]) {
        byId("lang-" + key).classList.toggle("active", key === currentLang);
    }
    all("[data-i18n]").forEach(el => {
        const text = t(el.dataset.i18n);
        if (el.tagName === "BUTTON") writeLabel(el, text, el.dataset.icon);
        else el.textContent = text;
    });
    all("[data-i18n-ph]").forEach(el => {
        el.placeholder = t(el.dataset.i18nPh);
        el.setAttribute("aria-label", el.placeholder);
    });
    all("[data-label]").forEach(el => {
        el.title = t(el.dataset.label);
        el.setAttribute("aria-label", el.title);
    });
    renderUpdates();
    renderAccounts();
    renderServers();
    renderBuilds();
    renderBackground();
    if (byId("tab-2").classList.contains("active")) searchMods();
}

function switchTab(idx) {
    closeMenus();
    if (idx !== 1) {
        byId("ely-password").value = "";
        byId("ely-totp").value = "";
    }
    all(".content").forEach(el => el.classList.toggle("active", el.id === "tab-" + idx));
    all("[data-tab]").forEach(el => {
        const current = Number(el.dataset.tab) === idx;
        el.classList.toggle("active", current);
        if (current) el.setAttribute("aria-current", "page");
        else el.removeAttribute("aria-current");
    });
    byId("tab-" + idx).scrollTop = 0;
    if (idx === 2) searchMods();
    if (idx === 7) renderWallpaperOptions();
}

function closeMenus() {
    all(".menu").forEach(menu => menu.hidden = true);
    all("[aria-expanded]").forEach(el => el.setAttribute("aria-expanded", "false"));
}

function toggleMenu(menuId, anchorId) {
    const menu = byId(menuId);
    const open = menu.hidden;
    closeMenus();
    if (open) {
        menu.hidden = false;
        byId(anchorId).setAttribute("aria-expanded", "true");
        menu.querySelector(".active, button")?.focus({preventScroll: true});
    }
}

// Home & appearance
function imageSource(name) {
    if (name === "custom") return readLocal("custom", "");
    return "assets/" + name + ".png";
}

function renderBackground() {
    byId("bg-layer").style.backgroundImage = "url(" + JSON.stringify(imageSource(background)) + ")";
    byId("dots").replaceChildren(...wallpapers.map(name => {
        const dot = document.createElement("i");
        dot.classList.toggle("current", name === background);
        return dot;
    }));
    if (byId("tab-7").classList.contains("active")) renderWallpaperOptions();
}

function chooseBackground(name) {
    storeLocal("background", name);
    background = name;
    renderBackground();
}

function cycleBackground(delta) {
    const index = (wallpapers.indexOf(background) + delta + wallpapers.length) % wallpapers.length;
    chooseBackground(wallpapers[index]);
}

function renderWallpaperOptions() {
    byId("wallpapers").replaceChildren(...wallpapers.map(name => {
        const option = button(t(name), () => chooseBackground(name));
        const img = document.createElement("img");
        img.alt = "";
        img.src = imageSource(name);
        option.className = "wallpaper";
        option.classList.toggle("active", name === background);
        option.setAttribute("aria-pressed", String(name === background));
        option.prepend(img);
        return option;
    }));
}

function addWallpaper(url) {
    storeLocal("custom", url);
    if (!wallpapers.includes("custom")) wallpapers.push("custom");
    chooseBackground("custom");
}

async function selectBg() {
    if (!pyApi?.select_bg_image) return byId("bg-file").click();
    const path = checked(await pyApi.select_bg_image());
    if (path) addWallpaper(fileUrl(path));
}

function fileUrl(path) {
    return encodeURI("file:///" + path.replaceAll("\\", "/").replace(/^\/+/, "")).replaceAll("#", "%23");
}

function selectedProfile() {
    return profiles.find(p => p.name === selectedName);
}

function renderQuickSelect() {
    const profile = selectedProfile();
    byId("selected-name").textContent = profile?.name || selectedLoader;
    byId("selected-detail").textContent = profile ? profile.loader + " · " + profile.version : t("latest");
    const canLaunch = profile && pyApi?.launch_build;
    const manage = pyApi ? "nav_builds" : "configure";
    const action = profile ? (canLaunch ? "run" : manage) : "btn_create";
    writeLabel(byId("quick-action"), t(action), profile ? (canLaunch ? "play" : "gear") : "plus");

    const menu = byId("quick-menu");
    menu.replaceChildren();
    profiles.forEach(p => {
        const el = button(p.name, () => selectProfile(p.name), "box");
        el.classList.toggle("active", p === profile);
        menu.append(el);
    });
    if (profiles.length) {
        menu.append(button(t("btn_create"), () => openBuildDialog(), "plus"));
    } else {
        for (const option of byId("build-loader").options) {
            const el = button(option.value, () => {
                selectedLoader = option.value;
                renderQuickSelect();
            }, "box");
            el.classList.toggle("active", option.value === selectedLoader);
            menu.append(el);
        }
    }
}

function selectProfile(name) {
    selectedName = name;
    storeLocal(pyApi ? "profile" : "local-profile", name);
    renderBuilds();
}

function quickAction() {
    const profile = selectedProfile();
    if (!profile) return openBuildDialog();
    if (pyApi?.launch_build) return launchBuild(profile.name);
    if (pyApi) return switchTab(0);
    openBuildDialog(profile);
}

// Offline choices do not replace a successful version catalog.
let versionRequest = 0;
let loadingVersions = null;
async function loadVersions() {
    const request = ++versionRequest;
    const select = byId("build-version");
    const previous = editing?.version;
    byId("retry-row").hidden = true;
    select.replaceChildren(new Option(t("loading"), ""));
    select.disabled = true;
    byId("submit-build").disabled = true;
    let versions;
    try {
        if (pyApi) {
            loadingVersions ??= pyApi.get_minecraft_versions().finally(() => { loadingVersions = null; });
            versions = checked(await loadingVersions);
        } else {
            const response = await fetch("https://piston-meta.mojang.com/mc/game/version_manifest_v2.json", {
                signal: AbortSignal.timeout(8000)
            });
            if (!response.ok) throw new Error();
            const data = await response.json();
            versions = data.versions.filter(v => v.type === "release").map(v => v.id);
        }
        if (!Array.isArray(versions) || !versions.length) throw new Error();
        if (request === versionRequest) storeLocal("versions", versions);
    } catch {
        if (request !== versionRequest) return;
        byId("retry-row").hidden = false;
        const cached = readLocal("versions", []);
        versions = Array.isArray(cached) && cached.length ? cached :
            ["1.21.1", "1.20.4", "1.20.1", "1.19.2", "1.18.2", "1.16.5", "1.12.2", "1.8.9"];
    }
    if (request !== versionRequest) return;
    if (previous && !versions.includes(previous)) versions.unshift(previous);
    select.replaceChildren(...versions.map(v => new Option(v, v)));
    if (previous) select.value = previous;
    select.disabled = false;
    byId("submit-build").disabled = false;
}

function openBuildDialog(profile = null) {
    editing = profile;
    byId("build-name").value = profile?.name || "";
    byId("build-loader").value = profile?.loader || selectedLoader;
    const locked = Boolean(profile?.version_id || profile?.has_files);
    byId("build-loader").disabled = locked;
    byId("version-locked").hidden = !locked;
    byId("form-title").textContent = t(profile ? "edit_build" : "create_build");
    byId("submit-build").textContent = t(profile ? "btn_save" : "btn_create");
    byId("build-dialog").showModal();
    byId("build-name").focus();
    if (locked) {
        ++versionRequest;
        byId("build-version").replaceChildren(new Option(profile.version, profile.version));
        byId("build-version").disabled = true;
        byId("retry-row").hidden = true;
        byId("submit-build").disabled = false;
    } else loadVersions();
}

async function createBuild() {
    const name = byId("build-name").value.trim();
    const version = byId("build-version").value;
    const loader = byId("build-loader").value;
    if (!name || !version) throw new Error(t("empty_field"));
    if (profiles.some(p => p !== editing && p.name.toLowerCase() === name.toLowerCase())) {
        throw new Error(t("duplicate"));
    }
    const profile = {name, version, loader};
    if (pyApi) {
        const result = checked(await pyApi.create_build(name, version, loader, editing?.name ?? null));
        if (editing) profiles = profiles.map(p => p.id === editing.id ? result.profile : p);
        else profiles.push(result.profile);
    } else {
        const updated = editing ? profiles.map(p => p === editing ? profile : p) : [...profiles, profile];
        storeLocal("profiles", updated);
        profiles = updated;
    }
    byId("build-dialog").close();
    selectProfile(name);
    showToast(t(editing ? "saved" : "added"));
}

function renderBuilds() {
    if (!selectedProfile()) selectedName = profiles[0]?.name || "";
    byId("fps-build").hidden = !pyApi?.preview_fps || !profiles.length;
    const box = byId("builds-list");
    box.replaceChildren();
    if (!profiles.length) message("builds-list", t("no_builds"));
    profiles.forEach(p => {
        const detail = [p.loader, p.version];
        if (p.version_id) detail.push(t("ready"));
        const row = item(p.name, detail.join(" · "), "box");
        const selected = p.name === selectedName;
        row.classList.toggle("current", selected);
        const status = document.createElement("span");
        status.dataset.build = p.name;
        status.textContent = statuses.get(p.name) || "";
        row.append(status);
        if (!selected) row.append(button(t("switch"), () => selectProfile(p.name)));
        row.append(button(t("edit"), () => openBuildDialog(p), "edit", !!pyApi));
        if (pyApi?.install_build) {
            if (p.version_id) {
                const repair = button(t("repair"), () => confirmRepair(p), "wrench");
                repair.className = "repair-button";
                row.append(repair);
            } else {
                row.append(button(t("install"), () => installBuild(p), "download"));
            }
        }
        if (pyApi?.launch_build) {
            const play = button(t("run"), () => launchBuild(p.name), "play");
            play.className = "primary";
            row.append(play);
        }
        if (pyApi?.open_profile_mods) row.append(button(t("mods_folder"), () => openMods(p.name), "folder", true));
        if (!pyApi || pyApi.delete_build) row.append(removeButton(() => deleteBuild(p.name)));
        box.append(row);
    });
    renderQuickSelect();
    fillModProfiles();
    const javaOptions = profiles.map(p => new Option(p.name + " · " + p.version, p.name));
    byId("java-profile").replaceChildren(...javaOptions, new Option(t("latest"), ""));
    byId("java-profile").value = selectedName;
}

function confirmRepair(profile) {
    if (nativeBusy) throw new Error(t("busy"));
    byId("repair-target").textContent = [profile.name, profile.loader, profile.version].join(" · ");
    const dialog = byId("repair-dialog");
    const apply = byId("repair-apply");
    apply.onclick = () => {
        dialog.close();
        perform(() => installBuild(profile), apply);
    };
    dialog.showModal();
}

async function installBuild(profile) {
    const result = await track(() => pyApi.install_build(profile.name));
    statuses.delete(profile.name);
    profiles = profiles.map(p => p.id === profile.id ? result.profile : p);
    renderBuilds();
    showToast(t(profile.version_id ? "repaired" : "ready") + " · " + profile.name);
}

function updateBuildStatus(name, status) {
    statuses.set(name, status);
    all("[data-build]").forEach(el => {
        if (el.dataset.build === name) el.textContent = status;
    });
}

async function refreshProfiles() {
    if (!pyApi) return;
    await perform(async () => {
        const data = checked(await pyApi.get_initial_data());
        profiles = data.profiles || [];
        renderBuilds();
    });
}

async function launchBuild(name, ip) {
    if (nativeBusy) return showError(t("busy"));
    if (!activeAccountId) {
        switchTab(1);
        return showError(t("need_auth"));
    }
    const pending = t("loading");
    updateBuildStatus(name, pending);
    try {
        await track(() => ip ? pyApi.launch_build(name, ip) : pyApi.launch_build(name));
        if (statuses.get(name) === pending) updateBuildStatus(name, "");
    } catch (error) {
        updateBuildStatus(name, t("error"));
        throw error;
    } finally {
        await refreshProfiles();
    }
}

async function openMods(name) {
    if (!name) throw new Error(t("choose_build"));
    checked(await pyApi.open_profile_mods(name));
}

async function deleteBuild(name) {
    if (!confirm(t("confirm") + " «" + name + "»?")) return;
    if (pyApi) checked(await pyApi.delete_build(name));
    const updated = profiles.filter(p => p.name !== name);
    if (!pyApi) storeLocal("profiles", updated);
    profiles = updated;
    statuses.delete(name);
    renderBuilds();
}

// Accounts
function renderAccounts() {
    const active = accounts.find(a => a.uuid === activeAccountId);
    const typeLabel = account => !account.account_type || account.account_type === "offline"
        ? t("login_offline") : account.account_type;
    byId("profile-name").textContent = active?.username || t("guest");
    byId("profile-desc").textContent = active ? typeLabel(active) : t("profile");
    byId("profile").title = t("nav_account");
    byId("profile").setAttribute("aria-label", t("nav_account"));
    const box = byId("accounts-list");
    box.replaceChildren();
    if (!accounts.length) message("accounts-list", t("no_accounts"));
    accounts.forEach(account => {
        const description = typeLabel(account) + (account === active ? " · " + t("active") : "");
        const row = item(account.username, description, "user");
        row.classList.toggle("current", account === active);
        if (account !== active) row.append(button(t("switch"), () => switchAccount(account.uuid)));
        row.append(removeButton(() => removeAccount(account.uuid)));
        box.append(row);
    });
}

function updateAccounts(list, id) {
    if (!pyApi) storeLocal("accounts", {list, id});
    accounts = list;
    activeAccountId = id;
    renderAccounts();
}

async function switchAccount(id) {
    if (pyApi) checked(await pyApi.switch_account(id));
    updateAccounts(accounts, id);
}

async function removeAccount(id) {
    const account = accounts.find(a => a.uuid === id);
    if (!confirm(t("confirm") + " «" + account.username + "»?")) return;
    if (pyApi) checked(await pyApi.remove_account(id));
    updateAccounts(accounts.filter(a => a.uuid !== id), activeAccountId === id ? null : activeAccountId);
}

async function login() {
    if (byId("auth-method").value === "elyby") {
        const password = byId("ely-password");
        const code = byId("ely-totp");
        try {
            const request = pyApi.start_elyby_login(byId("ely-login").value, password.value, code.value);
            password.value = "";
            code.value = "";
            const result = checked(await request);
            const account = result.account;
            updateAccounts([...accounts.filter(a => a.uuid !== account.uuid), account], account.uuid);
            showToast(t("success_ely"));
            byId("ely-login").value = "";
        } finally {
            password.value = "";
            code.value = "";
        }
        return;
    }
    const nick = byId("nickname").value.trim();
    if (!/^[a-zA-Z0-9_]{3,16}$/.test(nick)) throw new Error(t("nickname_error"));
    let account;
    if (pyApi) {
        const result = checked(await pyApi.add_account_offline(nick));
        account = result.account;
    } else {
        account = accounts.find(a => a.username.toLowerCase() === nick.toLowerCase()) ||
            {uuid: crypto.randomUUID(), username: nick, account_type: "offline"};
    }
    const exists = accounts.some(a => a.uuid === account.uuid);
    updateAccounts(exists ? accounts : [...accounts, account], account.uuid);
    byId("nickname").value = "";
}

// Mod catalogs
function fillModProfiles() {
    const sel = byId("mod-profile");
    const options = profiles.filter(p => p.loader.toLowerCase() !== "vanilla");
    sel.replaceChildren(new Option(t("choose_build"), ""));
    options.forEach(p => sel.add(new Option(p.name + " · " + p.loader + " " + p.version, p.name)));
    sel.value = options.find(p => p.name === selectedName)?.name || "";
    syncLoader();
}

function modTarget() {
    return profiles.find(p => p.name === byId("mod-profile").value);
}

function syncLoader() {
    const p = modTarget();
    byId("mod-loader").disabled = !!p;
    if (p) byId("mod-loader").value = p.loader.toLowerCase();
    byId("mod-tools").hidden = !p || !(pyApi?.open_profile_mods || pyApi?.list_profile_mods || pyApi?.preview_fps);
}

function renderFpsRows(rows, installed = false, listId = "fps-results") {
    const list = byId(listId);
    list.replaceChildren();
    for (const entry of rows) {
        const status = installed && entry.status === "add" ? "done" : entry.status;
        const glyph = {add: "download", present: "check", done: "check"}[status] || "close";
        const row = item(entry.title, localModError(entry.detail) || "", glyph);
        row.dataset.status = status;
        const label = document.createElement("span");
        label.textContent = t("fps_" + status);
        row.append(label);
        list.append(row);
    }
}

async function previewFps(profile) {
    if (!profile) return showError(t("choose_build"));
    if (profile.loader === "Vanilla") return showError(t("fps_vanilla"));
    if (nativeBusy) return showError(t("busy"));
    const dialog = byId("fps-dialog");
    const apply = byId("fps-apply");
    const summary = byId("fps-summary");
    byId("fps-target").textContent = [profile.name, profile.loader, profile.version].join(" · ");
    byId("fps-results").replaceChildren();
    summary.textContent = t("fps_scan");
    apply.hidden = true;
    dialog.showModal();
    let plan;
    try {
        plan = await track(() => pyApi.preview_fps(profile.name));
    } catch (error) {
        summary.textContent = error.message || t("failed");
        return;
    }
    if (!dialog.open) return;
    renderFpsRows(plan.rows);
    if (!plan.count) {
        summary.textContent = t(plan.rows.every(row => row.status === "present") ? "fps_all" : "fps_none");
        return;
    }
    summary.textContent = t("fps_hint");
    apply.hidden = false;
    writeLabel(apply, t("install") + " · " + plan.count, "download");
    apply.onclick = () => perform(async () => {
        summary.textContent = t("mods") + "…";
        try {
            await track(() => pyApi.install_fps(profile.name, plan.token));
        } catch (error) {
            summary.textContent = error.message || t("failed");
            if (!dialog.open) showError(summary.textContent);
            return;
        }
        profile.has_files = true;
        apply.hidden = true;
        renderFpsRows(plan.rows, true);
        summary.textContent = t("fps_finish");
        if (!dialog.open) showToast(t("installed_mod") + " · " + profile.name);
        if (byId("tab-2").classList.contains("active") && modTarget() === profile) {
            await refreshInstalledMods();
        }
    }, apply);
}

const catalogCache = new Map();
let activeSearch;
async function browseCatalog(query, loader, version) {
    const facets = [["project_type:mod"], ["categories:" + loader]];
    if (version) facets.push(["versions:" + version]);
    const params = new URLSearchParams({query, limit: 12, facets: JSON.stringify(facets)});
    if (!query) params.set("index", "downloads");
    const key = params.toString();
    if (activeSearch?.key === key) return activeSearch.promise;
    activeSearch?.controller.abort();
    const cached = catalogCache.get(key);
    if (cached && cached.expires > Date.now()) return cached.hits;
    const controller = new AbortController();
    const timer = setTimeout(() => controller.abort(),12000);
    const promise = fetch("https://api.modrinth.com/v2/search?" + key, {signal:controller.signal})
        .then(async response => {
            if (!response.ok) throw new Error(response.status === 429 ? t("rate_limit") : "HTTP " + response.status);
            const {hits} = await response.json();
            if (!Array.isArray(hits)) throw new Error("Invalid catalog");
            if (catalogCache.size >= 8) catalogCache.delete(catalogCache.keys().next().value);
            catalogCache.set(key,{hits,expires:Date.now()+120000});
            return hits;
        }).finally(() => {
            clearTimeout(timer);
            if (activeSearch?.controller === controller) activeSearch = null;
        });
    activeSearch = {key,controller,promise};
    return promise;
}

async function searchMods() {
    const request = ++modRequest;
    const query = byId("mod-search").value.trim();
    const p = modTarget();
    const loader = p ? p.loader.toLowerCase() : byId("mod-loader").value;
    message("mods-list", t("loading"));
    try {
        if (byId("mod-source").value === "curseforge") {
            if (!p) return message("mods-list", t("choose_build"));
            activeSearch?.controller.abort();
            const response = await pyApi.search_curseforge(query, p.version, loader);
            if ([401,403].includes(response?.status)) throw new Error(t("cf_auth"));
            const result = checked(response);
            if (request === modRequest && Array.isArray(result)) renderCurseForgeMods(result);
            return;
        }
        let mods;
        if (pyApi?.search_mods && pyApi?.get_popular_mods) {
            mods = query ? await pyApi.search_mods(query, loader) : await pyApi.get_popular_mods(loader);
        } else {
            mods = await browseCatalog(query, loader, p?.version);
        }
        if (request === modRequest) renderModrinth(checked(mods));
    } catch (error) {
        if (request !== modRequest) return;
        message("mods-list", byId("mod-source").value === "curseforge" || error.message === t("rate_limit") ? error.message : t("network"));
        byId("mods-list").append(button(t("retry"), searchMods));
    }
}

async function modPlan(target, source, mod) {
    if (target !== modTarget()) throw new Error(t("choose_build"));
    if (nativeBusy) throw new Error(t("busy"));
    const dialog = byId("plan-dialog"), apply = byId("plan-apply");
    const summary = byId("plan-summary"), options = byId("plan-options");
    const progress = byId("plan-progress");
    const id = String(source === "curseforge" ? mod.id : mod.project_id || mod.slug);
    const selected = new Set();
    byId("plan-target").textContent = [target.name, target.loader, target.version].join(" · ");
    byId("plan-results").replaceChildren();
    byId("plan-optional").hidden = progress.hidden = true;
    dialog.showModal();
    const lock = value => options.querySelectorAll("input").forEach(c => c.disabled = value);
    async function refresh() {
        apply.hidden = true;
        lock(true);
        summary.textContent = t("fps_scan");
        let plan;
        try {
            plan = await track(() => pyApi.preview_mod(target.name, source, id, JSON.stringify([...selected])));
        } catch (error) {
            byId("plan-results").replaceChildren();
            summary.textContent = error.message;
            lock(false);
            return;
        }
        if (!dialog.open) return;
        renderFpsRows(plan.rows, false, "plan-results");
        byId("plan-optional").hidden = !plan.optional.length;
        options.replaceChildren();
        selected.clear();
        for (const opt of plan.optional) {
            const label = document.createElement("label");
            const check = document.createElement("input");
            check.type = "checkbox";
            check.checked = opt.selected;
            if (opt.selected) selected.add(opt.id);
            check.onchange = () => {
                if (check.checked) selected.add(opt.id);
                else selected.delete(opt.id);
                refresh();
            };
            label.append(check, opt.title);
            options.append(label);
        }
        apply.hidden = !plan.count;
        summary.textContent = plan.count ? (plan.bytes / 1048576).toLocaleString(currentLang,
            {maximumFractionDigits:2}) + " MB" : t("mod_ready");
        writeLabel(apply, t("install") + " · " + plan.count, "download");
        apply.onclick = () => perform(async () => {
            apply.hidden = true;
            lock(true);
            progress.removeAttribute("value");
            progress.hidden = false;
            summary.textContent = t("mods") + "…";
            try {
                await track(() => pyApi.install_mod_plan(target.name, plan.token));
                target.has_files = true;
                renderFpsRows(plan.rows, true, "plan-results");
                summary.textContent = t("installed_mod");
                if (!dialog.open) showToast(summary.textContent);
            } catch (error) {
                summary.textContent = error.message;
                if (!dialog.open) showError(error.message);
            } finally {
                progress.hidden = true;
            }
        }, apply);
    }
    await refresh();
}

function renderCatalog(mods, curseforge) {
    const box = byId("mods-list");
    box.replaceChildren();
    if (!mods.length) return message("mods-list", t("no_mods"));
    const target = modTarget();
    for (const mod of mods) {
        const row = item(mod.title || mod.name, mod.description || mod.summary || "", "puzzle");
        if (/^https:\/\/(?:cdn\.modrinth\.com|[\w-]+\.forgecdn\.net)\//i.test(mod.icon_url)) {
            const img = new Image(44,44);
            img.loading = "lazy";
            img.alt = "";
            img.referrerPolicy = "no-referrer";
            img.onerror = () => img.replaceWith(icon("puzzle"));
            img.src = mod.icon_url;
            row.firstChild.replaceWith(img);
        }
        if (/^[\w-]{1,160}$/.test(mod.slug || "")) {
            const link = document.createElement("a");
            link.href = (curseforge ? "https://www.curseforge.com/minecraft/mc-mods/" :
                "https://modrinth.com/mod/") + mod.slug;
            link.target = "_blank";
            link.rel = "noopener noreferrer";
            link.title = t("view_mod");
            link.setAttribute("aria-label", link.title);
            link.append(icon("out"));
            row.append(link);
        }
        if (mod.blocked) {
            const note = document.createElement("small");
            note.className = "blocked";
            note.textContent = t("cf_blocked");
            row.append(note);
        } else if (target && pyApi?.preview_mod && pyApi?.install_mod_plan) {
            row.append(button(t("download_to"), () => modPlan(target, curseforge ? "curseforge" : "modrinth", mod),
                "download", true));
        }
        box.append(row);
    }
}

function renderModrinth(mods) { renderCatalog(mods, false); }
function renderCurseForgeMods(mods) {
    if (byId("mod-source").value === "curseforge") renderCatalog(mods, true);
}

async function refreshInstalledMods() {
    const target = modTarget();
    if (!target) throw new Error(t("choose_build"));
    const request = ++modRequest;
    const mods = checked(await pyApi.list_profile_mods(target.name));
    if (request !== modRequest) return;
    if (!mods.length) return message("mods-list", t("no_installed"));
    byId("mods-list").replaceChildren(...mods.map(m => item(m.name, m.size, "puzzle")));
}

// Servers
function renderServers() {
    const box = byId("servers-list");
    box.replaceChildren();
    if (!servers.length) message("servers-list", t("no_servers"));
    servers.forEach(server => {
        const row = item(server.name, server.ip, "server");
        if (pyApi?.launch_build) row.append(button(t("connect"), () => launchServer(server.ip), "play"));
        row.append(removeButton(() => removeServer(server.ip)));
        box.append(row);
    });
}

async function addServer() {
    const name = byId("server-name").value.trim();
    const ip = byId("server-ip").value.trim();
    if (!name || !ip) throw new Error(t("empty_field"));
    if (servers.some(s => s.ip.toLowerCase() === ip.toLowerCase())) throw new Error(t("duplicate"));
    const updated = [...servers, {name, ip}];
    if (pyApi) checked(await pyApi.add_server(name, ip));
    else storeLocal("servers", updated);
    servers = updated;
    byId("server-form").reset();
    renderServers();
}

async function removeServer(ip) {
    if (!confirm(t("confirm") + " «" + ip + "»?")) return;
    const updated = servers.filter(s => s.ip !== ip);
    if (pyApi) checked(await pyApi.remove_server(ip));
    else storeLocal("servers", updated);
    servers = updated;
    renderServers();
}

async function launchServer(ip) {
    const profile = selectedProfile();
    if (!profile) {
        switchTab(0);
        return showError(t("choose_build"));
    }
    await launchBuild(profile.name, ip);
}

// Krenex AI
function addMessage(text, className) {
    const chat = byId("chat-box");
    const line = document.createElement("p");
    line.textContent = text;
    line.className = className;
    chat.append(line);
    chat.scrollTop = chat.scrollHeight;
}

async function sendAIMessage() {
    const input = byId("ai-input");
    const text = input.value.trim();
    if (!text || document.querySelector(".typing")) return;
    addMessage(t("you") + " · " + text, "mine");
    input.value = "";
    addMessage("…", "typing");
    try {
        const reply = checked(await pyApi.ask_ai(text));
        if (typeof reply === "string") receiveAIMessage(reply);
    } catch (error) {
        document.querySelector(".typing")?.remove();
        throw error;
    }
}

function receiveAIMessage(reply) {
    document.querySelector(".typing")?.remove();
    addMessage("AI · " + reply, "reply");
}

// Settings and initialization
async function saveSettings() {
    const ram = byId("ram").value;
    const lang = byId("setting-lang").value;
    if (pyApi) {
        checked(await pyApi.save_settings(ram, lang));
    } else {
        storeLocal("ram", ram);
    }
    storeLocal("lang", lang);
    setLang(lang);
    showToast(t("saved"));
}

async function browseFolder() {
    const path = checked(await pyApi.select_folder());
    if (path) byId("mc-path").value = path;
}

function applyCapabilities() {
    all("[data-api]").forEach(el => el.hidden = !pyApi?.[el.dataset.api]);
    all("[data-local]").forEach(el => el.hidden = !!pyApi);
}

function loadLocal() {
    const list = value => Array.isArray(value) ? value.filter(item => item && typeof item === "object") : [];
    profiles = list(readLocal("profiles", []));
    servers = list(readLocal("servers", []));
    const saved = readLocal("accounts", {});
    accounts = list(saved.list);
    activeAccountId = saved.id;
    selectedName = readLocal("local-profile", "");
    byId("ram").value = readLocal("ram", 4096);
    if (readLocal("custom", "")) wallpapers.push("custom");
    const bg = readLocal("background", "hero");
    if (wallpapers.includes(bg)) background = bg;
    const language = readLocal("lang", "ru") === "en" ? "en" : "ru";
    if (window.chrome?.webview) {
        currentLang = language;
        document.documentElement.lang = language;
        return; // connectBridge renders once after the native profile is available.
    }
    applyCapabilities();
    setLang(language);
}

async function connectBridge() {
    const api = window.krenexApi ?? window.pywebview?.api;
    if (!api?.get_initial_data || pyApi === api) return;
    const data = checked(await api.get_initial_data({
        profiles, accounts, active_account: activeAccountId, servers,
        lang: currentLang, ram: byId("ram").value
    }));
    pyApi = api;
    const settings = data.settings || {};
    byId("mc-path").value = settings.mc_dir || "";
    byId("ram").value = settings.ram || 4096;
    byId("ram").max = settings.ram_max || 1048576;
    if (settings.bg_image && !readLocal("background", "")) addWallpaper(fileUrl(settings.bg_image));
    accounts = data.accounts || [];
    activeAccountId = data.active_account;
    servers = settings.servers || [];
    profiles = data.profiles || [];
    selectedName = readLocal("profile", selectedName);
    byId("mod-source").options[1].hidden = !(data.cf_enabled && api.search_curseforge);
    applyCapabilities();
    byId("update-repo").value = data.update_repository || "";
    updateState.current = data.app_version || "1.0";
    setLang(readLocal("lang", settings.lang || currentLang));
    const elapsed = Date.now() - Number(readLocal("updateChecked",0));
    if (api.check_updates && (!Number.isFinite(elapsed) || elapsed < 0 || elapsed >= 86400000)) {
        setTimeout(() => checkUpdates(true),1200);
    }
}

all("[data-icon]:not([data-i18n])").forEach(el => {
    if (el.classList.contains("nav-btn")) writeLabel(el, el.textContent, el.dataset.icon);
    else el.prepend(icon(el.dataset.icon));
});
all("[data-tab]").forEach(el => el.addEventListener("click", () => switchTab(Number(el.dataset.tab))));
all("dialog").forEach(dialog => {
    dialog.querySelector(".exit").addEventListener("click", () => dialog.close());
    dialog.addEventListener("close", () => dialog.querySelector(".toast")?.remove());
});
document.addEventListener("click", event => {
    if (!event.target.closest("[aria-expanded]")) closeMenus();
});
document.addEventListener("keydown", event => {
    if (event.key === "Escape") {
        const anchor = document.querySelector('[aria-expanded="true"]');
        closeMenus();
        anchor?.focus();
    }
});
byId("lang").onclick = () => toggleMenu("language-menu", "lang");
byId("quick-select").onclick = () => toggleMenu("quick-menu", "quick-select");
for (const lang of ["ru", "en"]) {
    bindClick("lang-" + lang, () => {
        storeLocal("lang", lang);
        setLang(lang);
    });
}
bindClick("fullscreen", async () => {
    if (pyApi?.toggle_fullscreen) return pyApi.toggle_fullscreen();
    if (document.fullscreenElement) await document.exitFullscreen();
    else await document.documentElement.requestFullscreen();
});
bindClick("prev", () => cycleBackground(-1));
bindClick("next", () => cycleBackground(1));
bindClick("custom-bg", selectBg);
byId("bg-file").addEventListener("change", event => {
    const file = event.target.files[0];
    event.target.value = "";
    if (!file) return;
    if (!["image/png", "image/jpeg", "image/webp"].includes(file.type) || file.size > 2 * 1024 * 1024) {
        return showError(t("bg_error"));
    }
    const reader = new FileReader();
    reader.onload = () => perform(async () => {
        const image = new Image();
        image.src = reader.result;
        await image.decode();
        addWallpaper(reader.result);
    });
    reader.onerror = () => showError(t("bg_error"));
    reader.readAsDataURL(file);
});
bindClick("quick-action", quickAction);
bindClick("new-build", () => openBuildDialog());
bindClick("fps-build", () => previewFps(selectedProfile()));
bindClick("fps-mods", () => previewFps(modTarget()));
bindClick("retry", loadVersions);
bindForm("build-form", createBuild);
bindForm("server-form", addServer);
bindForm("settings-form", saveSettings);
bindForm("login-form", login);
bindForm("chat-form", sendAIMessage);
bindForm("mod-form", searchMods);
byId("auth-method").onchange = () => {
    const offline = byId("auth-method").value === "offline";
    byId("nickname").hidden = !offline;
    byId("nickname").disabled = !offline;
    byId("account-submit").hidden = !offline;
    byId("account-submit").disabled = !offline;
    byId("ely-fields").hidden = offline;
    byId("ely-fields").disabled = offline;
    byId("ely-password").value = "";
    byId("ely-totp").value = "";
};
for (const id of ["mod-profile", "mod-loader", "mod-source"]) {
    byId(id).onchange = () => {
        syncLoader();
        searchMods();
    };
}
bindClick("open-mods", () => openMods(modTarget()?.name));
bindClick("installed-mods", refreshInstalledMods);
bindClick("browse", browseFolder);
bindClick("shortcut", async () => showToast(checked(await pyApi.create_shortcut()).message));
byId("check-updates").onclick = () => checkUpdates();
byId("update-save").onclick = async () => {
    const input = byId("update-repo");
    byId("update-save").disabled = byId("check-updates").disabled = true;
    let saved;
    try {
        saved = await pyApi.set_update_repository(input.value.trim());
    } catch {} finally {
        byId("update-save").disabled = byId("check-updates").disabled = false;
    }
    if (!saved?.success) {
        updateState = {current:updateState.current, message:saved?.error === "update_source" ? "update_source" : "failed"};
        renderUpdates();
        return;
    }
    input.value = saved.repository;
    await checkUpdates();
};
byId("update-file").onclick = () => byId("update-json").click();
byId("update-json").onchange = event => {
    const file = event.target.files[0];
    event.target.value = "";
    if (file) checkUpdates(false,file);
};
bindClick("update-open", async () => checked(await pyApi.open_updates()));
bindClick("game-folder", async () => checked(await pyApi.open_game_folder()));
bindClick("logs", async () => checked(await pyApi.open_logs()));
bindClick("java", async () => {
    const java = await track(() => pyApi.install_java(byId("java-profile").value || null));
    showToast(t("ready") + " · Java " + java.major + " · Minecraft " + java.version);
});
bindClick("discord", async () => checked(await pyApi.open_discord()));
bindClick("skins", async () => checked(await pyApi.open_skin_editor()));

loadLocal();
switchTab(6);
window.addEventListener("pywebviewready", () => perform(connectBridge));
if (window.chrome?.webview) {
    // A failed desktop load must never silently switch to a second local profile store.
    const initialize = async () => {
        const roots = [document.querySelector(".sidebar"),document.querySelector("main")];
        roots.forEach(el => el.inert = true);
        try {
            if (!window.krenexApi) throw new Error("WebView2 · bridge.js");
            await connectBridge();
            roots.forEach(el => el.inert = false);
        } catch (error) {
            const box = document.createElement("div");
            box.className = "toast error startup-error";
            box.setAttribute("role","alert");
            box.textContent = t("start_error") + " " + (error.message || "");
            box.append(button(t("retry"), () => { box.remove(); return initialize(); }));
            byId("toast-wrap").replaceChildren(box);
        }
    };
    initialize();
} else if (window.krenexApi || window.pywebview?.api) perform(connectBridge);
