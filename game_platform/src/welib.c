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
