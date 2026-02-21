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
#include <climits>


// ---------------------------  Define PORT&IP -----------------------------

#define LOCALHOST            "127.0.0.1"
#define CLIENT_PORT_TCP      25681  // 25000 + 681                                          TCP listening ports (static)
#define MONITOR_PORT_TCP     26681   // 26000 + 681
#define MAIN_PORT_UDP        24681   // 24000 + 681,  server A,B,C connects to this         Main‑server local UDP port (static)
#define A_SERVER_PORT_UDP    21681   // 21000 + 681                                         Backend‑server UDP *destination* ports (static)
#define B_SERVER_PORT_UDP    22681   // 22000 + 681
#define C_SERVER_PORT_UDP    23681   // 23000 + 681

// ---------------------------  SOCKET HANDLES  -------------------------------

int sockTCPClient   = -1;
int sockTCPMonitor  = -1;   
int sockudp_backend = -1;

int sockTCPClient_child, sockTCPMonitor_child;


// ---------------------------  Global Variables  -------------------------------

struct sockaddr_in addr_client_main{};
struct sockaddr_in addr_monitor_main{};
struct sockaddr_in addr_main_backend{};
struct sockaddr_in addr_A{};
struct sockaddr_in addr_B{};
struct sockaddr_in addr_C{};
struct sockaddr_in addr_client{};
struct sockaddr_in addr_monitor{};
int BACKLOG = 3;

const socklen_t SOCKADDR_IN_SIZE = sizeof(struct sockaddr_in);



// ---------------------------  function needed next -------------------------------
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

std::string getRandomServerCode() {
    static const std::map<int, std::string> server_codes = {
        {0, "A_STORE"},
        {1, "B_STORE"},
        {2, "C_STORE"}
    };
    int random_index = rand() % 3;
    return server_codes.at(random_index);
}

void send_error_to_abc(int sockudp_backend, 
                       struct sockaddr_in* addr_A, 
                       struct sockaddr_in* addr_B, 
                       struct sockaddr_in* addr_C) {

    std::string message_to_ABC = "ERROR";
    char error_feedback_to_abc[1024] = {0};
    strcpy(error_feedback_to_abc, message_to_ABC.c_str());  

    if(sendto(sockudp_backend, error_feedback_to_abc, sizeof(error_feedback_to_abc), 0, (struct sockaddr*)addr_A, sizeof(*addr_A)) < 0) {
        perror("Main failed to send ERROR to A");
        exit(1);
    }
    
    if(sendto(sockudp_backend, error_feedback_to_abc, sizeof(error_feedback_to_abc), 0, (struct sockaddr*)addr_B, sizeof(*addr_B)) < 0) {
        perror("Main failed to send ERROR to B");
        exit(1);
    }
    
    if(sendto(sockudp_backend, error_feedback_to_abc, sizeof(error_feedback_to_abc), 0, (struct sockaddr*)addr_C, sizeof(*addr_C)) < 0) {
        perror("Main failed to send ERROR to C");
        exit(1);
    }
}

int calculate_user_balance(int A_result, int B_result, int C_result) {
    // Check if all results are INT_MIN, which indicates the user is not in any of the servers
    if(A_result == INT_MIN && B_result == INT_MIN && C_result == INT_MIN) {
        return INT_MIN;
    }
    
    int balance = 1000;
    if(A_result != INT_MIN) balance += A_result;
    if(B_result != INT_MIN) balance += B_result;
    if(C_result != INT_MIN) balance += C_result;

    return balance;
}







// ---------------------------  socket -------------------------------
//creat socket tcp between client and main server, socket-bind-listen
void setup_socket_Client_TCP(){
    if ((sockTCPClient = socket(AF_INET, SOCK_STREAM, 0)) < 0){
        perror("failed socket in main_client");
        exit(1);
    }

    addr_client_main.sin_family = AF_INET;
    addr_client_main.sin_port = htons(CLIENT_PORT_TCP);
    addr_client_main.sin_addr.s_addr = inet_addr(LOCALHOST);

    if (::bind(sockTCPClient, reinterpret_cast<sockaddr*>(&addr_client_main), sizeof(addr_client_main)) < 0) {
        perror("failed bind in main_client"); 
        exit(1);
    }

    if(::listen(sockTCPClient, BACKLOG) < 0){
        perror("failed listen in main_client");
        exit(1);
   }


}

