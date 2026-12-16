#include <arpa/inet.h>
#include <csignal>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <pthread.h>
#include <sstream>
#include <string>
#include <sys/socket.h>
#include <sys/stat.h>
#include <unistd.h>

using namespace std;

struct ClientArgs { int fd; string ip, root; int port; };

void send_all(int fd, const char* data, size_t len) {
    for (size_t sent = 0; sent < len; ) {
        ssize_t n = send(fd, data + sent, len - sent, 0);
        if (n <= 0) break;
        sent += n;
    }
}

void send_resp(int fd, const string& status, const string& type, const string& body) {
    string hdr = "HTTP/1.1 " + status + "\r\nContent-Type: " + type +
                 "\r\nContent-Length: " + to_string(body.size()) +
                 "\r\nConnection: close\r\nX-Student-ID: 512606\r\n\r\n";
    send_all(fd, hdr.c_str(), hdr.size());
    send_all(fd, body.data(), body.size());
}

void* handle_client(void* arg) {
    auto* a = static_cast<ClientArgs*>(arg);
    int fd = a->fd, port = a->port;
    string ip = a->ip, root = a->root;
    delete a;

    string req;
    char buf[4096];
    while (req.find("\r\n\r\n") == string::npos) {
        ssize_t n = recv(fd, buf, sizeof(buf), 0);
        if (n <= 0) { close(fd); return nullptr; }
        req.append(buf, n);
    }

    string line = req.substr(0, req.find("\r\n"));
    cout << ip << ":" << port << " " << line << endl;

    istringstream iss(line);
    string method, path, ver, extra;
    if (!(iss >> method >> path >> ver) || (iss >> extra) || ver.rfind("HTTP/", 0) != 0) {
        send_resp(fd, "400 Bad Request", "text/html", "<h1>400 Bad Request</h1>\n");
    } else if (method != "GET") {
        send_resp(fd, "501 Not Implemented", "text/html", "<h1>501 Not Implemented</h1>\n");
    } else {
        if (path == "/") path = "/one.html";
        if (auto q = path.find('?'); q != string::npos) path.erase(q);
        while (!root.empty() && root.back() == '/') root.pop_back();
        string full = root + path;

        struct stat st;
        ifstream ifs(full, ios::binary);
        if (stat(full.c_str(), &st) != 0 || S_ISDIR(st.st_mode) || !ifs) {
            send_resp(fd, "404 Not Found", "text/html", "<h1>404 Not Found</h1>\n");
        } else {
            string body((istreambuf_iterator<char>(ifs)), {});
            string mime = (full.size() >= 5 && full.substr(full.size() - 5) == ".html") ? "text/html" :
                          (full.size() >= 4 && full.substr(full.size() - 4) == ".txt")  ? "text/plain" :
                                                                                          "application/octet-stream";
            send_resp(fd, "200 OK", mime, body);
        }
    }
    close(fd);
    return nullptr;
}

int main(int argc, char* argv[]) {
    signal(SIGPIPE, SIG_IGN);
    int port = (argc >= 2) ? atoi(argv[1]) : 42606;
    string root = (argc >= 3) ? argv[2] : "./my_web";

    int srv = socket(AF_INET, SOCK_STREAM, 0);
    int opt = 1;
    setsockopt(srv, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(port);

    if (bind(srv, (sockaddr*)&addr, sizeof(addr)) < 0 || listen(srv, 32) < 0) {
        perror("server");
        return 1;
    }

    cout << "Listening on port " << port << " (" << root << ")..." << endl;
    while (true) {
        sockaddr_in cli{};
        socklen_t len = sizeof(cli);
        int fd = accept(srv, (sockaddr*)&cli, &len);
        if (fd < 0) continue;

        char ip[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &cli.sin_addr, ip, sizeof(ip));
        pthread_t tid;
        if (pthread_create(&tid, nullptr, handle_client, new ClientArgs{fd, ip, root, ntohs(cli.sin_port)}) == 0)
            pthread_detach(tid);
        else
            close(fd);
    }
}
