# curly_engine_server
# Mini HTTP/1.1 Web Server

A multithreaded HTTP/1.1 static file server in C++ using BSD sockets and POSIX threads (`pthreads`)[cite: 132, 133].

## Features
- Accepts concurrent TCP connections using one detached thread per client[cite: 132, 133]
- Reads HTTP requests until `\r\n\r\n` and logs `<ip>:<port> <request-line>`[cite: 132, 133]
- Maps `/` to `/one.html` and serves `text/html`, `text/plain`, and `application/octet-stream`[cite: 132, 133]
- Returns `200 OK`, `400 Bad Request`, `404 Not Found`, or `501 Not Implemented` with `Content-Length`, `Connection: close`, and `X-Student-ID: 512606`[cite: 132, 133]

## Compile and Run
```bash
g++ -std=c++17  server.cpp -o server -pthread
unzip my_web.zip
./server 42606 ./my_web/

Quick Tests
printf 'GET /one.html HTTP/1.1\r\nHost: localhost\r\n\r\n' | nc localhost 42606
curl -v http://localhost:42606/
curl -v http://localhost:42606/big.txt
curl -v http://localhost:42606/five.html
curl -v -X POST http://localhost:42606/