//creat socket tcp between monitor and main server, socket-bind-listen
void setup_socket_monitor_TCP(){
    if ((sockTCPMonitor = socket(AF_INET, SOCK_STREAM, 0)) < 0){
        perror("Main Server: unable to create socket for monitor");
        exit(1);
    }

    addr_monitor_main.sin_family = AF_INET;
    addr_monitor_main.sin_port = htons(MONITOR_PORT_TCP);
    addr_monitor_main.sin_addr.s_addr = inet_addr(LOCALHOST);

    if (::bind(sockTCPMonitor, reinterpret_cast<sockaddr*>(&addr_monitor_main), sizeof(addr_monitor_main)) < 0) {
        perror("Main Server failed to bind monitor socket"); 
        exit(1);
    }

    if(::listen(sockTCPMonitor, BACKLOG) < 0){
        perror("failed listen in main_monitor");
        exit(1);
   }


}

//Main <-> Backend (UDP), socket-bind
void setup_socket_udp(){
    if ((sockudp_backend = socket(AF_INET, SOCK_DGRAM, 0)) < 0){
        perror("socket create failed in main_backend");
        exit(1);
    }

    addr_main_backend.sin_family = AF_INET;
    addr_main_backend.sin_port = htons(MAIN_PORT_UDP);
    addr_main_backend.sin_addr.s_addr = inet_addr(LOCALHOST);

    if (::bind(sockudp_backend, reinterpret_cast<sockaddr*>(&addr_main_backend), sizeof(addr_main_backend)) < 0) {
        perror("bind failed in main_backend"); 
        exit(1);
    }
}

//udp_connect main and backend,initilize address of A, B, C
void connect_main_backendserver(){
   addr_A.sin_family = AF_INET;
   addr_A.sin_port = htons(A_SERVER_PORT_UDP);
   addr_A.sin_addr.s_addr = inet_addr(LOCALHOST);

   addr_B.sin_family = AF_INET;
   addr_B.sin_port = htons(B_SERVER_PORT_UDP);
   addr_B.sin_addr.s_addr = inet_addr(LOCALHOST);

   addr_C.sin_family = AF_INET;
   addr_C.sin_port = htons(C_SERVER_PORT_UDP);
   addr_C.sin_addr.s_addr = inet_addr(LOCALHOST);
}




