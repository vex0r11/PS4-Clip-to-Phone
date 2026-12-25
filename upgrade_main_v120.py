with open("PS4-Clip-to-Phone/main.cpp", "r") as f:
    code = f.read()

# 1. Shto include per Pad dhe UserService + variablat globale per Port & PIN
code = code.replace("#include <orbis/Pad.h>", "#include <orbis/Pad.h>\n#include <orbis/UserService.h>\n#include <atomic>\n#include <ctime>")
code = code.replace("#define PORT 8080", """std::atomic<int> g_port(8080);
std::atomic<bool> g_pinEnabled(true);
std::string g_pinCode = "1234";""")

# 2. Shto kontrollin e PIN-it ne handleClient
old_hc = """void handleClient(int client) {
    char buffer[8192] = {0};"""
new_hc = """void handleClient(int client) {
    char buffer[8192] = {0};"""
if old_hc not in code:
    old_hc = "void handleClient(int client) {"

pin_check_code = """void handleClient(int client) {
    char tempPeek[2048] = {0};
    int peekLen = recv(client, tempPeek, sizeof(tempPeek) - 1, MSG_PEEK);
    if (peekLen > 0 && g_pinEnabled.load()) {
        std::string peekReq(tempPeek, peekLen);
        bool hasPin = (peekReq.find("pin=" + g_pinCode) != std::string::npos) ||
                      (peekReq.find("ps4_pin=" + g_pinCode) != std::string::npos);
        if (!hasPin) {
            char drain[2048];
            recv(client, drain, sizeof(drain), 0);
            std::string loginHtml = "<!DOCTYPE html><html><head><meta name='viewport' content='width=device-width,initial-scale=1'><title>PS4 PIN</title>"
                "<style>body{font-family:sans-serif;background:#090d16;color:#fff;display:flex;justify-content:center;align-items:center;height:100vh;margin:0;}"
                ".box{background:#1e293b;padding:28px;border-radius:16px;text-align:center;max-width:320px;width:90%;border:1px solid #334155;}"
                "input{width:100%;padding:14px;font-size:24px;text-align:center;letter-spacing:8px;border-radius:10px;border:1px solid #475569;background:#0f172a;color:#fff;margin:14px 0;box-sizing:border-box;}"
                "button{width:100%;padding:14px;background:#22c55e;color:#052e16;font-weight:bold;font-size:16px;border:none;border-radius:10px;cursor:pointer;}</style></head>"
                "<body><div class='box'><h2>🔒 PS4-Clip-to-Phone</h2><p style='color:#94a3b8;font-size:13px;'>Enter 4-Digit PIN (or press Square on PS4 to disable)</p>"
                "<input id='p' type='tel' maxlength='4' placeholder='••••'>"
                "<button onclick=\\"document.cookie='ps4_pin='+document.getElementById('p').value+';path=/';location.href='/?pin='+document.getElementById('p').value;\\">Unlock</button></div></body></html>";
            std::string res = "HTTP/1.1 200 OK\\r\\nContent-Type: text/html; charset=UTF-8\\r\\nContent-Length: " + std::to_string(loginHtml.size()) + "\\r\\nConnection: close\\r\\n\\r\\n" + loginHtml;
            send(client, res.c_str(), res.size(), 0);
            close(client);
            return;
        }
    }"""

code = code.replace("void handleClient(int client) {", pin_check_code, 1)

# 3. Shto data-size ne kartela qe Sort by Size te punoje saktesisht
code = code.replace(
    "cards += \"<div class='card' data-type='\" + type + \"' data-fn='\" + fn + \"'>\";",
    "cards += \"<div class='card' data-type='\" + type + \"' data-fn='\" + fn + \"' data-idx='\" + idStr + \"' data-size='\" + sizeStr + \"'>\";"
)

# 4. Ndrysho runWebServer qe te perdore porten dinamike (8080 ose 8090) dhe te rinise kur ndryshon porta
old_server_start = """void runWebServer() {
    signal(SIGPIPE, SIG_IGN);
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    struct sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);
    bind(server_fd, (struct sockaddr*)&address, sizeof(address));
    listen(server_fd, 8);

    while (true) {
        int client = accept(server_fd, NULL, NULL);
        if (client < 0) continue;
        std::thread(handleClient, client).detach();
    }
}"""

new_server_start = """void runWebServer() {
    signal(SIGPIPE, SIG_IGN);
    while (true) {
        int activePort = g_port.load();
        int server_fd = socket(AF_INET, SOCK_STREAM, 0);
        int opt = 1;
        setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
        struct timeval tv{1, 0};
        setsockopt(server_fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));

        struct sockaddr_in address{};
        address.sin_family = AF_INET;
        address.sin_addr.s_addr = INADDR_ANY;
        address.sin_port = htons(activePort);
        if (bind(server_fd, (struct sockaddr*)&address, sizeof(address)) < 0) {
            close(server_fd);
            sleep(1);
            continue;
        }
        listen(server_fd, 8);

        while (g_port.load() == activePort) {
            int client = accept(server_fd, NULL, NULL);
            if (client < 0) continue;
            std::thread(handleClient, client).detach();
        }
        close(server_fd);
    }
}"""

