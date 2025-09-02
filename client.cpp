#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#include <iostream>
#include <fstream>
#include <vector>
#include <cstring>
#include <cstdint>
#include <algorithm>

static uint64_t ntohll(uint64_t x){
#if __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__ 
    return ((uint64_t)ntohl((uint32_t)(x & 0xFFFFFFFFULL)) << 32) 
            | ntohl((uint32_t)(x >> 32));

#else
    return x;

#endif
}

ssize_t recv_all(int fd, void* buf, size_t len){
    uint8_t* p {static_cast<uint8_t*>(buf)};
    size_t got {};
    while(got < len){
        ssize_t n = recv(fd, p + got, len - got, 0);
        if(n < 0){
            return n;
        }

        if(n == 0){
            break;
        }
        got += static_cast<size_t>(n);
    }

    return static_cast<ssize_t>(got);
}

int main(int argc, char **argv){
    if(argc != 4){
        std::cerr << "usage: " << argv[0] << " <host> <port> <output_file>\n";
        return 1;
    }

    const char* host = argv[1];
    int port {std::stoi(argv[2])};
    std::string outpath{argv[3]};

    int fd {socket(AF_INET, SOCK_STREAM, 0)};
    if(fd < 0){
        perror("socket");
        return 1;
    }

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(static_cast<uint16_t>(port));

    int r = inet_pton(AF_INET, host, &addr.sin_addr);
    if(r != 1){
        if(r == 0){
            std::cerr << "bad IP address: " << host << "\n";
        }
        else{
            perror("inet_pton");
        }

        close(fd);
        return 1;
    }

    if(connect(fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0){
        perror("connect");

        close(fd);
        return 1;
    }

    uint64_t net_size {};
    if(recv_all(fd, &net_size, sizeof(net_size)) < (ssize_t)sizeof(net_size)){
        std::cerr << "failed to read size header\n";
        close(fd);
        return 1;
    }

    uint64_t fsize {ntohll(net_size)};
    std::cout << "receiving " << fsize << " bytes...\n";

    std::ofstream out(outpath, std::ios::binary);
    if(!out){
        std::cerr << "failed to open output file\n";

        close(fd);
        return 1;
    }

    std::vector<char> buf(1 << 16); //16kib buffer :fyee:
    uint64_t left = fsize; 
    
    while(left > 0){
        ssize_t want = static_cast<size_t>(std::min<uint64_t>(buf.size(), left));
        ssize_t n = recv(fd, buf.data(), want, 0);

        if(n < 0){
            perror("recv");

            close(fd);
            return 1;
        }

        if(n == 0){
            std::cerr << "peer closed too early\n";
            break;
        }

        out.write(buf.data(), n);
        left -= static_cast<uint64_t>(n);
    }

    if(left == 0){
        std::cout << "its done.\n";
    }
    else{
        std::cout << "incomplete {" << left << " bytes missing}\n";
    }

    close(fd);
    return 0;
}