// ---------------------------  check the balance -------------------------------     
void CHECK_WALLET(const char* input){
    char messa_send_client[1024] = {0};
    char M_received_from_A[1024] = {0};
    char M_received_from_B[1024] = {0};
    char M_received_from_C[1024] = {0};
    

    //check if username is in the Txchains systems
    //broadcast request to A,B,C
    if(sendto(sockudp_backend, input, strlen(input), 0, (struct sockaddr *)&addr_A, sizeof(addr_A)) == -1){
        perror("Failed: main cannot send message to A");
        exit(1);
    }

    std::cout << "The main server sent a request to server A" << std::endl;

    if (sendto(sockudp_backend, input, strlen(input), 0, (struct sockaddr *)&addr_B, sizeof(addr_B)) == -1){
        perror("Failed: main cannot send message to B");
        exit(1);
    }

    std::cout << "The main server sent a request to server B" << std::endl;

    if (sendto(sockudp_backend, input, strlen(input), 0, reinterpret_cast<sockaddr*>(&addr_C), sizeof(addr_C)) < 0){
        perror("Failed: main cannot send message to C");
        exit(1);
    }

    std::cout << "The main server sent a request to server C" << std::endl;

    //receive the  responses about if one person is in txchain systems or not from A, B, C
    socklen_t addr_A_len = sizeof(addr_A);
    if (recvfrom(sockudp_backend, M_received_from_A, sizeof(M_received_from_A), 0, reinterpret_cast<sockaddr*>(&addr_A), &addr_A_len) == -1){
        perror("Failed: main cannot recevive message from A");
        exit(1);
    }

    int A_result = atoi(M_received_from_A);
    memset(M_received_from_A, 0, sizeof(M_received_from_A));

    std::cout << "The main server received transactions from Server A using UDP over " << MAIN_PORT_UDP << std::endl;

    socklen_t addr_B_len = sizeof(addr_B);
    if (recvfrom(sockudp_backend, M_received_from_B, sizeof(M_received_from_B), 0, reinterpret_cast<sockaddr*>(&addr_B), &addr_B_len) == -1){
        perror("Failed: main cannot recevive message from B");
        exit(1);
    }

    int B_result = atoi(M_received_from_B);
    memset(M_received_from_B, 0, sizeof(M_received_from_B));

    std::cout << "The main server received transactions from Server B using UDP over " << MAIN_PORT_UDP << std::endl;

    socklen_t addr_C_len = sizeof(addr_C);
    if (recvfrom(sockudp_backend, M_received_from_C, sizeof(M_received_from_C), 0, reinterpret_cast<sockaddr*>(&addr_C), &addr_C_len) == -1){
        perror("Failed: main cannot recevive message from C");
        exit(1);
    }

    int C_result = atoi(M_received_from_C);
    memset(M_received_from_C, 0, sizeof(M_received_from_C));

    std::cout << "The main server received transactions from Server C using UDP over " << MAIN_PORT_UDP << std::endl;

    //there are two cases. i.e, (i) martin is in system(ii)martin is not in system
    int current_balance = calculate_user_balance(A_result, B_result, C_result);

    if(current_balance == INT_MIN) {
        strcpy(messa_send_client, "NEGATIVE");
    } else {
        std::string result = std::to_string(current_balance);
        strcpy(messa_send_client, result.c_str());
    }

    if(send(sockTCPClient_child, messa_send_client, strlen(messa_send_client), 0) == -1) {
        perror("Main failed to send balance to client server.");
        exit(1);
    }
    std::cout << "The main server sent the current balance to the client." << std::endl;
}