assert old_server_start in code, "Server block mismatch"
code = code.replace(old_server_start, new_server_start)

# 5. Perditeso main() me gjenerimin e PIN-it, leximin e butonit Triangle (8080<->8090) dhe Square (PIN ON/OFF)
old_main_end = code[code.find("int main() {"):]
new_main_end = """int main() {
    unlockSandbox();

    sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_VIDEO_OUT);
    sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_PAD);
    sceUserServiceInitialize(nullptr);
    scePadInit();

    int userId = 0;
    sceUserServiceGetInitialUser(&userId);
    int padHandle = scePadOpen(userId, 0, 0, nullptr);

    srand((unsigned int)time(nullptr));
    char pinBuf[8];
    snprintf(pinBuf, sizeof(pinBuf), "%04d", 1000 + (rand() % 9000));
    g_pinCode = std::string(pinBuf);

    std::thread serverThread(runWebServer);
    serverThread.detach();

    std::string baseIp = getPS4IP();
    uint8_t qrcode[qrcodegen_BUFFER_LEN_MAX];
    uint8_t tempBuffer[qrcodegen_BUFFER_LEN_MAX];
    bool qrDirty = true;
    bool ok = false;

    SDL_Init(SDL_INIT_VIDEO);
    SDL_Window* window = SDL_CreateWindow("PS4-Clip-to-Phone v1.20", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 1920, 1080, SDL_WINDOW_FULLSCREEN);
    SDL_Renderer* renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE);

    uint32_t prevButtons = 0;

    while (true) {
        OrbisPadData padData{};
        if (padHandle >= 0 && scePadReadState(padHandle, &padData) == 0) {
            uint32_t pressed = padData.buttons & ~prevButtons;
            if (pressed & 0x00001000) { // TRIANGLE -> Ndrysho porten 8080 <-> 8090
                g_port.store(g_port.load() == 8080 ? 8090 : 8080);
                qrDirty = true;
            }
            if (pressed & 0x00008000) { // SQUARE -> Ndez/Fik PIN-in 4-shifror
                g_pinEnabled.store(!g_pinEnabled.load());
                qrDirty = true;
            }
            prevButtons = padData.buttons;
        }

        if (qrDirty) {
            std::string url = "http://" + baseIp + ":" + std::to_string(g_port.load());
            if (g_pinEnabled.load()) url += "/?pin=" + g_pinCode;
            ok = qrcodegen_encodeText(url.c_str(), tempBuffer, qrcode, qrcodegen_Ecc_LOW,
                                      qrcodegen_VERSION_MIN, qrcodegen_VERSION_MAX, qrcodegen_Mask_AUTO, true);
            qrDirty = false;
        }

        SDL_SetRenderDrawColor(renderer, 9, 13, 22, 255);
        SDL_RenderClear(renderer);

        SDL_Rect box = {410, 180, 1100, 720};
        SDL_SetRenderDrawColor(renderer, 30, 41, 59, 255);
        SDL_RenderFillRect(renderer, &box);

        // Shiriti i siperm: Jeshil per Porten 8080, Blu per Porten 8090
        SDL_Rect status = {410, 180, 1100, 50};
        if (g_port.load() == 8080) SDL_SetRenderDrawColor(renderer, 34, 197, 94, 255);
        else SDL_SetRenderDrawColor(renderer, 14, 165, 233, 255);
        SDL_RenderFillRect(renderer, &status);

        // Treguesi i PIN-it poshte kutise: Ari kur PIN eshte ON, Gri kur eshte OFF
        SDL_Rect pinBar = {410, 882, 1100, 18};
        if (g_pinEnabled.load()) SDL_SetRenderDrawColor(renderer, 250, 204, 21, 255);
        else SDL_SetRenderDrawColor(renderer, 100, 116, 139, 255);
        SDL_RenderFillRect(renderer, &pinBar);

        if (ok) {
            int qrSize = qrcodegen_getSize(qrcode);
            int scale = 14;
            int totalPx = qrSize * scale;
            int quietZone = 28;
            int startX = 960 - (totalPx / 2);
            int startY = 555 - (totalPx / 2);

            SDL_Rect whiteBg = {startX - quietZone, startY - quietZone, totalPx + quietZone * 2, totalPx + quietZone * 2};
            SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
            SDL_RenderFillRect(renderer, &whiteBg);

            SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
            for (int y = 0; y < qrSize; y++) {
                for (int x = 0; x < qrSize; x++) {
                    if (qrcodegen_getModule(qrcode, x, y)) {
                        SDL_Rect mod = {startX + x * scale, startY + y * scale, scale, scale};
                        SDL_RenderFillRect(renderer, &mod);
                    }
                }
            }
        }

        SDL_RenderPresent(renderer);
        SDL_Delay(50);
    }
    return 0;
}
"""

code = code.replace(old_main_end, new_main_end)
with open("PS4-Clip-to-Phone/main.cpp", "w") as f:
    f.write(code)
print("Upgraded main.cpp to v1.20!")
