#include <sys/socket.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>

#include <iostream>
#include <vector>
#include <fstream>
#include <cstring> 
#include <cstdint>
#include <filesystem>

static uint64_t htonll(uint64_t x){
#if _BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN_ 
    return ((uint64_t)htonl(x & 0xFFFFFFFFFULL) << 32) | htonl(x >> 32);

#else
    return x;

#endif
}

ssize_t send_all(int fd, const void* buf, ssize_t len){
    const uint8_t* p {static_cast<const uint8_t*>(buf)};
    ssize_t sent{};

    while(sent < len){
        ssize_t n = send(fd, p + sent, len - sent, 0);

        if(n < 0){
            return n;
        }

        if(n == 0){
            break;
        }

        sent += static_cast<size_t>(n);
    }

    return static_cast<ssize_t>(sent);
}

int main(int argc, char **argv){

    if(argc != 3){
        std::cerr << "usage: " << argv[0] << " <port> <file_to_send>\n";
        return 1;
    }

    int port = std::stoi(argv[1]);
    std::string filePath = argv[2];

    if(!std::filesystem::exists(filePath)){
        std::cerr << "file not found: " << filePath << "\n";
        return 1;
    }

    uint64_t fsize = std::filesystem::file_size(filePath);

    int server_fd { socket(AF_INET, SOCK_STREAM, 0) };
    if(server_fd < 0){
        perror("socket");
        return 1;
    }

    int yes{1};
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));

    sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(static_cast<uint16_t>(port));

    if(bind(server_fd, (sockaddr*)&addr, sizeof(addr)) < 0){
        perror("bind");
        close(server_fd);
        return 1;
    }

    if(listen(server_fd, 8) < 0){
        perror("listen");
        close(server_fd);
        return 1;
    }

    std::cout << "listening on 0.0.0.0 " << port << " send \"" << filePath << "\" ("
        << fsize << " bytes\n";

    //accept a single client for simplicitylsiten
    //
    sockaddr_in caddr{};
    socklen_t clen {sizeof(caddr)};
    int client_fd {accept(server_fd, (sockaddr*)&caddr, &clen)};
    if(client_fd < 0){
        perror("accept");
        close(client_fd);
        return 1;
    }

    std::cout << "client connected: " << inet_ntoa(caddr.sin_addr) << "\n";

    //8 byte size heade (network order)
    uint64_t net_size {htonll(fsize)};
    if(send_all(client_fd, &net_size, sizeof(net_size)) < (ssize_t)sizeof(net_size)){
        perror("send size");
        close(client_fd);
        close(server_fd);
        return 1;
    }

    //streams the file
    std::ifstream in(filePath, std::ios::binary);
    if(!in){
        std::cerr << "failed to open file\n";
        close(client_fd);
        close(server_fd);
        return 1;
    }

    std::vector<char> buf(1 << 16);
    while(in){
        in.read(buf.data(), buf.size());
        std::streamsize got {in.gcount()};
        if(got <= 0){
            break;
        }

        if(send_all(client_fd, buf.data(), static_cast<size_t>(got)) < got){
            perror("send data");
            close(client_fd);
            close(server_fd);
            return 1;
        }
    }

    std::cout << "done.\n";

    //cleanup
    close(client_fd);
    close(server_fd);
    return 0;
}
