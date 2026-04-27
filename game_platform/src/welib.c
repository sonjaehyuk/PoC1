#include "welib.h"

#include <emscripten.h>
#include <stddef.h>
#include <stdio.h>

static bool logged_in = false;
static char actor_id[64] = "anonymous";
static bool actor_id_allowed = false;
static bool local_storage_allowed = false;

EM_JS(int, welib_js_is_logged_in, (), {
    const runtime = window.parent && window.parent.__poc1PlatformRuntime;
    if (!runtime) return 0;
    return runtime.session.loggedIn ? 1 : 0;
});

EM_JS(int, welib_js_copy_current_actor_id, (char *buffer, int buffer_len), {
    const runtime = window.parent && window.parent.__poc1PlatformRuntime;
    const actorId = runtime ? runtime.getActorIdForGame() : "anonymous";
    stringToUTF8(actorId, buffer, buffer_len);
    return lengthBytesUTF8(actorId);
});

EM_JS(int, welib_js_actor_id_allowed, (), {
    const runtime = window.parent && window.parent.__poc1PlatformRuntime;
    if (!runtime) return 0;
    return runtime.isActorIdAllowed() ? 1 : 0;
});

EM_JS(int, welib_js_local_storage_allowed, (), {
    const runtime = window.parent && window.parent.__poc1PlatformRuntime;
    if (!runtime) return 0;
    return runtime.isLocalStorageAllowed() ? 1 : 0;
});

EM_JS(float, welib_js_audio_volume, (), {
    const runtime = window.parent && window.parent.__poc1PlatformRuntime;
    if (!runtime) return 1.0;
    return runtime.getAudioVolume();
});

EM_JS(void, welib_js_request_audio_volume, (float volume), {
    const runtime = window.parent && window.parent.__poc1PlatformRuntime;
    if (!runtime) return;
    runtime.setAudioVolume(volume, "game");
});

EM_JS(void, welib_js_request_fullscreen, (), {
    const runtime = window.parent && window.parent.__poc1PlatformRuntime;
    if (!runtime) return;
    runtime.requestFullscreen("game");
});

EM_JS(void, welib_js_request_display_size, (int width, int height), {
    const runtime = window.parent && window.parent.__poc1PlatformRuntime;
    if (!runtime) return;
    runtime.setDisplaySize(width, height, "game");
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
    const runtime = window.parent && window.parent.__poc1PlatformRuntime;
    if (!runtime) return 0;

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

    const result = await runtime.requestPermissions({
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
    return actorBit | (storageBit << 1) | (fetchCount << 2) | (websocketCount << 10) | (deniedCount << 18);
});

EM_ASYNC_JS(int, welib_js_request_consent, (const char *scope, const char *reason), {
    const runtime = window.parent && window.parent.__poc1PlatformRuntime;
    if (!runtime) return 0;

    const scopeText = UTF8ToString(scope);
    const reasonText = UTF8ToString(reason);
    const granted = await runtime.requestConsent(scopeText, reasonText);
    return granted ? 1 : 0;
});

EM_ASYNC_JS(int, welib_js_fetch_text, (const char *url, const char *reason, char *buffer, int buffer_len), {
    const runtime = window.parent && window.parent.__poc1PlatformRuntime;
    if (!runtime) return -1;

    try {
        const rawUrl = UTF8ToString(url);
        const reasonText = UTF8ToString(reason);
        const result = await runtime.fetchText(rawUrl, reasonText);
        stringToUTF8(result.body, buffer, buffer_len);
        return result.status;
    } catch (error) {
        const message = error && error.message ? error.message : String(error);
        stringToUTF8(message, buffer, buffer_len);
        return -1;
    }
});

EM_ASYNC_JS(int, welib_js_storage_set_text, (const char *key, const char *value, const char *reason), {
    const runtime = window.parent && window.parent.__poc1PlatformRuntime;
    if (!runtime) return 0;

    try {
        await runtime.storageSetText(UTF8ToString(key), UTF8ToString(value), UTF8ToString(reason));
        return 1;
    } catch (_error) {
        return 0;
    }
});

EM_ASYNC_JS(int, welib_js_storage_get_text, (const char *key, const char *reason, char *buffer, int buffer_len), {
    const runtime = window.parent && window.parent.__poc1PlatformRuntime;
    if (!runtime) return -1;

    try {
        const value = await runtime.storageGetText(UTF8ToString(key), UTF8ToString(reason));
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
    const runtime = window.parent && window.parent.__poc1PlatformRuntime;
    if (!runtime) return 0;

    try {
        await runtime.storageDelete(UTF8ToString(key), UTF8ToString(reason));
        return 1;
    } catch (_error) {
        return 0;
    }
});

EM_ASYNC_JS(int, welib_js_websocket_connect, (const char *url, const char *reason), {
    const runtime = window.parent && window.parent.__poc1PlatformRuntime;
    if (!runtime) return 0;

    try {
        if (Module.welibSocket) {
            Module.welibSocket.close();
        }

        const rawUrl = UTF8ToString(url);
        const reasonText = UTF8ToString(reason);
        const socket = await runtime.websocketConnect(rawUrl, reasonText);
        Module.welibSocketMessages = [];
        Module.welibSocketState = "connecting";
        Module.welibSocket = socket;

        socket.addEventListener("message", (event) => {
            Module.welibSocketMessages.push(String(event.data));
        });
        socket.addEventListener("open", () => {
            Module.welibSocketState = "open";
        });
        socket.addEventListener("close", () => {
            Module.welibSocketState = "closed";
        });
        socket.addEventListener("error", () => {
            Module.welibSocketState = "error";
        });

        if (socket.readyState === WebSocket.OPEN) {
            Module.welibSocketState = "open";
            return 1;
        }

        await new Promise((resolve, reject) => {
            const onOpen = () => {
                cleanup();
                resolve();
            };
            const onError = () => {
                cleanup();
                reject(new Error("websocket-error"));
            };
            const cleanup = () => {
                socket.removeEventListener("open", onOpen);
                socket.removeEventListener("error", onError);
            };
            socket.addEventListener("open", onOpen);
            socket.addEventListener("error", onError);
        });

        Module.welibSocketState = "open";
        return 1;
    } catch (_error) {
        Module.welibSocketState = "error";
        return 0;
    }
});

EM_JS(int, welib_js_websocket_connected, (), {
    return Module.welibSocketState === "open" ? 1 : 0;
});

EM_JS(int, welib_js_websocket_send_text, (const char *message), {
    if (!Module.welibSocket || Module.welibSocket.readyState !== WebSocket.OPEN) return 0;
    Module.welibSocket.send(UTF8ToString(message));
    return 1;
});

EM_JS(int, welib_js_websocket_poll_message, (char *buffer, int buffer_len), {
    if (!Module.welibSocketMessages || Module.welibSocketMessages.length === 0) return 0;
    const message = Module.welibSocketMessages.shift();
    stringToUTF8(message, buffer, buffer_len);
    return lengthBytesUTF8(message);
});

EM_JS(void, welib_js_websocket_close, (), {
    if (Module.welibSocket) {
        Module.welibSocket.close();
        Module.welibSocket = null;
        Module.welibSocketState = "closed";
    }
});

void welib_console_hello(void)
{
    puts("hello world from welib");
}

void welib_sync_session(void)
{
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
