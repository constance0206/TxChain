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
#include <vector>
#include <iostream>
#include <string>
#include <fstream>
#include <unordered_map>
#include <map>
#include <array>
#include <cstddef> 
#include <climits>
#include "crypto.h"


#define LOCALHOST            "127.0.0.1"
#define C_SERVER_PORT    23681   // 23000 + 681
int sockudp_c = -1;

char message_receive_from_main[1024] = {0};
char message_send_to_main[1024] = {0};

struct sockaddr_in serv_addr_C{};
struct sockaddr_in main_addr{};
socklen_t addr_len = sizeof(serv_addr_C);

std::unordered_map<std::string,int> transfer_amount;           // sender    --- negative amount
std::unordered_map<std::string,int> receive_amount;            // receiver  --- positive amount
std::map<int, std::array<std::string,3>> ordered_transactions; // in ordder --- {serial number, {sender, receiver, amout}}

// 这部分写在文件开头，main函数之前
std::string decrypt(const std::string& encrypted_data) {
#ifdef USE_EXTRA_CRYPTO
    return extra_decrypt(encrypted_data);
#else
    return shift_decrypt(encrypted_data);
#endif
}

// 根据编译选项选择加密函数
std::string encrypt(const std::string& data) {
#ifdef USE_EXTRA_CRYPTO
    return extra_encrypt(data);
#else
    return shift_encrypt(data);
#endif
}


void serverC_udp_run(){

    if ((sockudp_c = socket(AF_INET, SOCK_DGRAM, 0)) < 0){
        perror("socket creation falied in server C");
        exit(1);
    }

    serv_addr_C.sin_family = AF_INET;
    serv_addr_C.sin_addr.s_addr = inet_addr(LOCALHOST);  
    serv_addr_C.sin_port = htons(C_SERVER_PORT);

    if (bind(sockudp_c, (const struct sockaddr *)&serv_addr_C, sizeof(serv_addr_C)) < 0){
        perror("bind falied in C_main");
        exit(1);
    }

    std::cout << "	The Server C is up and running using UDP on port "<< C_SERVER_PORT << std::endl;
}

inline void accumulate(std::unordered_map<std::string,int>& mp,const std::string& key, int delta){
    if (mp.find(key) == mp.end()) {
        mp[key] = delta;
    } else {
        mp[key] += delta;
    }
}

/*
char encryptChar(char c) {
    // capital letters A-Z
    if (c >= 'A' && c <= 'Z') {
        return ((c - 'A' + 3) % 26) + 'A';
    }
    // small characters a-z
    else if (c >= 'a' && c <= 'z') {
        return ((c - 'a' + 3) % 26) + 'a';
    }
    // numbers 0-9
    else if (c >= '0' && c <= '9') {
        return ((c - '0' + 3) % 10) + '0';
    }
    // special characters, no encryption
    else {
        return c;
    }
}


char decryptChar(char c) {
    // capital letters A-Z
    if (c >= 'A' && c <= 'Z') {
        return ((c - 'A' - 3 + 26) % 26) + 'A';
    }
    // small characters a-z
    else if (c >= 'a' && c <= 'z') {
        return ((c - 'a' - 3 + 26) % 26) + 'a';
    }
    // numbers 0-9
    else if (c >= '0' && c <= '9') {
        return ((c - '0' - 3 + 10) % 10) + '0';
    }
    // special characters, no decryption
    else {
        return c;
    }
}

// encrypt string
std::string encrypt(const std::string& plaintext) {
    std::string ciphertext = "";
    for (char c : plaintext) {
        ciphertext += encryptChar(c);
    }
    return ciphertext;
}

// decrypt string
std::string decrypt(const std::string& ciphertext) {
    std::string plaintext = "";
    for (char c : ciphertext) {
        plaintext += decryptChar(c);
    }
    return plaintext;
}
*/

bool load_block_txt(const std::string& filename)
{
    std::ifstream in(filename);
    if (!in.is_open()) {
        std::perror(("Failed to open " + filename).c_str());
        return false;
    }

    std::string line;
    while (std::getline(in, line))
    {
        if (line.empty()) continue;                                                 // skip the empty row

        std::istringstream iss(line);
        std::string serial_char, sender_enc, recv_enc, amt_enc;
        if (!(iss >> serial_char >> sender_enc >> recv_enc >> amt_enc)) {
            std::cerr << "Malformed line ― skipped: " << line << '\n';
            continue;
        }

        int serial = std::stoi(serial_char);            
        std::string sender = decrypt(sender_enc);      
        std::string receiver = decrypt(recv_enc);
        int amount = std::stoi(decrypt(amt_enc));      

        accumulate(transfer_amount, sender, -amount);   
        accumulate(receive_amount , receiver,  amount); 


        std::array<std::string, 3> tx = {{sender, receiver, std::to_string(amount)}};
        ordered_transactions[serial] = tx;
    }
    return true;
}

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

