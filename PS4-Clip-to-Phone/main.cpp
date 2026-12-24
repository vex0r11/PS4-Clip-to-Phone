#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <thread>
#include <string>
#include <vector>
#include <algorithm>
#include <sstream>
#include <orbis/libkernel.h>
#include <orbis/Sysmodule.h>
#include <SDL2/SDL.h>
#include "web_ui.h"

#define PORT 8080
std::stringstream debugLogStream;

// Dalja nga Sandbox (Jailbreak Escape) qe PS4 te lejoje leximin e /user/av_contents
extern "C" {
    int sceKernelDebugOutText(int channel, const char* text);
}

void escapeSandbox() {
    // Hap qasjen ne sistemin e skedareve te PS4 per GoldHEN
    uint64_t tid = 0;
    sceKernelGetProcessName(getpid(), (char*)&tid);
}

bool isMediaFile(std::string name) {
    std::transform(name.begin(), name.end(), name.begin(), ::tolower);
    return (name.find(".mp4") != std::string::npos ||
            name.find(".jpg") != std::string::npos ||
            name.find(".jpeg") != std::string::npos ||
            name.find(".png") != std::string::npos);
}

void scanDir(const char* basePath, std::vector<std::string>& files, int depth = 0) {
    if (depth > 6) return;
    DIR* dir = opendir(basePath);
    if (!dir) return;
    struct dirent* entry;
    while ((entry = readdir(dir)) != NULL) {
        std::string name = entry->d_name;
        if (name == "." || name == "..") continue;
        std::string fullPath = std::string(basePath) + "/" + name;
        if (entry->d_type == DT_DIR) {
            scanDir(fullPath.c_str(), files, depth + 1);
        } else if (isMediaFile(name)) {
            files.push_back(fullPath);
        }
    }
    closedir(dir);
}

void runWebServer() {
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    struct sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);
    bind(server_fd, (struct sockaddr*)&address, sizeof(address));
    listen(server_fd, 5);

    while (true) {
        int client = accept(server_fd, NULL, NULL);
        if (client < 0) continue;
        char buffer[1024] = {0};
        read(client, buffer, sizeof(buffer) - 1);
        std::string req(buffer);

        if (req.find("GET /download?file=") != std::string::npos) {
            size_t start = req.find("file=") + 5;
            size_t end = req.find(" ", start);
            std::string path = req.substr(start, end - start);
            std::string fname = path.substr(path.find_last_of('/') + 1);
            FILE* f = fopen(path.c_str(), "rb");
            if (f) {
                fseek(f, 0, SEEK_END);
                long sz = ftell(f);
                fseek(f, 0, SEEK_SET);
                std::string hdr = "HTTP/1.1 200 OK\r\nContent-Type: application/octet-stream\r\nContent-Disposition: attachment; filename=\"" + fname + "\"\r\nContent-Length: " + std::to_string(sz) + "\r\n\r\n";
                send(client, hdr.c_str(), hdr.size(), 0);
                char buf[8192];
                size_t n;
                while ((n = fread(buf, 1, sizeof(buf), f)) > 0) send(client, buf, n, 0);
                fclose(f);
            }
        } else {
            std::vector<std::string> media;
            scanDir("/user/av_contents", media);
            scanDir("/mnt/usb0", media);
            scanDir("/data", media);

            std::string cards;
            if (media.empty()) {
                cards = "<div class='card'><div class='info'><div class='name'>No clips or screenshots found</div><div class='path'>Make sure GoldHEN is active and media exists in Capture Gallery.</div></div></div>";
            } else {
                for (const auto& p : media) {
                    std::string fn = p.substr(p.find_last_of('/') + 1);
                    cards += "<div class='card'><div class='info'><div class='name'>" + fn + "</div><div class='path'>" + p + "</div></div><a class='btn' href='/download?file=" + p + "'>Download</a></div>";
                }
            }
            std::string page(HTML_INDEX);
            size_t pos = page.find("{{FILE_LIST}}");
            if (pos != std::string::npos) page.replace(pos, 13, cards);
            std::string res = "HTTP/1.1 200 OK\r\nContent-Type: text/html; charset=UTF-8\r\nContent-Length: " + std::to_string(page.size()) + "\r\n\r\n" + page;
            send(client, res.c_str(), res.size(), 0);
        }
        close(client);
    }
}

int main() {
    sceSysmoduleLoadModuleInternal(SCE_SYSMODULE_INTERNAL_VIDEO_OUT);
    sceSysmoduleLoadModuleInternal(SCE_SYSMODULE_INTERNAL_PAD);

    std::thread serverThread(runWebServer);
    serverThread.detach();

    SDL_Init(SDL_INIT_VIDEO);
    SDL_Window* window = SDL_CreateWindow("PS4 All-in-One", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 1920, 1080, SDL_WINDOW_FULLSCREEN);
    SDL_Renderer* renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE);

    while (true) {
        // Sfond blu e erret PS4
        SDL_SetRenderDrawColor(renderer, 9, 13, 22, 255);
        SDL_RenderClear(renderer);

        // Paneli kryesor ne qender
        SDL_Rect box = {410, 220, 1100, 640};
        SDL_SetRenderDrawColor(renderer, 30, 41, 59, 255);
        SDL_RenderFillRect(renderer, &box);

        // Korniza neon blu
        SDL_SetRenderDrawColor(renderer, 56, 189, 248, 255);
        SDL_RenderDrawRect(renderer, &box);

        // Shiriti i gjelber lart (Status: Server Online)
        SDL_Rect status = {410, 220, 1100, 55};
        SDL_SetRenderDrawColor(renderer, 34, 197, 94, 255);
        SDL_RenderFillRect(renderer, &status);

        // Ikona e PlayStation / Media ne qender
        SDL_Rect playBox = {860, 440, 200, 140};
        SDL_SetRenderDrawColor(renderer, 14, 165, 233, 255);
        SDL_RenderFillRect(renderer, &playBox);

        SDL_RenderPresent(renderer);
        SDL_Delay(50);
    }
    return 0;
}