// ---------------------------  transactions -------------------------------
 void transaction(std::vector<std::string>& temp_vect, char* send_to_servers_ABC){
    char messa_send_client[1024] = {0};
    char M_received_from_A[1024] = {0};
    char M_received_from_B[1024] = {0};
    char M_received_from_C[1024] = {0};

    std::string sender = temp_vect.at(0);
    std::string receiver = temp_vect.at(1);
    int transfer_amount = stoi(temp_vect.at(2));

    std::cout << "The main server received from " << sender << " to transfer " << transfer_amount << " coins to " << receiver << " using TCP over port " << CLIENT_PORT_TCP << "." << std::endl;

    // SERVER A --> SEND AND RECEIVE (CHECKING IF BOTH USERS EXIST IN THE NETWORK) 
    if(sendto(sockudp_backend, send_to_servers_ABC, strlen(send_to_servers_ABC), 0, (struct sockaddr *)&addr_A, sizeof(addr_A)) == -1){
        perror("Main failed to send transaction request to A");
        exit(1);
    }
    std::cout << "The main server sent a request to server A." << std::endl;

    socklen_t serA_len = SOCKADDR_IN_SIZE;
    if(recvfrom(sockudp_backend, M_received_from_A, sizeof(M_received_from_A), 0, (struct sockaddr *)&addr_A, &serA_len) == -1){
        perror("Main failed to receive checking result from A");
        exit(1);
    }
    std::cout << "The main server received the feedback from server A using UDP over port " << MAIN_PORT_UDP << std::endl;

    // SERVER B --> SEND AND RECEIVE (CHECKING IF BOTH USERS EXIST IN THE NETWORK) -------------------------------------------------------
    if(sendto(sockudp_backend, send_to_servers_ABC, strlen(send_to_servers_ABC), 0, (struct sockaddr *)&addr_B, sizeof(addr_B)) == -1){
        perror("Main failed to send transaction request to B");
        exit(1);
    }
    std::cout << "The main server sent a request to server B." << std::endl;

    socklen_t serB_len = SOCKADDR_IN_SIZE;
    if(recvfrom(sockudp_backend, M_received_from_B, sizeof(M_received_from_B), 0, (struct sockaddr *)&addr_B, &serB_len) == -1){
        perror("Main failed to receive checking result from B");
        exit(1);
    }
    std::cout << "The main server received the feedback from server B using UDP over port " << MAIN_PORT_UDP << std::endl;

    // SERVER C --> SEND AND RECEIVE (CHECKING IF BOTH USERS EXIST IN THE NETWORK) -------------------------------------------------------
    if(sendto(sockudp_backend, send_to_servers_ABC, strlen(send_to_servers_ABC), 0, (struct sockaddr *)&addr_C, sizeof(addr_C)) == -1){
        perror("Main failed to send transaction request to C");
        exit(1);
    }
    std::cout << "The main server sent a request to server C." << std::endl;

    socklen_t serC_len = SOCKADDR_IN_SIZE;
    if(recvfrom(sockudp_backend, M_received_from_C, sizeof(M_received_from_C), 0, (struct sockaddr *)&addr_C, &serC_len) == -1){
        perror("Main failed to receive checking result from C");
        exit(1);
    }
    std::cout << "The main server received the feedback from server C using UDP over port " << MAIN_PORT_UDP << std::endl;

    // Record the reuslt in each backserver A,B,C (tag, highest serial number, balance in_x), tag = BOTH, TRANSFERER, RECEIVER, NONE
    
    std::vector<std::string> result_A = split_by_space(M_received_from_A);

    std::string tag_A = result_A.at(0);
    
    int A_highest_serial = stoi(result_A.at(1));
    
    int A_balance = stoi(result_A.at(2)); 
   

    std::vector<std::string> result_B = split_by_space(M_received_from_B);
    std::string tag_B = result_B.at(0);
    int B_highest_serial = stoi(result_B.at(1));
    int B_balance = stoi(result_B.at(2)); 

    std::vector<std::string> result_C = split_by_space(M_received_from_C);
    std::string tag_C = result_C.at(0);
    int C_highest_serial = stoi(result_C.at(1));
    int C_balance = stoi(result_C.at(2));


    //(i) both are not in the network
    if((tag_A == "NONE") && (tag_B == "NONE") && (tag_C == "NONE")){
        std::string both_not_in = sender + " " + receiver;
        strcpy(messa_send_client, both_not_in.c_str());

    // send feedback back to client (name of "sender  + receiver")
    //Unable to proceed with the transaction as <SENDER_USERNAME> and <RECEIVER_USERNAME> are not part of the network.(client needs to cout)
        if(send(sockTCPClient_child, messa_send_client, strlen(messa_send_client), 0) == -1){
            perror("Main server failed to send sender AND receiver to client");
            exit(1);
        }

        memset(messa_send_client, 0, sizeof(messa_send_client));

        send_error_to_abc(sockudp_backend, &addr_A, &addr_B, &addr_C);
    }

    // (ii) One of the clients (sender OR receiver) are NOT in the network
    // (ii-1) sender is not in network
    else if((tag_A == "RECEIVER" || tag_A == "NONE") && (tag_B == "RECEIVER" || tag_B == "NONE") && (tag_C == "RECEIVER" || tag_C == "NONE")){
        std::string sender_not_in = sender;
        strcpy(messa_send_client, sender_not_in.c_str());

         // send SENDER back to client,  client wants to cout "Unable to proceed with the transaction as <SENDER_USERNAME/RECEIVER_USERNAME> is not part of the network."
        if(send(sockTCPClient_child, messa_send_client, strlen(messa_send_client), 0) == -1){
            perror("Main server failed to send sender to client");
            exit(1);
        }
        send_error_to_abc(sockudp_backend, &addr_A, &addr_B, &addr_C);
    }
    
    

    // (ii-2) receiver is not in network
    else if((tag_A == "SENDER" || tag_A == "NONE") && (tag_B == "SENDER" || tag_B == "NONE") && (tag_C == "SENDER" || tag_C == "NONE")){
        std::string sender_not_in = sender;
        strcpy(messa_send_client, sender_not_in.c_str());

         // send SENDER back to client,  client wants to cout "Unable to proceed with the transaction as <SENDER_USERNAME/RECEIVER_USERNAME> is not part of the network."
        if(send(sockTCPClient_child, messa_send_client, strlen(messa_send_client), 0) == -1){
            perror("Main server failed to send sender to client");
            exit(1);
        }

        send_error_to_abc(sockudp_backend, &addr_A, &addr_B, &addr_C);
    }

    // (iii) both are in network
    else{
        // (iii-1) sender do not have sufficient txchains
        int sender_balance = 1000;
        sender_balance = sender_balance + A_balance + B_balance + C_balance;
        //std::cout << "sender_balance: " << sender_balance << std::endl;

        if(sender_balance < transfer_amount){
            std::string not_enough_txchains = sender + " " + receiver + " " + std::to_string(sender_balance);
            strcpy(messa_send_client, not_enough_txchains.c_str());

            // send feedback back to client
            if(send(sockTCPClient_child, messa_send_client, strlen(messa_send_client), 0) == -1){
                perror("Main server failed to send sender to client");
                exit(1);
            }

            send_error_to_abc(sockudp_backend, &addr_A, &addr_B, &addr_C);
        }
        else{
            // (iii-2) successful transaction
            srand(time(0));
            std::string server_code = getRandomServerCode();

            int final_serial_num = std::max(std::max(A_highest_serial, B_highest_serial), C_highest_serial) + 1;

            std::string success_trans_mess = sender + " " + receiver + " " + std::to_string(transfer_amount) + " " + std::to_string(final_serial_num) + " " + server_code;
            strcpy(send_to_servers_ABC, success_trans_mess.c_str());

            if(sendto(sockudp_backend, send_to_servers_ABC, strlen(send_to_servers_ABC), 0, (struct sockaddr*)&addr_A, sizeof(addr_A)) < 0) {
                perror("Main failed to send success_trans_mess to A");
                exit(1);
            }

            if(recvfrom(sockudp_backend, M_received_from_A, sizeof(M_received_from_A), 0, (struct sockaddr *)&addr_A, &serA_len) == -1){
                perror("Main cannot receive balance A after transaction");
                exit(1);
            }
            int balance_a = atoi(M_received_from_A);

            if(sendto(sockudp_backend, send_to_servers_ABC, strlen(send_to_servers_ABC), 0, (struct sockaddr*)&addr_B, sizeof(addr_B)) < 0) {
                perror("Main failed to send success_trans_mess to B");
                exit(1);
            }

            if(recvfrom(sockudp_backend, M_received_from_B, sizeof(M_received_from_B), 0, (struct sockaddr *)&addr_B, &serB_len) == -1){
                perror("Main cannot receive balance B after transaction");
                exit(1);
            }
            int balance_b = atoi(M_received_from_B);

            if(sendto(sockudp_backend, send_to_servers_ABC, strlen(send_to_servers_ABC), 0, (struct sockaddr*)&addr_C, sizeof(addr_C)) < 0) {
                perror("Main failed to send success_trans_mess to C");
                exit(1);
            }

            if(recvfrom(sockudp_backend, M_received_from_C, sizeof(M_received_from_C), 0, (struct sockaddr *)&addr_A, &serC_len) == -1){
                perror("Main cannot receive balance A after transaction");
                exit(1);
            }
            int balance_c = atoi(M_received_from_C);
            //std::cout << "balance_a: " << balance_a << ", balance_b: " << balance_b << ", balance_c: " << balance_c << std::endl;

            int current_balance = calculate_user_balance(balance_a, balance_b, balance_c);

            std::string result_final = std::to_string(current_balance) + " " + sender + " " + receiver + " SUCCESS";
            strcpy(messa_send_client, result_final.c_str());

            if(send(sockTCPClient_child, messa_send_client, strlen(messa_send_client), 0) == -1){
                perror("ERROR: Main server failed to send data back to client server.");
                exit(1);
            }
        }
    }
    std::cout << "The main server sent the result of the transaction to the client." << std::endl;
}



