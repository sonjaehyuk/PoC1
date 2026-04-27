#include "welib.h"

#include <emscripten.h>
#include <stddef.h>
#include <stdio.h>

static bool logged_in = false;
static char actor_id[64] = "anonymous";
static bool actor_id_allowed = false;
static bool local_storage_allowed = false;

/*
 * This file is platform-owned glue. Game code calls the C API below; only this
 * layer is allowed to embed Emscripten JavaScript and talk to the parent shell.
 */
EM_JS(int, welib_js_is_logged_in, (), {
    return Module.welibState && Module.welibState.loggedIn ? 1 : 0;
});

EM_JS(int, welib_js_copy_current_actor_id, (char *buffer, int buffer_len), {
    const actorId = Module.welibState && Module.welibState.actorId ? Module.welibState.actorId : "anonymous";
    stringToUTF8(actorId, buffer, buffer_len);
    return lengthBytesUTF8(actorId);
});

EM_JS(int, welib_js_actor_id_allowed, (), {
    return Module.welibState && Module.welibState.actorIdAllowed ? 1 : 0;
});

EM_JS(int, welib_js_local_storage_allowed, (), {
    return Module.welibState && Module.welibState.localStorageAllowed ? 1 : 0;
});

EM_JS(float, welib_js_audio_volume, (), {
    if (!Module.welibState || typeof Module.welibState.audioVolume !== "number") return 1.0;
    return Module.welibState.audioVolume;
});

EM_JS(void, welib_js_request_audio_volume, (float volume), {
    __welibRpc("setAudioVolume", { volume, source: "game" });
});

EM_JS(void, welib_js_request_fullscreen, (), {
    __welibRpc("requestFullscreen", { source: "game" });
});

EM_JS(void, welib_js_request_display_size, (int width, int height), {
    __welibRpc("setDisplaySize", { width, height, source: "game" });
});

EM_ASYNC_JS(int, welib_js_request_permissions, (
    const char *title,
    const char *reason,
    int request_actor_id,
    int request_local_storage,
    const char *local_storage_reason,
    const WelibOriginPermission *fetch_origins,
    int fetch_origin_count,
    const WelibOriginPermission *websocket_origins,
    int websocket_origin_count
), {
    // Keep pointer walking inside the platform glue so game code only passes C structs.
    const readText = (ptr) => ptr ? UTF8ToString(ptr) : "";
    const readOriginPermissions = (basePtr, count) => {
        const items = [];
        if (!basePtr || count <= 0) return items;

        for (let i = 0; i < count; i += 1) {
            const offset = (basePtr >> 2) + i * 2;
            const originPtr = HEAPU32[offset];
            const reasonPtr = HEAPU32[offset + 1];
            items.push({
                origin: readText(originPtr),
                reason: readText(reasonPtr)
            });
        }

        return items;
    };

    const result = await __welibRpc("requestPermissions", {
        title: readText(title),
        reason: readText(reason),
        actorId: request_actor_id !== 0,
        localStorage: request_local_storage !== 0,
        localStorageReason: readText(local_storage_reason),
        fetchOrigins: readOriginPermissions(fetch_origins, fetch_origin_count),
        websocketOrigins: readOriginPermissions(websocket_origins, websocket_origin_count)
    });

    const actorBit = result.actorIdGranted ? 1 : 0;
    const storageBit = result.localStorageGranted ? 1 : 0;
    const fetchCount = Math.min(result.fetchGrantedCount || 0, 255);
    const websocketCount = Math.min(result.websocketGrantedCount || 0, 255);
    const deniedCount = Math.min(result.deniedCount || 0, 255);
    // Pack the small grant result into one integer because EM_ASYNC_JS returns
    // scalars more simply than writing a C output struct from JavaScript.
    return actorBit | (storageBit << 1) | (fetchCount << 2) | (websocketCount << 10) | (deniedCount << 18);
});

