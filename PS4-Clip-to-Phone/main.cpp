 extern "C" {
#include "libjbc/jailbreak.h"
#include "qrcodegen.h"
int sceAppInstUtilInitialize(void);
int sceAppInstUtilAppInstallPkg(const char* filePath, void* reserved);
}

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <ifaddrs.h>
#include <netdb.h>
#include <signal.h>
#include <thread>
#include <mutex>
#include <string>
#include <vector>
#include <algorithm>
#include <sstream>
#include <orbis/libkernel.h>
#include <orbis/Sysmodule.h>
#include <orbis/NetCtl.h>
#include <SDL2/SDL.h>
#include "web_ui.h"

#define PORT 8080
std::stringstream debugLogStream;
std::vector<std::string> g_mediaList;
std::mutex g_mediaMutex;

void unlockSandbox() {
    struct jbc_cred cred;
    jbc_get_cred(&cred);
    jbc_jailbreak_cred(&cred);
    cred.cdir = cred.rdir;
    cred.jdir = cred.rdir;
    jbc_set_cred(&cred);
}

std::string getPS4IP() {
    sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_NETCTL);
    sceNetCtlInit();
    OrbisNetCtlInfo info;
    if (sceNetCtlGetInfo(ORBIS_NET_CTL_INFO_IP_ADDRESS, &info) == 0) {
        if (strlen(info.ip_address) > 0 && strcmp(info.ip_address, "0.0.0.0") != 0) {
            return std::string(info.ip_address);
        }
    }
    struct ifaddrs *ifaddr, *ifa;
    char host[NI_MAXHOST];
    if (getifaddrs(&ifaddr) != -1) {
        for (ifa = ifaddr; ifa != NULL; ifa = ifa->ifa_next) {
            if (ifa->ifa_addr && ifa->ifa_addr->sa_family == AF_INET) {
                int s = getnameinfo(ifa->ifa_addr, sizeof(struct sockaddr_in), host, NI_MAXHOST, NULL, 0, NI_NUMERICHOST);
                if (s == 0 && strcmp(host, "127.0.0.1") != 0 && strncmp(host, "169.254", 7) != 0) {
                    freeifaddrs(ifaddr);
                    return std::string(host);
                }
            }
        }
        freeifaddrs(ifaddr);
    }
    return "192.168.1.150";
}

bool isVideoFile(std::string name) {
    std::transform(name.begin(), name.end(), name.begin(), ::tolower);
    return (name.find(".mp4") != std::string::npos);
}

bool isPhotoFile(std::string name) {
    std::transform(name.begin(), name.end(), name.begin(), ::tolower);
    return (name.find(".jpg") != std::string::npos ||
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
        } else if (isVideoFile(name) || isPhotoFile(name)) {
            files.push_back(fullPath);
        }
    }
    closedir(dir);
}

std::string getFileSizeMB(const std::string& path) {
    struct stat st;
    if (stat(path.c_str(), &st) == 0) {
        double mb = st.st_size / (1024.0 * 1024.0);
        char buf[32];
        snprintf(buf, sizeof(buf), "%.1f MB", mb);
        return std::string(buf);
    }
    return "";
}