std::map<int, std::string> receiveTransactionsFromServer(struct sockaddr_in& server_addr, const std::string& server_name, int server_sockfd_UDP) {
    std::map<int, std::string> transactions;  // key=serial_number, value="sender receiver amount"

    char buffer[1024] = {0};
    socklen_t addr_len = sizeof(server_addr);

    size_t bytes_received = recvfrom(server_sockfd_UDP, buffer, sizeof(buffer), 0, (struct sockaddr*)&server_addr, &addr_len);

    if(bytes_received < 0) {
        perror(("Failed to receive data from " + server_name).c_str());
        return transactions;
    }

    std::string received_data(buffer);
    
    std::istringstream iss(received_data);
    std::string count_line;

    // read the first line to get transaction count
    if(!getline(iss, count_line)) {
        std::cout << "No data received from " << server_name << std::endl;
        return transactions;
    }
    
    int transaction_count = stoi(count_line);
    
    if(transaction_count == 0) {
        std::cout << server_name << " sent empty transaction list" << std::endl;
        return transactions;
    }
    
    // read each transaction and store it in the map
    std::string transaction_line;
    int parsed_count = 0;
    
    while(getline(iss, transaction_line) && !transaction_line.empty()) {
        // parse transaction: "serial sender receiver amount"
        std::istringstream line_stream(transaction_line);
        std::string serial_str, sender, receiver, amount;
        
        if(line_stream >> serial_str >> sender >> receiver >> amount) {
            int serial_number = stoi(serial_str);
            
            // combine sender receiver amount into value
            std::string transaction_value = sender + " " + receiver + " " + amount;
            
            // store in map (key=serial_number, value="sender receiver amount")
            transactions[serial_number] = transaction_value;
            
            parsed_count++;
        }
    }

    return transactions;
}


