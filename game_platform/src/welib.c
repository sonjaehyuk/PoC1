#include "welib.h"

#include <emscripten.h>
#include <stddef.h>
#include <stdio.h>

static bool logged_in = false;
static char actor_id[64] = "anonymous";

EM_JS(int, welib_js_is_logged_in, (), {
    const runtime = window.parent && window.parent.__poc1PlatformRuntime;
    if (!runtime) return 0;
    return runtime.session.loggedIn ? 1 : 0;
});

EM_JS(int, welib_js_copy_current_actor_id, (char *buffer, int buffer_len), {
    const runtime = window.parent && window.parent.__poc1PlatformRuntime;
    const actorId = runtime ? runtime.session.currentActorId : "anonymous";
    stringToUTF8(actorId, buffer, buffer_len);
    return lengthBytesUTF8(actorId);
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