void sendMediaById(int client, int id, bool download, const std::string& req) {
    std::string path;
    {
        std::lock_guard<std::mutex> lock(g_mediaMutex);
        if (id < 0 || id >= (int)g_mediaList.size()) return;
        path = g_mediaList[id];
    }

    std::string fname = path.substr(path.find_last_of('/') + 1);
    FILE* f = fopen(path.c_str(), "rb");
    if (!f) return;
    fseek(f, 0, SEEK_END);
    long totalSize = ftell(f);
    fseek(f, 0, SEEK_SET);

    long rangeStart = 0;
    long rangeEnd = totalSize - 1;
    bool isPartial = false;

    size_t rPos = req.find("Range: bytes=");
    if (rPos != std::string::npos && !download) {
        isPartial = true;
        const char* rStr = req.c_str() + rPos + 13;
        rangeStart = atol(rStr);
        const char* dash = strchr(rStr, '-');
        if (dash && *(dash + 1) >= '0' && *(dash + 1) <= '9') {
            rangeEnd = atol(dash + 1);
        }
        if (rangeEnd >= totalSize) rangeEnd = totalSize - 1;
    }

    long contentLen = (rangeEnd - rangeStart) + 1;
    fseek(f, rangeStart, SEEK_SET);

    std::string mime = isVideoFile(fname) ? "video/mp4" : "image/jpeg";
    std::string hdr;
    if (isPartial) {
        hdr = "HTTP/1.1 206 Partial Content\r\nContent-Type: " + mime +
              "\r\nAccept-Ranges: bytes\r\nContent-Range: bytes " + std::to_string(rangeStart) + "-" + std::to_string(rangeEnd) + "/" + std::to_string(totalSize) +
              "\r\nContent-Length: " + std::to_string(contentLen) + "\r\nConnection: close\r\n\r\n";
    } else if (download) {
        hdr = "HTTP/1.1 200 OK\r\nContent-Type: application/octet-stream\r\nContent-Disposition: attachment; filename=\"" + fname +
              "\"\r\nContent-Length: " + std::to_string(totalSize) + "\r\nConnection: close\r\n\r\n";
    } else {
        hdr = "HTTP/1.1 200 OK\r\nContent-Type: " + mime +
              "\r\nAccept-Ranges: bytes\r\nContent-Length: " + std::to_string(totalSize) + "\r\nConnection: close\r\n\r\n";
    }
    send(client, hdr.c_str(), hdr.size(), 0);

    char buf[32768];
    long remaining = contentLen;
    while (remaining > 0) {
        size_t toRead = (remaining < (long)sizeof(buf)) ? remaining : sizeof(buf);
        size_t n = fread(buf, 1, toRead, f);
        if (n <= 0) break;
        if (send(client, buf, n, 0) <= 0) break;
        remaining -= n;
    }
    fclose(f);
}

void handleAutoUpdate(int client, const char* initialBuf, int initialLen) {
    std::string req(initialBuf, initialLen);
    size_t hdrEnd = req.find("\r\n\r\n");
    long contentLen = 0;
    size_t clPos = req.find("Content-Length:");
    if (clPos != std::string::npos) contentLen = atol(req.c_str() + clPos + 15);

    FILE* pkgFile = fopen("/data/ps4_clip_update.pkg", "wb");
    long received = 0;
    if (hdrEnd != std::string::npos) {
        int bodyStart = hdrEnd + 4;
        int firstChunk = initialLen - bodyStart;
        if (firstChunk > 0 && pkgFile) {
            fwrite(initialBuf + bodyStart, 1, firstChunk, pkgFile);
            received += firstChunk;
        }
    }

    char buf[16384];
    while (received < contentLen) {
        int n = read(client, buf, sizeof(buf));
        if (n <= 0) break;
        if (pkgFile) fwrite(buf, 1, n, pkgFile);
        received += n;
    }
    if (pkgFile) fclose(pkgFile);

    sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_APP_INST_UTIL);
    sceAppInstUtilInitialize();
    int res = sceAppInstUtilAppInstallPkg("/data/ps4_clip_update.pkg", nullptr);

    std::string msg = (res == 0) ? "Update Installed! Restart app." : "Downloaded to /data/ps4_clip_update.pkg";
    std::string httpRes = "HTTP/1.1 200 OK\r\nContent-Type: text/plain\r\nContent-Length: " + std::to_string(msg.size()) + "\r\n\r\n" + msg;
    send(client, httpRes.c_str(), httpRes.size(), 0);
}


std::string urlDecodeSimple(const std::string& src) {
    std::string ret;
    for (size_t i = 0; i < src.length(); i++) {
        if (src[i] == '%' && i + 2 < src.length()) {
            int ii = 0;
            sscanf(src.substr(i + 1, 2).c_str(), "%x", &ii);
            ret += static_cast<char>(ii);
            i += 2;
        } else if (src[i] == '+') {
            ret += ' ';
        } else {
            ret += src[i];
        }
    }
    return ret;
}