// save the sorted transactions to txchain.txt
void saveToTxChainFile(const std::map<int, std::string>& sorted_transactions) {
    std::ofstream my_file("txchain.txt");
    if(!my_file.is_open()) {
        std::cout << "ERROR: Unable to create txchain.txt file" << std::endl;
        return;
    }
    
    if(sorted_transactions.empty()) {
        my_file << "No transactions found in the blockchain." << std::endl;
        std::cout << "Created empty txchain.txt file" << std::endl;
    } else {
        // map is already sorted by key (serial_number)
        for(const auto& pair : sorted_transactions) {
            int serial_number = pair.first;
            std::string transaction_data = pair.second;  // "sender receiver amount"

            // write in format: "serial sender receiver amount"
            my_file << serial_number << " " << transaction_data << "\n";
        }

        //std::cout << "Successfully wrote " << sorted_transactions.size() << " transactions to txchain.txt" << std::endl;
    }
    
    my_file.close();
}


// monitor_txchain_run: handle the request from monitor to get sorted transactions and save them in ordered to txchain.txt
void monitor_txchain_run(){
    char input_from_monitor[1024] = {0};
    char messa_send_monitor[1024] = {0};
    char send_to_servers_ABC[1024] = {0};

    socklen_t addr_monitor_len = SOCKADDR_IN_SIZE;
    if((sockTCPMonitor_child = accept(sockTCPMonitor, reinterpret_cast<sockaddr*>(&addr_monitor), &addr_monitor_len)) < 0){
        perror("failed accept in main_monitor");
        exit(1);
   }

    size_t n = read(sockTCPClient_child, input_from_monitor, 1024);
    if (n < 0){
        perror("Failed: Main server cannot read from monitor");
        exit(1);
    }

    std::cout << "The main server received a sorted list request from the monitor using TCP over port " << MONITOR_PORT_TCP << "." << std::endl;

    std::string input_from_monitor_str(input_from_monitor);
    strcpy(send_to_servers_ABC, input_from_monitor_str.c_str());

    connect_main_backendserver();

    if(sendto(sockudp_backend, send_to_servers_ABC, sizeof(send_to_servers_ABC), 0, (struct sockaddr*)&addr_A, sizeof(addr_A)) < 0) {
        perror("Main failed to send txchian request to A");
        exit(1);
    }
    std::cout << "The main server sent a request to server A." << std::endl;
    
    if(sendto(sockudp_backend, send_to_servers_ABC, sizeof(send_to_servers_ABC), 0, (struct sockaddr*)&addr_B, sizeof(addr_B)) < 0) {
        perror("Main failed to send txchian request to B");
        exit(1);
    }
    std::cout << "The main server sent a request to server B." << std::endl;

    
    if(sendto(sockudp_backend, send_to_servers_ABC, sizeof(send_to_servers_ABC), 0, (struct sockaddr*)&addr_C, sizeof(addr_C)) < 0) {
        perror("Main failed to send txchian request to C");
        exit(1);
    }

    std::cout << "The main server sent a request to server C." << std::endl;
    
    std::map<int, std::string> txA = receiveTransactionsFromServer(addr_A, "Server A", sockudp_backend);
    std::cout << "The main server received transactions from Server A using UDP over port " << MAIN_PORT_UDP << std::endl;

    std::map<int, std::string> txB = receiveTransactionsFromServer(addr_B, "Server B", sockudp_backend);
    std::cout << "The main server received transactions from Server B using UDP over port " << MAIN_PORT_UDP << std::endl;

    std::map<int, std::string> txC = receiveTransactionsFromServer(addr_C, "Server C", sockudp_backend);
    std::cout << "The main server received transactions from Server C using UDP over port " << MAIN_PORT_UDP << std::endl;

    // combine transactions from all servers into a single map
    std::map<int, std::string> all_transactions;

    // Merge Server A's transactions
    for(const auto& pair : txA) {
        all_transactions[pair.first] = pair.second;
    }

    // Merge Server B's transactions
    for(const auto& pair : txB) {
        all_transactions[pair.first] = pair.second;
    }

    // Merge Server C's transactions
    for(const auto& pair : txC) {
        all_transactions[pair.first] = pair.second;
    }

    // Save the sorted transactions to txchain.txt
    saveToTxChainFile(all_transactions);

    // Send the sorted transactions back to the monitor
    std::string response = "successful";
    strcpy(messa_send_monitor, response.c_str());

    if(send(sockTCPMonitor_child, messa_send_monitor, strlen(messa_send_monitor), 0) == -1) {
        perror("Main failed to send sorted transactions to monitor");
        exit(1);
    }
    
    std::cout << "The main server sent the sorted transactions to the monitor." << std::endl;
}