int calculate_balance(const std::string& user) {
    //std::cout<<user<<std::endl;
    bool exists_in_receive = receive_amount.count(user);
    //std::cout << "exists_in_receive: " << exists_in_receive << std::endl;
    bool exists_in_transfer = transfer_amount.count(user);
    
    
    // if the user does not exist in both maps, return -1
    if (!exists_in_receive && !exists_in_transfer) {
        return INT_MIN;  // Use INT_MIN to indicate user not found
    }
    
    int rec = exists_in_receive ? receive_amount.at(user) : 0;
    
    int trans = exists_in_transfer ? transfer_amount.at(user) : 0;
    
    
    return rec + trans;
}

void handleTransactionRequest(const std::vector<std::string>& temp_vect) {
    // == 1) check if two people are in the network or not
    const std::string& transferer = temp_vect[0];
    const std::string& receiver = temp_vect[1];

    /* Get the transaction amount 
    int amount = 0;
    try {
        amount = std::stoi(temp_vect[2]);
    } catch (const std::exception& e) {
        std::cerr << "Invalid amount format: " << temp_vect[2] << std::endl;
        return;
    }
    */


    enum class Presence { NONE, TRANSFERER_ONLY, RECEIVER_ONLY, BOTH };
    
    auto checkPresence = [&](const std::string& user) -> bool {
        return transfer_amount.count(user) || receive_amount.count(user);
    };
    
    bool inT = checkPresence(transferer);
    bool inR = checkPresence(receiver);
    
    Presence presence = Presence::NONE;                                     //set none as default
    if (inT && inR)        presence = Presence::BOTH;                       //if two people are in, change to BOTH
    else if (inT)          presence = Presence::TRANSFERER_ONLY;
    else if (inR)          presence = Presence::RECEIVER_ONLY;
    
    // == 2) compute balance of sender & highest serial ==
    int balanceT = 0;
    if (presence == Presence::BOTH) {
        balanceT = calculate_balance(transferer);
    }

    // void visit empty ordered_transactions
    if (ordered_transactions.empty()) {
        std::cerr << "No transactions available" << std::endl;
        return;
    }
    int highestSerial = ordered_transactions.rbegin()->first;
    
    // == 3) reply the result about if they both have the txchains account or not
    std::string tag;
    switch (presence) {
        case Presence::BOTH:              tag = "BOTH";        break;           // if presence == Presence::BOTH
        case Presence::TRANSFERER_ONLY:   tag = "TRANSFERER";  break;
        case Presence::RECEIVER_ONLY:     tag = "RECEIVER";    break;
        case Presence::NONE:              tag = "NONE";        break;
    }
    
    std::string firstReply = tag + " "
                           + std::to_string(highestSerial) + " "
                           + std::to_string(balanceT);
                           
    
    strcpy(message_send_to_main, firstReply.c_str());
    //std::cout << "firstReply: " << firstReply << std::endl;
    
    // send to main, result of checking the txchains account
    if (sendto(sockudp_c, message_send_to_main, strlen(message_send_to_main), 0, (struct sockaddr*)&main_addr, sizeof(main_addr)) == -1) {
        perror("ServerC cannot send message to main server");
        exit(1);
    }

    std::cout << "The ServerC finished sending the response to the Main Server." << std::endl;

    memset(message_send_to_main, 0, sizeof(message_send_to_main));                                      // clear the send buffer after completeing send

    // receive feedback from main, it is successful transcation or not{(i)no txchain account, (ii)no sufficent txchain
    memset(message_receive_from_main, 0, sizeof(message_receive_from_main));                            // clear the receive buffer before receiving message
    
    socklen_t main_addr_len = sizeof(main_addr);
    if (recvfrom(sockudp_c, message_receive_from_main, sizeof(message_receive_from_main), 0, (sockaddr*)&main_addr, &main_addr_len) == -1) {
        perror("ServerC cannot receive feedback from main");
        exit(1);
    }
    
    if (std::string(message_receive_from_main) != "ERROR") {
        std::vector<std::string> Snum_sender_recc_amount = split_by_space(message_receive_from_main);
        //sender + " " + receiver + " " + std::to_string(transfer_amount) + " " + std::to_string(final_serial_num) + " " + server_code;
        std::string sender = Snum_sender_recc_amount.at(0);
        std::string rece = Snum_sender_recc_amount.at(1);
        std::string store_amount = Snum_sender_recc_amount.at(2);
        std::string serial_num = Snum_sender_recc_amount.at(3);
        std::string who_store = Snum_sender_recc_amount.at(4);

        // if randomizer chose server C to store the transaction file
        if (who_store == "C_STORE") {
           
            std::string store_in_file = serial_num + " " + encrypt(sender) + " " + encrypt(rece) + " " + encrypt(store_amount) + "\n";
            std::ofstream file_out("block3.txt", std::ios::app); 
            if (file_out.is_open()) {
                file_out << store_in_file;
                file_out.close();
            } else {
                std::cout << "ERROR: Could not open text file to append to." << std::endl;
                exit(1);
            }

            int recent_amount = std::stoi(store_amount);
            int new_serial = std::stoi(serial_num);

            // step 1: update transfer_amount
            if(transfer_amount.count(sender) <= 0){                // sender is not in map
                transfer_amount[sender] = (-1) * recent_amount;    // add new user, record negative amount
            } else {  // sender is already in map
                transfer_amount[sender] -= recent_amount;          // subtract transfer amount from existing balance
            }

            // step 2: update receive_amount (receiver)
            if(receive_amount.count(rece) <= 0){                   // receiver is not in map
                receive_amount[rece] = recent_amount;              // add new user, record positive amount
            } else {  // receiver is already in map
                receive_amount[rece] += recent_amount;             // add income amount to existing balance
            }

            // step 3: update transaction records
            ordered_transactions[new_serial] = {sender, rece, store_amount};
        }


        int balance_from_C = calculate_balance(sender);                 //100
        //std::cout << "balance from C: " << balance_from_C << std::endl;
        std::string temp_balance_from_C = std::to_string(balance_from_C);         //100
        strcpy(message_send_to_main, temp_balance_from_C.c_str());      //100\0

        if(sendto(sockudp_c, message_send_to_main, strlen(message_send_to_main), 0, (struct sockaddr *)&main_addr, sizeof(main_addr)) == -1){
            perror("ERROR: Server C failed to send data to the main server");
            exit(1);
        }
    }
}

