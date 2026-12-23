#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <string>
#include <vector>
#include "web_ui.h"

#define PORT 8080

std::vector<std::string> scanMediaFiles(const char* basePath) {
    std::vector<std::string> files;
    DIR* dir = opendir(basePath);
    if (!dir) return files;
    struct dirent* entry;
    while ((entry = readdir(dir)) != NULL) {
        std::string name = entry->d_name;
        if (name == "." || name == "..") continue;
        std::string fullPath = std::string(basePath) + "/" + name;
        if (entry->d_type == DT_DIR) {
            auto sub = scanMediaFiles(fullPath.c_str());
            files.insert(files.end(), sub.begin(), sub.end());
        } else if (name.find(".mp4") != std::string::npos || name.find(".jpg") != std::string::npos) {
            files.push_back(fullPath);
        }
    }
    closedir(dir);
    return files;
}

int main() {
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
            FILE* f = fopen(path.c_str(), "rb");
            if (f) {
                fseek(f, 0, SEEK_END);
                long sz = ftell(f);
                fseek(f, 0, SEEK_SET);
                std::string hdr = "HTTP/1.1 200 OK\r\nContent-Type: application/octet-stream\r\nContent-Length: " + std::to_string(sz) + "\r\n\r\n";
                send(client, hdr.c_str(), hdr.size(), 0);
                char buf[8192];
                size_t n;
                while ((n = fread(buf, 1, sizeof(buf), f)) > 0) send(client, buf, n, 0);
                fclose(f);
            }
        } else {
            auto media = scanMediaFiles("/user/av_contents");
            std::string cards = media.empty() ? "<p>Nuk u gjet asnje video/foto.</p>" : "";
            for (const auto& p : media) {
                std::string fn = p.substr(p.find_last_of('/') + 1);
                cards += "<div class='card'><div class='name'>" + fn + "</div><a class='btn' href='/download?file=" + p + "'>Shkarko</a></div>";
            }
            std::string page(HTML_INDEX);
            size_t pos = page.find("{{FILE_LIST}}");
            if (pos != std::string::npos) page.replace(pos, 13, cards);
            std::string res = "HTTP/1.1 200 OK\r\nContent-Type: text/html; charset=UTF-8\r\nContent-Length: " + std::to_string(page.size()) + "\r\n\r\n" + page;
            send(client, res.c_str(), res.size(), 0);
        }
        close(client);
    }
    return 0;
}