void client_operation(){
    char send_to_servers_ABC[1024] = {0};
    char input_from_client[1024]   = {0};

    socklen_t addr_client_len = SOCKADDR_IN_SIZE;
    if((sockTCPClient_child = accept(sockTCPClient, reinterpret_cast<sockaddr*>(&addr_client), &addr_client_len)) < 0){
        perror("failed accept in main_client");
        exit(1);
   }
  

    size_t n = read(sockTCPClient_child, input_from_client, 1024);
    if (n < 0){
        perror("Failed: Main server cannot read from client");
        exit(1);
    }


    std::vector<std::string> temp_input = split_by_space(std::string(input_from_client));
  

    connect_main_backendserver();

    if (temp_input.size() == 1){

        strcpy(send_to_servers_ABC, temp_input[0].c_str());
        //std::cout << temp_input[0] << std::endl;
        //std::cout << send_to_servers_ABC << std::endl;

        std::cout<<"The main server received input="<< send_to_servers_ABC << " from the client using TCP over "<<CLIENT_PORT_TCP<<std::endl;
        CHECK_WALLET(send_to_servers_ABC);
    }else if (temp_input.size() == 3) {
        std::string transaction_string(input_from_client);
        //std::cout<< "transaction_string: "<<transaction_string << std::endl;
        strcpy(send_to_servers_ABC, transaction_string.c_str());
        //std::cout<< "send_to_servers_ABC: "<<send_to_servers_ABC<<std::endl;
        transaction(temp_input, send_to_servers_ABC);
    }
}


int main(){
    setup_socket_Client_TCP();

    setup_socket_monitor_TCP();

    setup_socket_udp();

    std::cout << "The main server is up and running." << std::endl;

    while(1){
        client_operation();

        client_operation();

        monitor_txchain_run();
    }

    // Close all sockets
    close(sockTCPClient);
    close(sockTCPMonitor);
    close(sockudp_backend);
    return 0;
}