EM_ASYNC_JS(int, welib_js_request_consent, (const char *scope, const char *reason), {
    const scopeText = UTF8ToString(scope);
    const reasonText = UTF8ToString(reason);
    const granted = await __welibRpc("requestConsent", { scope: scopeText, reason: reasonText });
    return granted ? 1 : 0;
});

EM_ASYNC_JS(int, welib_js_fetch_text, (const char *url, const char *reason, char *buffer, int buffer_len), {
    try {
        const rawUrl = UTF8ToString(url);
        const reasonText = UTF8ToString(reason);
        const result = await __welibRpc("fetchText", { url: rawUrl, reason: reasonText });
        stringToUTF8(result.body, buffer, buffer_len);
        return result.status;
    } catch (error) {
        const message = error && error.message ? error.message : String(error);
        stringToUTF8(message, buffer, buffer_len);
        return -1;
    }
});

EM_ASYNC_JS(int, welib_js_storage_set_text, (const char *key, const char *value, const char *reason), {
    try {
        await __welibRpc("storageSetText", {
            key: UTF8ToString(key),
            value: UTF8ToString(value),
            reason: UTF8ToString(reason)
        });
        return 1;
    } catch (_error) {
        return 0;
    }
});

EM_ASYNC_JS(int, welib_js_storage_get_text, (const char *key, const char *reason, char *buffer, int buffer_len), {
    try {
        const value = await __welibRpc("storageGetText", {
            key: UTF8ToString(key),
            reason: UTF8ToString(reason)
        });
        if (value === null || value === undefined) return 0;
        stringToUTF8(String(value), buffer, buffer_len);
        return lengthBytesUTF8(String(value));
    } catch (error) {
        const message = error && error.message ? error.message : String(error);
        stringToUTF8(message, buffer, buffer_len);
        return -1;
    }
});

EM_ASYNC_JS(int, welib_js_storage_delete, (const char *key, const char *reason), {
    try {
        await __welibRpc("storageDelete", {
            key: UTF8ToString(key),
            reason: UTF8ToString(reason)
        });
        return 1;
    } catch (_error) {
        return 0;
    }
});

EM_ASYNC_JS(int, welib_js_websocket_connect, (const char *url, const char *reason), {
    try {
        const rawUrl = UTF8ToString(url);
        const reasonText = UTF8ToString(reason);
        const connected = await __welibRpc("websocketConnect", { url: rawUrl, reason: reasonText });
        Module.welibSocketMessages = [];
        return connected ? 1 : 0;
    } catch (_error) {
        return 0;
    }
});

EM_JS(int, welib_js_websocket_connected, (), {
    return Module.welibState && Module.welibState.websocketConnected ? 1 : 0;
});

EM_ASYNC_JS(int, welib_js_websocket_send_text, (const char *message), {
    try {
        return await __welibRpc("websocketSendText", { message: UTF8ToString(message) }) ? 1 : 0;
    } catch (_error) {
        return 0;
    }
});

EM_ASYNC_JS(int, welib_js_websocket_poll_message, (char *buffer, int buffer_len), {
    try {
        const message = await __welibRpc("websocketPollMessage", {});
        if (!message) return 0;
        stringToUTF8(String(message), buffer, buffer_len);
        return lengthBytesUTF8(String(message));
    } catch (_error) {
        return 0;
    }
});

EM_JS(void, welib_js_websocket_close, (), {
    __welibRpc("websocketClose", {});
});

void welib_console_hello(void)
{
    puts("hello world from welib");
}

void welib_sync_session(void)
{
    // The parent runtime owns session truth; this cache gives game code cheap,
    // synchronous reads during the raylib frame loop.
    logged_in = welib_js_is_logged_in() != 0;
    actor_id_allowed = welib_js_actor_id_allowed() != 0;
    local_storage_allowed = welib_js_local_storage_allowed() != 0;
    welib_js_copy_current_actor_id(actor_id, (int)sizeof(actor_id));
}

bool welib_is_logged_in(void)
{
    return logged_in;
}

const char *welib_current_actor_id(void)
{
    return actor_id;
}

bool welib_actor_id_allowed(void)
{
    return actor_id_allowed;
}

