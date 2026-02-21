#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>
#include <string.h>
#include <netdb.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <sys/wait.h>

#include <sstream>
#include <fstream>
#include <vector>
#include <iostream>
#include <string>
#include <map>
#include <string>
#include <array>
#include <cstddef>

#define LOCALHOST            "127.0.0.1"
#define MONITOR_PORT_TCP     26681                    // 26000 + 681

struct sockaddr_in main_server_addr{};
int sock = -1;

char message_send_to_main[1024] = {0};
char receive_from_main[1024] = {0};

void monitor_tcp_run(){    

    sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        perror("Socket creation error");
        exit(1);
    }

    main_server_addr.sin_family = AF_INET;
    main_server_addr.sin_port = htons(MONITOR_PORT_TCP);

    if (inet_pton(AF_INET, LOCALHOST, &main_server_addr.sin_addr) <= 0) {
        perror("Invalid address/ Address not supported");
        exit(1);
    }

    if (connect(sock, (struct sockaddr*)&main_server_addr, sizeof(main_server_addr)) < 0) {
        perror("Connection Failed in client_main");
        exit(1);
    }
}


int main(int argc, char* argv[]) {
    // Check command line arguments
    if (argc != 2) {
        std::cerr << "Usage: ./monitor <operation>" << std::endl;
        std::cerr << "Operations: TXLIST" << std::endl;
        return -1;
    }
    
    std::string operation = argv[1];
    
    // Validate operation
    if (operation != "TXLIST") {
        std::cerr << "Error: Invalid operation. Only TXLIST is supported in Phase 3." << std::endl;
        return -1;
    }
    
    monitor_tcp_run();
    std::cout << "The monitor is up and running." << std::endl;

    if (operation == "TXLIST") {
        std::string request = std::string(operation);
        strcpy(message_send_to_main, request.c_str());
        if (send(sock, message_send_to_main, sizeof(message_send_to_main), 0) < 0) {
            perror("Failed to send txchain request to main server");
            exit(1);
        }

        std::cout<< "The monitor sent a sorted list request to the main server." << std::endl;

        // receive the confirmation from the main server that the list has been generated
        if(read(sock, receive_from_main, sizeof(receive_from_main)) == -1){
            perror("Client failed to receive confirmation from Main Server");
            exit(1);
        }

      std::cout << "Successfully received a sorted list of transactions from the main server." << std::endl;
    }
    close(sock);
    return 0;
}