void monitor_backserver_run(){

    memset(message_send_to_main, 0, sizeof(message_send_to_main)); // clear the send buffer before sending message

     // check if there are any transactions to send
    if(ordered_transactions.empty()) {
        // if there are no transactions, send an empty message
        std::string empty_message = "0\n";
        if(sendto(sockudp_c, empty_message.c_str(), empty_message.length(), 0, (struct sockaddr *)&main_addr, sizeof(main_addr)) == -1){
            perror("ERROR: Server C failed to send empty response to main server");
            exit(1);
        }
        return;
    }
    std::string all_transactions = "";
    // prepare the transaction list to send to main server
    for(auto iter = ordered_transactions.begin(); iter != ordered_transactions.end(); iter++){

        int serial = iter->first;                     // serial number
        std::string sender = iter->second[0];         // sender
        std::string receiver = iter->second[1];       // receiver
        std::string amount = iter->second[2];         // amount

        all_transactions += std::to_string(serial) + " " + sender + " " + receiver + " " + amount + "\n";

        //std::cout << "Prepared transaction: " << serial << " " << sender << " " << receiver << " " << amount << std::endl;
    }
    
    std::string final_tran_lists = std::to_string(ordered_transactions.size()) + "\n" + all_transactions;
    strcpy(message_send_to_main, final_tran_lists.c_str());

    // send the transaction list to main server
    if(sendto(sockudp_c,  message_send_to_main, strlen(message_send_to_main), 0, (struct sockaddr *)&main_addr, sizeof(main_addr)) == -1){
        perror("C failed to send transactions to main server");
        exit(1);
    }

    std::cout << "The ServerC finished sending the response to the Main Server." << std::endl;
}



int main(int argc, char* argv[]){
    serverC_udp_run();
    load_block_txt("block3.txt");


    while (true) {
        socklen_t main_addr_len = sizeof(main_addr);
        memset(message_receive_from_main, 0, sizeof(message_receive_from_main));

        int n = recvfrom(sockudp_c, message_receive_from_main, sizeof(message_receive_from_main),0, (struct sockaddr *) &main_addr,&main_addr_len);
        if (n < 0){
            perror("serverC cannot receive message from Main");
            exit(1);
        }

        std::cout<<"The ServerC received a request from the Main Server."<<std::endl;

        //std::cout << "Received message: " << message_receive_from_main << std::endl;
        std::string monitor_check = std::string(message_receive_from_main);
        //std::cout << "Monitor check: " << monitor_check << std::endl;
        std::vector<std::string> temp_input = split_by_space(message_receive_from_main);


// ---------------------------  check the wallet -------------------------------
        //check the balance: length of input = 1 and input is not TXLIST
        if ((temp_input.size() == 1) && (monitor_check != "TXLIST")){
            int balance = calculate_balance(message_receive_from_main);        //100
            //std::cout << "balance from C: " << balance << std::endl;
            std::string string_balance= std::to_string(balance);               //100
            strcpy(message_send_to_main, string_balance.c_str());              //100\0
            
            if(sendto(sockudp_c, message_send_to_main, strlen(message_send_to_main), 0, (struct sockaddr *)&main_addr, sizeof(main_addr)) == -1){
                perror("C cannot send balance to main");
                exit(1);
            }

            std::cout<<"The ServerC finished sending the response to the Main Server. "<<std::endl;

            memset(message_send_to_main, 0, sizeof(message_send_to_main));
        }

// ---------------------------  transactions -------------------------------
        else if(temp_input.size() == 3){
            handleTransactionRequest(temp_input);
        }

// ---------------------------  monitor, input is "TXLIST" -------------------------------
        else{
            monitor_backserver_run();
        }
    }
    close(sockudp_c);
    return 0;
}


