// Discord Rich Presence untuk GTA SA (ASI, 32-bit)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdio>
#include <ctime>
#include <string>

static HANDLE g_pipe = INVALID_HANDLE_VALUE;

// ===== PENGATURAN =====
static const char* APP_ID       = "1587674093388566703";
static const char* DETAILS      = "Want Join Malatesta?";
static const char* STATE        = "Join Discord Malatesta";
static const char* LARGE_IMAGE  = "malatesta_logo";
static const char* LARGE_TEXT   = "MALATESTA";
static const char* BUTTON_LABEL = "Join Discord";
static const char* BUTTON_URL   = "https://discord.gg/vXzxAVn3Gh";

static std::string q(const std::string& s) {   // string JSON
    std::string o = "\"";
    for (char c : s) {
        if (c == '"' || c == '\\') o += '\\';
        if ((unsigned char)c >= 32) o += c;
    }
    return o + "\"";
}

static void closePipe() {
    if (g_pipe != INVALID_HANDLE_VALUE) CloseHandle(g_pipe);
    g_pipe = INVALID_HANDLE_VALUE;
}

static bool sendFrame(int op, const std::string& json) {
    int head[2] = { op, (int)json.size() };
    std::string data((const char*)head, sizeof(head));
    data += json;
    DWORD n = 0;
    return WriteFile(g_pipe, data.data(), (DWORD)data.size(), &n, NULL) && n == data.size();
}

static void drain() {   // buang balasan Discord
    char buf[512];
    DWORD avail = 0, n = 0;
    while (PeekNamedPipe(g_pipe, NULL, 0, NULL, &avail, NULL) && avail > 0)
        if (!ReadFile(g_pipe, buf, sizeof(buf), &n, NULL) || n == 0) break;
}

static bool connectDiscord(const std::string& appId) {
    for (int i = 0; i < 10; ++i) {
        char name[64];
        sprintf_s(name, "\\\\.\\pipe\\discord-ipc-%d", i);
        g_pipe = CreateFileA(name, GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL);
        if (g_pipe != INVALID_HANDLE_VALUE)
            return sendFrame(0, "{\"v\":1,\"client_id\":" + q(appId) + "}");
    }
    return false;
}

static std::string activity(long long start) {
    std::string a = "{\"details\":" + q(DETAILS) +
        ",\"state\":" + q(STATE) +
        ",\"timestamps\":{\"start\":" + std::to_string(start) + "}" +
        ",\"assets\":{\"large_image\":" + q(LARGE_IMAGE) +
        ",\"large_text\":" + q(LARGE_TEXT) + "}";
    std::string url = BUTTON_URL;
    if (!url.empty())
        a += ",\"buttons\":[{\"label\":" + q(BUTTON_LABEL) +
             ",\"url\":" + q(url) + "}]";
    return a + "}";
}

static DWORD WINAPI worker(LPVOID) {
    long long start = (long long)time(NULL);
    unsigned nonce = 0;
    for (;;) {
        std::string appId = APP_ID;
        if ((g_pipe != INVALID_HANDLE_VALUE || connectDiscord(appId))) {
            Sleep(1000);
            drain();
            std::string msg = "{\"cmd\":\"SET_ACTIVITY\",\"args\":{\"pid\":" +
                std::to_string(GetCurrentProcessId()) + ",\"activity\":" + activity(start) +
                "},\"nonce\":\"" + std::to_string(++nonce) + "\"}";
            if (!sendFrame(1, msg)) closePipe();
        }
        Sleep(15000);
    }
}

BOOL APIENTRY DllMain(HMODULE mod, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(mod);
        HANDLE t = CreateThread(NULL, 0, worker, NULL, 0, NULL);
        if (t) CloseHandle(t);
    }
    return TRUE;
}
