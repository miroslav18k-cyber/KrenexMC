"use strict";

// Only the desktop build loads this bridge, before the shared launcher UI.
(() => {
    const web = window.chrome?.webview;
    if (!web) return;
    document.documentElement.classList.add("native");
    const methods = [
        "get_initial_data", "set_update_repository", "check_updates", "open_updates", "get_minecraft_versions", "save_settings", "toggle_fullscreen",
        "add_account_offline", "start_elyby_login", "switch_account", "remove_account",
        "add_server", "remove_server", "create_build", "delete_build", "install_build",
        "launch_build", "install_java", "open_game_folder", "open_logs", "open_profile_mods",
        "search_curseforge", "preview_mod", "install_mod_plan", "list_profile_mods", "download_mod", "preview_fps", "install_fps", "get_activity"
    ];
    const pending = new Map();
    let serial = 0;
    web.addEventListener("message", ({data}) => {
        if (!data || !Number.isSafeInteger(data.id)) return;
        const finish = pending.get(data.id);
        if (!finish) return;
        pending.delete(data.id);
        finish(data.result);
    });
    const api = Object.create(null);
    for (const method of methods) {
        api[method] = (...args) => new Promise((resolve, reject) => {
            const id = ++serial;
            // Installation and play may legitimately last for hours.
            const timeout = ["get_activity","get_initial_data","toggle_fullscreen"].includes(method)
                ? setTimeout(() => {
                    pending.delete(id);
                    resolve({success:false, code:"timeout"});
                },15000) : null;
            pending.set(id, result => {
                clearTimeout(timeout);
                resolve(result);
            });
            try {
                const request = {id, method, args};
                if (JSON.stringify(request).length > 950000) throw new Error("KrenexMC · Request too large");
                web.postMessage(request);
            } catch (error) {
                clearTimeout(timeout);
                pending.delete(id);
                reject(error);
            }
        });
    }
    window.krenexApi = Object.freeze(api);
    document.addEventListener("keydown", event => {
        if (event.key !== "F11" || event.altKey || event.ctrlKey || event.shiftKey) return;
        event.preventDefault();
        if (!event.repeat) api.toggle_fullscreen();
    });
})();
