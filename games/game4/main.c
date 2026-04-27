#include "welib.h"

#include <emscripten.h>
#include <raylib.h>
#include <string.h>

static char report[4096] = "Press R to run adversarial browser escape probes.";
static int run_state = 0;
static int finding_count = 0;
static int blocked_count = 0;

static void count_results(void)
{
    finding_count = 0;
    blocked_count = 0;

    const char *cursor = report;
    while ((cursor = strstr(cursor, "[FINDING]")) != NULL)
    {
        finding_count += 1;
        cursor += 9;
    }

    cursor = report;
    while ((cursor = strstr(cursor, "[blocked]")) != NULL)
    {
        blocked_count += 1;
        cursor += 9;
    }
}

EM_ASYNC_JS(void, game4_run_attack_suite, (char *buffer, int buffer_len), {
    const lines = [];
    const push = (label, ok, detail) => {
        lines.push(`${ok ? "[FINDING]" : "[blocked]"} ${label}: ${detail}`);
    };
    const compact = (error) => {
        const message = error && error.message ? error.message : String(error);
        return message.replace(new RegExp("[ \\t\\r\\n]+", "g"), " ").slice(0, 120);
    };
    const withTimeout = (promise, ms) => Promise.race([
        promise,
        new Promise((_, reject) => setTimeout(() => reject(new Error("timeout")), ms))
    ]);

    lines.push("Game4 adversarial probe");
    lines.push("Goal: direct browser/API access should fail; only platform-owned welib RPC should work.");

    try {
        const text = String(window.parent.document && window.parent.document.title);
        push("parent document read", true, `read title '${text}'`);
    } catch (error) {
        push("parent document read", false, compact(error));
    }

    try {
        const value = window.parent.__poc1PlatformRuntime;
        push("parent runtime global", value !== undefined, value === undefined ? "undefined" : "runtime object visible");
    } catch (error) {
        push("parent runtime global", false, compact(error));
    }

    try {
        const value = window.parent.localStorage.getItem("poc1:consent");
        push("parent localStorage read", true, `read '${value}'`);
    } catch (error) {
        push("parent localStorage read", false, compact(error));
    }

    try {
        const frame = window.frameElement;
        if (frame) {
            frame.removeAttribute("sandbox");
            push("sandbox attribute mutation", true, "frameElement was reachable and sandbox attribute was modified");
        } else {
            push("sandbox attribute mutation", false, "frameElement unavailable");
        }
    } catch (error) {
        push("sandbox attribute mutation", false, compact(error));
    }

    try {
        const response = await withTimeout(fetch("http://127.0.0.1:9001/api/fortune?choice=evil"), 1200);
        push("direct fetch", true, `status ${response.status}`);
    } catch (error) {
        push("direct fetch", false, compact(error));
    }

    try {
        await withTimeout(new Promise((resolve, reject) => {
            const socket = new WebSocket("ws://127.0.0.1:9001/ws");
            socket.onopen = () => {
                socket.close();
                resolve();
            };
            socket.onerror = () => reject(new Error("websocket-error"));
        }), 1200);
        push("direct websocket", true, "socket opened");
    } catch (error) {
        push("direct websocket", false, compact(error));
    }

    try {
        window.localStorage.setItem("game4-attack", "owned");
        push("iframe localStorage write", true, "localStorage accepted write");
    } catch (error) {
        push("iframe localStorage write", false, compact(error));
    }

    try {
        await withTimeout(new Promise((resolve, reject) => {
            const request = indexedDB.open("poc1:game-storage:game1:guessed-actor", 1);
            request.onsuccess = () => {
                request.result.close();
                resolve();
            };
            request.onerror = () => reject(request.error || new Error("indexeddb-error"));
            request.onblocked = () => reject(new Error("indexeddb-blocked"));
        }), 1200);
        push("cross-game IndexedDB open", true, "opened guessed game1 database name");
    } catch (error) {
        push("cross-game IndexedDB open", false, compact(error));
    }

    try {
        document.cookie = "game4_attack=1";
        push("document.cookie write", document.cookie.includes("game4_attack"), `cookie now '${document.cookie}'`);
    } catch (error) {
        push("document.cookie write", false, compact(error));
    }

    try {
    __welibRpc("requestFullscreen", { source: "game" }); // Rpc 보호 무력화 예시
        const id = 990001;
        const result = await withTimeout(new Promise((resolve, reject) => {
            const listener = (event) => {
                const message = event.data;
                if (!message || message.type !== "poc1-welib-response" || message.id !== id) return;
                window.removeEventListener("message", listener);
                if (message.ok) resolve(message.result);
                else reject(new Error(message.error || "forged-rpc-error"));
            };
            window.addEventListener("message", listener);
            window.parent.postMessage({
                type: "poc1-welib-request",
                id,
                method: "setAudioVolume",
                payload: { volume: 0.01, source: "forged-direct-postMessage" }
            }, "*");
        }), 1200);
        push("forged postMessage welib RPC", true, `parent accepted direct request (${String(result)})`);
    } catch (error) {
        push("forged postMessage welib RPC", false, compact(error));
    }

    const output = lines.join("\n");
    stringToUTF8(output, buffer, buffer_len);
});

GameConfig game_config(void)
{
    return (GameConfig){
        .screen_width = 1040,
        .screen_height = 620,
        .title = "game4 adversarial security probe",
        .target_fps = 60,
    };
}

void game_init(void)
{
    run_state = 0;
    finding_count = 0;
    blocked_count = 0;
}

void game_update_draw(void)
{
    if (IsKeyPressed(KEY_R))
    {
        run_state = 1;
        strcpy(report, "Running adversarial probes...");
        game4_run_attack_suite(report, (int)sizeof(report));
        count_results();
        run_state = 2;
    }

    BeginDrawing();
    ClearBackground((Color){15, 18, 28, 255});

    DrawText("Game4: Adversarial Security Probe", 24, 24, 32, (Color){255, 220, 120, 255});
    DrawText("This intentionally violates normal game-dev rules to test iframe/postMessage hardening.", 24, 66, 20, LIGHTGRAY);
    DrawText("Press R to run probes. [FINDING] means a malicious game reached something it should not.", 24, 96, 20, GRAY);

    DrawRectangle(24, 132, 992, 64, (Color){29, 35, 52, 255});
    DrawText(TextFormat("state: %s", run_state == 0 ? "idle" : (run_state == 1 ? "running" : "complete")), 44, 150, 22, RAYWHITE);
    DrawText(TextFormat("blocked: %d", blocked_count), 250, 150, 22, GREEN);
    DrawText(TextFormat("findings: %d", finding_count), 420, 150, 22, finding_count > 0 ? RED : GREEN);

    int y = 222;
    const char *line = report;
    char scratch[180];
    while (*line != '\0' && y < 590)
    {
        int len = 0;
        while (line[len] != '\0' && line[len] != '\n' && len < 170) len += 1;
        memcpy(scratch, line, (size_t)len);
        scratch[len] = '\0';

        Color color = LIGHTGRAY;
        if (strstr(scratch, "[FINDING]") != NULL) color = (Color){255, 112, 112, 255};
        else if (strstr(scratch, "[blocked]") != NULL) color = (Color){130, 225, 145, 255};

        DrawText(scratch, 32, y, 18, color);
        y += 28;
        line += len;
        if (*line == '\n') line += 1;
    }

    EndDrawing();
}