bool welib_local_storage_allowed(void)
{
    return local_storage_allowed;
}

bool welib_request_permissions(const WelibPermissionRequest *request, WelibPermissionGrant *grant)
{
    if (grant != NULL)
    {
        grant->actor_id_granted = false;
        grant->local_storage_granted = false;
        grant->fetch_origin_granted_count = 0;
        grant->websocket_origin_granted_count = 0;
        grant->denied_count = 0;
    }
    if (request == NULL) return false;

    int packed = welib_js_request_permissions(
        request->title,
        request->reason,
        request->request_actor_id ? 1 : 0,
        request->request_local_storage ? 1 : 0,
        request->local_storage_reason,
        request->fetch_origins,
        request->fetch_origin_count,
        request->websocket_origins,
        request->websocket_origin_count
    );

    WelibPermissionGrant parsed = {
        .actor_id_granted = (packed & 1) != 0,
        .local_storage_granted = (packed & 2) != 0,
        .fetch_origin_granted_count = (packed >> 2) & 0xff,
        .websocket_origin_granted_count = (packed >> 10) & 0xff,
        .denied_count = (packed >> 18) & 0xff,
    };

    // Permission decisions can update runtime state that later synchronous
    // getters expose to the game.
    actor_id_allowed = welib_js_actor_id_allowed() != 0;
    local_storage_allowed = welib_js_local_storage_allowed() != 0;
    welib_js_copy_current_actor_id(actor_id, (int)sizeof(actor_id));

    if (grant != NULL) *grant = parsed;
    return parsed.actor_id_granted ||
        parsed.local_storage_granted ||
        parsed.fetch_origin_granted_count > 0 ||
        parsed.websocket_origin_granted_count > 0;
}

bool welib_request_consent(const char *scope, const char *reason)
{
    return welib_js_request_consent(scope, reason) != 0;
}

bool welib_storage_set_text(const char *key, const char *value, const char *reason)
{
    bool ok = welib_js_storage_set_text(key, value, reason) != 0;
    local_storage_allowed = welib_js_local_storage_allowed() != 0;
    return ok;
}

int welib_storage_get_text(const char *key, const char *reason, char *buffer, int buffer_len)
{
    int result = welib_js_storage_get_text(key, reason, buffer, buffer_len);
    local_storage_allowed = welib_js_local_storage_allowed() != 0;
    return result;
}

bool welib_storage_delete(const char *key, const char *reason)
{
    bool ok = welib_js_storage_delete(key, reason) != 0;
    local_storage_allowed = welib_js_local_storage_allowed() != 0;
    return ok;
}

float welib_audio_volume(void)
{
    return welib_js_audio_volume();
}

void welib_request_audio_volume(float volume)
{
    // Clamp convenience requests before they cross the RPC boundary. The parent
    // still owns the final decision and browser-side application.
    if (volume < 0.0f) volume = 0.0f;
    if (volume > 1.0f) volume = 1.0f;
    welib_js_request_audio_volume(volume);
}

void welib_request_fullscreen(void)
{
    welib_js_request_fullscreen();
}

void welib_request_display_size(int width, int height)
{
    if (width < 320) width = 320;
    if (height < 180) height = 180;
    welib_js_request_display_size(width, height);
}

int welib_fetch_text(const char *url, const char *reason, char *buffer, int buffer_len)
{
    return welib_js_fetch_text(url, reason, buffer, buffer_len);
}

bool welib_websocket_connect(const char *url, const char *reason)
{
    return welib_js_websocket_connect(url, reason) != 0;
}

bool welib_websocket_connected(void)
{
    return welib_js_websocket_connected() != 0;
}

bool welib_websocket_send_text(const char *message)
{
    return welib_js_websocket_send_text(message) != 0;
}

int welib_websocket_poll_message(char *buffer, int buffer_len)
{
    return welib_js_websocket_poll_message(buffer, buffer_len);
}

void welib_websocket_close(void)
{
    welib_js_websocket_close();
}