void handleDeleteById(int client, int id) {
    std::string target;
    {
        std::lock_guard<std::mutex> lock(g_mediaMutex);
        if (id >= 0 && id < (int)g_mediaList.size()) target = g_mediaList[id];
    }
    std::string msg = "File not found";
    if (!target.empty() && unlink(target.c_str()) == 0) {
        msg = "Deleted successfully!";
    }
    std::string res = "HTTP/1.1 200 OK\r\nContent-Length: " + std::to_string(msg.size()) + "\r\nConnection: close\r\n\r\n" + msg;
    send(client, res.c_str(), res.size(), 0);
}

void handleRenameById(int client, int id, const std::string& rawName) {
    std::string target;
    {
        std::lock_guard<std::mutex> lock(g_mediaMutex);
        if (id >= 0 && id < (int)g_mediaList.size()) target = g_mediaList[id];
    }
    std::string msg = "Rename failed";
    std::string clean = urlDecodeSimple(rawName);
    for (char& c : clean) {
        if (c == '/' || c == '\\' || c == ':' || c == '*' || c == '?' || c == '"' || c == '<' || c == '>' || c == '|') c = '_';
    }
    if (!target.empty() && !clean.empty()) {
        size_t slash = target.find_last_of('/');
        size_t dot = target.find_last_of('.');
        std::string dir = (slash != std::string::npos) ? target.substr(0, slash + 1) : "";
        std::string ext = (dot != std::string::npos && dot > slash) ? target.substr(dot) : "";
        if (clean.size() >= ext.size() && clean.substr(clean.size() - ext.size()) == ext) ext = "";
        std::string newPath = dir + clean + ext;
        if (rename(target.c_str(), newPath.c_str()) == 0) {
            msg = "Renamed to " + clean + ext;
        }
    }
    std::string res = "HTTP/1.1 200 OK\r\nContent-Length: " + std::to_string(msg.size()) + "\r\nConnection: close\r\n\r\n" + msg;
    send(client, res.c_str(), res.size(), 0);
}

