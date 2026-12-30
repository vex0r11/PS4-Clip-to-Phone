#include <orbis/Pad.h>
#include <orbis/UserService.h>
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

std::atomic<int> g_port(8080);
std::atomic<bool> g_pinEnabled(false);
std::string g_pinCode = "1234";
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
    return "192.168.2.00";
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


void handlePhotoUpload(int client, const char* initBuf, int initLen) {
    std::string hdr(initBuf, initLen);
    size_t hdrEnd = hdr.find("\r\n\r\n");
    int extraHdrLen = 0;
    char extraBuf[4096];
    while (hdrEnd == std::string::npos && extraHdrLen < 4000) {
        int r = recv(client, extraBuf + extraHdrLen, 4000 - extraHdrLen, 0);
        if (r <= 0) break;
        extraHdrLen += r;
        hdr.append(extraBuf + extraHdrLen - r, r);
        hdrEnd = hdr.find("\r\n\r\n");
    }
    if (hdrEnd == std::string::npos) return;

    size_t clPos = hdr.find("Content-Length:");
    if (clPos == std::string::npos) clPos = hdr.find("content-length:");
    long totalLen = (clPos != std::string::npos) ? atol(hdr.c_str() + clPos + 15) : 0;

    std::string fn = "PS4_Wall_" + std::to_string(time(nullptr)) + ".jpg";
    size_t fnPos = hdr.find("X-Filename:");
    if (fnPos == std::string::npos) fnPos = hdr.find("x-filename:");
    if (fnPos != std::string::npos) {
        size_t eol = hdr.find("\r\n", fnPos);
        std::string rawFn = hdr.substr(fnPos + 11, eol - (fnPos + 11));
        while (!rawFn.empty() && rawFn[0] == ' ') rawFn.erase(0, 1);
        for (char& c : rawFn) if (c == '/' || c == '\\' || c == ':' || c == '*' || c == '?' || c == '"') c = '_';
        if (!rawFn.empty()) {
            size_t dot = rawFn.find_last_of('.');
            if (dot != std::string::npos) rawFn = rawFn.substr(0, dot) + ".jpg";
            fn = rawFn;
        }
    }

    struct stat usbSt{};
    bool hasUsb = (stat("/mnt/usb0", &usbSt) == 0);
    std::string outPath;
    if (hasUsb) {
        mkdir("/mnt/usb0/IMAGES", 0777);
        outPath = "/mnt/usb0/IMAGES/" + fn;
    } else {
        mkdir("/user/av_contents/photo/PS4_Uploads", 0777);
        outPath = "/user/av_contents/photo/PS4_Uploads/" + fn;
    }

    FILE* out = fopen(outPath.c_str(), "wb");
    long written = 0;
    size_t bodyStart = hdrEnd + 4;
    if (out && hdr.size() > bodyStart) {
        size_t firstChunk = hdr.size() - bodyStart;
        fwrite(hdr.data() + bodyStart, 1, firstChunk, out);
        written += (long)firstChunk;
    }

    char chunk[16384];
    while (written < totalLen) {
        long toRead = totalLen - written;
        if (toRead > (long)sizeof(chunk)) toRead = sizeof(chunk);
        int r = recv(client, chunk, (int)toRead, 0);
        if (r <= 0) break;
        if (out) fwrite(chunk, 1, r, out);
        written += r;
    }
    if (out) {
        fflush(out);
        fsync(fileno(out));
        fclose(out);
    }

    std::string msg = "Uploaded " + fn + " (" + std::to_string(written / 1024) + " KB) to PS4!";
    std::string res = "HTTP/1.1 200 OK\r\nContent-Length: " + std::to_string(msg.size()) + "\r\nConnection: close\r\n\r\n" + msg;
    send(client, res.c_str(), res.size(), 0);
}

