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

#define LOCALHOST  "127.0.0.1"
#define PORT_client_c_main       25681  // 25000 + 681  client wants to connect main server with this port

char input_send_to_Main[1024] = {0};
char recevive_from_Main[1024] = {0};
int sock = -1;


std::vector<std::string> split_by_space(const std::string& input) {
    std::vector<std::string> tokens;
    std::string current_word;
    
    for (char c : input) {
        if (c == ' ') {
            if (!current_word.empty()) {
                tokens.push_back(current_word);
                current_word.clear();
            }
        } else {
            current_word += c;
        }
    }
    
    if (!current_word.empty()) {
        tokens.push_back(current_word);
    }
    
    return tokens;
}


//client connects to main server, socket-connect
void client_tcp_run(){    
    struct sockaddr_in serv_addr{};

    sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        perror("Socket creation error");
        exit(1);
    }

    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(PORT_client_c_main);

    if (inet_pton(AF_INET, LOCALHOST, &serv_addr.sin_addr) <= 0) {
        perror("Invalid address/ Address not supported");
        exit(1);
    }

    if (connect(sock, (struct sockaddr*)&serv_addr, sizeof(serv_addr)) < 0) {
        perror("Connection Failed in client_main");
        exit(1);
    }
}

void check_balance(char const *argv[]){
    std::string username = argv[1];
    strcpy(input_send_to_Main, username.c_str());

    if (send(sock, input_send_to_Main, strlen(input_send_to_Main), 0) < 0){
        perror("fail send from client to main");
        exit(1);
    }

    std::cout << username <<" sent a balance enquiry request to the main server." << std::endl;

    if (read(sock, recevive_from_Main, sizeof(recevive_from_Main)) < 0){
        perror("client failed to receive message from main server");
        exit(1);
    }

    // two cases
    // (i)martin is not in txchain network
    if (std::string(recevive_from_Main) == "NEGATIVE"){
        std::cout << username <<" is not a part of the network." << std::endl;
    }
    // (ii)get the balance of username in the network
    else{
        std::cout << "The current balance of \"" << username << "\"is : " << recevive_from_Main << "txcoins." << std::endl;
    }
}

void transaction_run(char const *argv[]){
    std::string sender = argv[1];
    //std::cout<<sender<<std::endl;
    std::string receiver = argv[2];
    //std::cout<<receiver<<std::endl;
    int amount_transfer = atoi(argv[3]);
    //std::cout<<amount_transfer<<std::endl;

    std::ostringstream oss;
    oss << sender << " " << receiver << " " << amount_transfer;
    std::string temp_string = oss.str();
    strcpy(input_send_to_Main, temp_string.c_str());
    //std::cout<<input_send_to_Main<<std::endl;

    // send
    if(send(sock, input_send_to_Main, strlen(input_send_to_Main), 0) < 0){
        perror("client cannot send message to main");
        exit(1);
    }
    std::cout << sender << " has requested to transfer " << amount_transfer << " txcoins to " << receiver << "." << std::endl;

    // receive transfer information from Main, (i) success (ii) fail (insufficient balance | one/both users are not in)
    if(read(sock, recevive_from_Main, sizeof(recevive_from_Main)) < 0){
        perror("client cannot receive message form main");
        exit(1);
    }

    std::vector<std::string> feedback_from_main = split_by_space(recevive_from_Main);

    // (i) both two are not part of the network
    if(feedback_from_main.size() == 2){    
        std::string no_sender = feedback_from_main.at(0);
        std::string no_receiver = feedback_from_main.at(1);
        std::cout << "Unable to proceed with the transaction as " << no_sender << " and " << no_receiver << " are not part of the network." << std::endl;
    }
    // (ii) one of the them is not part of the network
    else if(feedback_from_main.size() == 1){
        std::string no_client_in_network = feedback_from_main.at(0);
        if(no_client_in_network == sender){
            std::cout << "Unable to proceed with the transaction as " << no_client_in_network << " is not part of the network." << std::endl;
        }else{
            std::cout << "Unable to proceed with the transaction as " << no_client_in_network << " is not part of the network." << std::endl;
        }
    }
    // (iii) transaction failed due to insufficient balance
    else if(feedback_from_main.size() == 3){  
        //sender + " " + receiver + " " + std::to_string(sender_balance), main gives feedback to client
        std::string no_sender = feedback_from_main.at(0);
        std::string no_receiver = feedback_from_main.at(1);
        int balance_outcome = stoi(feedback_from_main.at(2));
        std::cout << sender << " was unable to transfer " << amount_transfer << " txcoins to " << receiver << " because of insufficient balance." << std::endl;
        std::cout << "The current balance of " << sender << " is: " << balance_outcome << " txcoins." << std::endl;
    }
    // (iv) receiving the transaction succussful
    else{
        //to_string(current_balance) + " " + sender + " " + receiver + " SUCCESS";
        std::string balance_outcome = feedback_from_main.at(0);
        std::cout << sender << " successfully transferred " << amount_transfer << " txcoins to " << receiver << "." << std::endl;
        std::cout << "The current balance of " << sender << " is " << balance_outcome << " txcoins." << std::endl;
    }
}


int main(int argc, char const *argv[]) {
    client_tcp_run();

    std::cout << "The client is up and running." << std::endl;

    if (argc != 2 && argc != 4) {
        std::cout << "Error: Invalid number of arguments" << std::endl;
        return 1;
    }

    if (argc == 2) {
        check_balance(argv);
    } else if (argc == 4) {
        transaction_run(argv);
    }

    close(sock);  
    return 0;
}