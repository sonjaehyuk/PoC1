#include "welib.h"

#include <emscripten.h>
#include <stddef.h>
#include <stdio.h>

static bool logged_in = false;
static char actor_id[64] = "anonymous";
static bool actor_id_allowed = false;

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

EM_ASYNC_JS(int, welib_js_request_permissions, (
    const char *title,
    const char *reason,
    int request_actor_id,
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
        fetchOrigins: readOriginPermissions(fetch_origins, fetch_origin_count),
        websocketOrigins: readOriginPermissions(websocket_origins, websocket_origin_count)
    });

    const actorBit = result.actorIdGranted ? 1 : 0;
    const fetchCount = Math.min(result.fetchGrantedCount || 0, 255);
    const websocketCount = Math.min(result.websocketGrantedCount || 0, 255);
    const deniedCount = Math.min(result.deniedCount || 0, 255);
    return actorBit | (fetchCount << 1) | (websocketCount << 9) | (deniedCount << 17);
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

bool welib_request_permissions(const WelibPermissionRequest *request, WelibPermissionGrant *grant)
{
    if (grant != NULL)
    {
        grant->actor_id_granted = false;
        grant->fetch_origin_granted_count = 0;
        grant->websocket_origin_granted_count = 0;
        grant->denied_count = 0;
    }
    if (request == NULL) return false;

    int packed = welib_js_request_permissions(
        request->title,
        request->reason,
        request->request_actor_id ? 1 : 0,
        request->fetch_origins,
        request->fetch_origin_count,
        request->websocket_origins,
        request->websocket_origin_count
    );

    WelibPermissionGrant parsed = {
        .actor_id_granted = (packed & 1) != 0,
        .fetch_origin_granted_count = (packed >> 1) & 0xff,
        .websocket_origin_granted_count = (packed >> 9) & 0xff,
        .denied_count = (packed >> 17) & 0xff,
    };

    actor_id_allowed = welib_js_actor_id_allowed() != 0;
    welib_js_copy_current_actor_id(actor_id, (int)sizeof(actor_id));

    if (grant != NULL) *grant = parsed;
    return parsed.actor_id_granted ||
        parsed.fetch_origin_granted_count > 0 ||
        parsed.websocket_origin_granted_count > 0;
}

bool welib_request_consent(const char *scope, const char *reason)
{
    return welib_js_request_consent(scope, reason) != 0;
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