void handleClient(int client) {
    char buffer[4096] = {0};
    int nRead = read(client, buffer, sizeof(buffer) - 1);
    if (nRead <= 0) { close(client); return; }
    std::string req(buffer, nRead);

    if (req.find("POST /auto_update") != std::string::npos) {
        handleAutoUpdate(client, buffer, nRead);
    } else if (req.find("GET /download?id=") != std::string::npos) {
        int id = atoi(req.c_str() + req.find("id=") + 3);
        sendMediaById(client, id, true, req);
    } else if (req.find("GET /stream?id=") != std::string::npos) {
        int id = atoi(req.c_str() + req.find("id=") + 3);
        sendMediaById(client, id, false, req);
    } else if (req.find("GET /delete?id=") != std::string::npos) {
        int id = atoi(req.c_str() + req.find("id=") + 3);
        handleDeleteById(client, id);
    } else if (req.find("GET /rename?id=") != std::string::npos) {
        int id = atoi(req.c_str() + req.find("id=") + 3);
        size_t nPos = req.find("&name=");
        std::string newName = "";
        if (nPos != std::string::npos) {
            size_t spPos = req.find(" ", nPos);
            newName = req.substr(nPos + 6, spPos - (nPos + 6));
        }
        handleRenameById(client, id, newName);
    } else {
        std::vector<std::string> media;
        scanDir("/user/av_contents/photo", media);
        scanDir("/user/av_contents/video", media);
        if (media.empty()) scanDir("/user/av_contents", media);
        scanDir("/mnt/usb0", media);

        {
            std::lock_guard<std::mutex> lock(g_mediaMutex);
            g_mediaList = media;
        }

        std::string cards;
        for (int i = 0; i < (int)media.size(); i++) {
            const auto& p = media[i];
            std::string fn = p.substr(p.find_last_of('/') + 1);
            bool isVid = isVideoFile(fn);
            std::string type = isVid ? "video" : "photo";
            std::string sizeStr = getFileSizeMB(p);
            std::string idStr = std::to_string(i);

            cards += "<div class='card' data-type='" + type + "' data-fn='" + fn + "'>";
            cards += "<div class='top-row'><div class='info'><div class='name'><span class='star-btn' onclick=\"toggleFav('" + fn + "',this)\">☆</span> " + fn + "</div><div class='meta'>" + (isVid ? "🎬 VIDEO • " : "📸 PHOTO • ") + sizeStr + "</div></div>";
            cards += "<div class='actions'><button class='btn btn-prev' onclick=\"togglePreview(" + idStr + "," + (isVid ? "true" : "false") + ")\">Preview</button>";
            cards += "<a class='btn' href='/download?id=" + idStr + "'>Download</a>";
            cards += "<button class='btn btn-ren' onclick=\"renameItem(" + idStr + ",'" + fn + "')\">Rename</button>";
            cards += "<button class='btn btn-del' onclick=\"deleteItem(" + idStr + ",'" + fn + "')\">Delete</button></div></div>";
            cards += "<div class='preview-box' id='prev-" + idStr + "'></div></div>";
        }
        if (media.empty()) {
            cards = "<div class='card'><div class='name'>No clips or screenshots found.</div></div>";
        }

        std::string page(HTML_INDEX);
        size_t cPos = page.find("{{COUNT}}");
        if (cPos != std::string::npos) page.replace(cPos, 9, std::to_string(media.size()));
        size_t pos = page.find("{{FILE_LIST}}");
        if (pos != std::string::npos) page.replace(pos, 13, cards);

        std::string res = "HTTP/1.1 200 OK\r\nContent-Type: text/html; charset=UTF-8\r\nContent-Length: " + std::to_string(page.size()) + "\r\nConnection: close\r\n\r\n" + page;
        send(client, res.c_str(), res.size(), 0);
    }
    close(client);
}

void runWebServer() {
    signal(SIGPIPE, SIG_IGN);
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
     int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    struct sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);
    bind(server_fd, (struct sockaddr*)&address, sizeof(address));
    listen(server_fd, 16);

    while (true) {
        int client = accept(server_fd, NULL, NULL);
        if (client < 0) continue;
        std::thread(handleClient, client).detach();
    }
}

int main() {
    unlockSandbox();

    sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_VIDEO_OUT);
    sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_PAD);

    std::thread serverThread(runWebServer);
    serverThread.detach();

    std::string url = "http://" + getPS4IP() + ":8080";
    uint8_t qrcode[qrcodegen_BUFFER_LEN_MAX];
    uint8_t tempBuffer[qrcodegen_BUFFER_LEN_MAX];
    bool ok = qrcodegen_encodeText(url.c_str(), tempBuffer, qrcode, qrcodegen_Ecc_LOW,
                                   qrcodegen_VERSION_MIN, qrcodegen_VERSION_MAX, qrcodegen_Mask_AUTO, true);

    SDL_Init(SDL_INIT_VIDEO);
    SDL_Window* window = SDL_CreateWindow("PS4-Clip-to-Phone", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 1920, 1080, SDL_WINDOW_FULLSCREEN);
    SDL_Renderer* renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE);

    while (true) {
        SDL_SetRenderDrawColor(renderer, 9, 13, 22, 255);
        SDL_RenderClear(renderer);

        SDL_Rect box = {410, 180, 1100, 720};
        SDL_SetRenderDrawColor(renderer, 30, 41, 59, 255);
        SDL_RenderFillRect(renderer, &box);

        SDL_Rect status = {410, 180, 1100, 50};
        SDL_SetRenderDrawColor(renderer, 34, 197, 94, 255);
        SDL_RenderFillRect(renderer, &status);

        if (ok) {
            int qrSize = qrcodegen_getSize(qrcode);
            int scale = 14;
            int totalPx = qrSize * scale;
            int quietZone = 28;
            int startX = 960 - (totalPx / 2);
            int startY = 560 - (totalPx / 2);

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