void handleClient(int client) {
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
                "<button onclick=\"document.cookie='ps4_pin='+document.getElementById('p').value+';path=/';location.href='/?pin='+document.getElementById('p').value;\">Unlock</button></div></body></html>";
            std::string res = "HTTP/1.1 200 OK\r\nContent-Type: text/html; charset=UTF-8\r\nContent-Length: " + std::to_string(loginHtml.size()) + "\r\nConnection: close\r\n\r\n" + loginHtml;
            send(client, res.c_str(), res.size(), 0);
            close(client);
            return;
        }
    }
    char buffer[4096] = {0};
    int nRead = read(client, buffer, sizeof(buffer) - 1);
    if (nRead <= 0) { close(client); return; }
    std::string req(buffer, nRead);

    if (req.find("POST /upload") != std::string::npos) {
        handlePhotoUpload(client, buffer, nRead);
    } else if (req.find("POST /auto_update") != std::string::npos) {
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

            cards += "<div class='card' data-type='" + type + "' data-fn='" + fn + "' data-idx='" + idStr + "' data-size='" + sizeStr + "'>";
            cards += "<div class='top-row'><div class='info'><div class='name'><span class='star-btn' onclick=\"toggleFav('" + fn + "',this)\">☆</span> " + fn + "</div><div class='meta'>" + (isVid ? "🎬 VIDEO • " : "📸 PHOTO • ") + sizeStr + "</div></div>";
            cards += "<div class='actions'><button class='btn btn-prev' onclick=\"togglePreview(" + idStr + "," + (isVid ? "true" : "false") + ")\">Preview</button>";
            cards += "<a class='btn' href='/download?id=" + idStr + "'>Download</a>";
            cards += "<button class='btn btn-shr' onclick=\"openFull(" + idStr + ",'" + fn + "'," + (isVid ? "true" : "false") + ")\">Full Screen</button>";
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
}

int main() {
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
    SDL_Window* window = SDL_CreateWindow("PS4-Clip-to-Phone v2.0", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 1920, 1080, SDL_WINDOW_FULLSCREEN);
    SDL_Renderer* renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE);

    uint32_t prevButtons = 0;
    int tvTheme = 0;

    while (true) {
        OrbisPadData padData{};
        if (padHandle >= 0 && scePadReadState(padHandle, &padData) == 0) {
            uint32_t pressed = padData.buttons & ~prevButtons;
            if (pressed & 0x00001000) { // TRIANGLE -> 8080 <-> 8090
                g_port.store(g_port.load() == 8080 ? 8090 : 8080);
                qrDirty = true;
            }
            if (pressed & 0x00002000) { tvTheme = (tvTheme + 1) % 3; }
            if (pressed & 0x00008000) { // SQUARE -> PIN ON/OFF
                g_pinEnabled.store(!g_pinEnabled.load());
                qrDirty = true;
            }
            prevButtons = padData.buttons;
        }

        if (qrDirty) {
            std::string url = "http://" + baseIp + ":" + std::to_string(g_port.load());
            
            ok = qrcodegen_encodeText(url.c_str(), tempBuffer, qrcode, qrcodegen_Ecc_LOW,
                                      qrcodegen_VERSION_MIN, qrcodegen_VERSION_MAX, qrcodegen_Mask_AUTO, true);
            qrDirty = false;
        }

        if (tvTheme == 0) SDL_SetRenderDrawColor(renderer, 9, 13, 22, 255);
        else if (tvTheme == 1) SDL_SetRenderDrawColor(renderer, 10, 28, 66, 255);
        else SDL_SetRenderDrawColor(renderer, 36, 26, 8, 255);
        SDL_RenderClear(renderer);

        SDL_Rect box = {410, 180, 1100, 720};
        SDL_SetRenderDrawColor(renderer, 30, 41, 59, 255);
        SDL_RenderFillRect(renderer, &box);

        SDL_Rect status = {410, 180, 1100, 50};
        if (g_port.load() == 8080) SDL_SetRenderDrawColor(renderer, 34, 197, 94, 255);
        else SDL_SetRenderDrawColor(renderer, 14, 165, 233, 255);
        SDL_RenderFillRect(renderer, &status);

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
