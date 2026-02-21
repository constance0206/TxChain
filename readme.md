# Project：Distributed Blockchain Network Implementation: TxChain Cryptocurrency Transaction Platform
## Course Name: EE450
## Students’s Name: wenwen zhang
## USC student ID: 3780511681
## Email: wzhang47@usc.edu
## program summary: 
This project implements a distributed transaction system with one main server **serverM**, three back-end servers **A / B / C**,  a **client**, and a **monitor**.  
It supports transaction execution, balance queries and printing
the whole blockchain, using **TCP** (client ↔ serverM), **TCP** (monitor ↔ serverM)and  **UDP** (serverM ↔ A/B/C). The system offers two selectable encryption schemes (both are applied to the username and amount fields): Shift-by-3 and Caesar Cipher with Multiple Shifts.

## Code Files and Their Functions
### Core Server Files

serverM.cpp - Main Server that receives client requests, coordinates with backend servers A, B, and C, handles transaction logic and wallet balance calculations

serverA.cpp - Backend Server A that stores and manages a portion of blockchain transaction data, provides encryption/decryption functionality

serverB.cpp - Backend Server B that stores and manages a portion of blockchain transaction data, provides encryption/decryption functionality

serverC.cpp - Backend Server C that stores and manages a portion of blockchain transaction data, provides encryption/decryption functionality

### Client and Utility Files

client.cpp - Client program that sends transaction requests and balance queries to the main server

monitor.cpp - Monitoring program used to monitor and display transaction activities in the network

### Encryption Module Files

crypto.h - Encryption algorithm header file that declares encryption and decryption function interfaces

crypto.cpp - Encryption algorithm implementation file containing Shift-3 encryption and Enhanced Caesar Cipher with Multiple Offsets

### Build Configuration

Makefile - Compilation configuration file supporting normal compilation (make) and enhanced encryption compilation (make extra)


## instructions:
### How TA can test the extra credit

1. **Build the two versions**

   ```bash
   make         # builds the default shift-by-3 cipher
   make extra   # builds the multi-shift cipher
   ```

2. **Encryption Options**

The system supports **two alternative ciphers** (both applied to the *username* and *amount* fields):

| Cipher | How to Compile | Description |
| ------ | -------------- | ----------- |
| **Shift-by-3**<br/>(required by the professor) | ```make``` | Classic Caesar cipher (+3). Implemented in **`crypto_caesar.cpp`**. |
| **Caesar Cipher with Multiple Shifts** | ```make extra``` | Extra-credit algorithm that uses the key **[3, 7, 2, 5]** — essentially a numeric Vigenère cipher. |

> **For stronger security:** you could swap the fixed key for a one-time password (OTP) and regenerate it for every message.  
> For grading, though, the key is **[3, 7, 2, 5]** so the TA can reproduce the results. 
> My program **does not provide a stand-alone “encrypt these files for me” mode**;
instead, each server reads whatever is inside the block files, **decrypts it on
the fly**, and then re-encrypts any new transactions it appends.  
 Therefore, please use the encrypted block.txt to test,

I encrypted block1.txt~block3.txt using the multi-shift cipher. Here is the result:

```text
1 Racheal John 45       -> 1 Uhemhhn Mvjs 72
2 Rishil Alice 30       -> 2 Upumls Dskhh 67  
3 Oliver Rachit 94      -> 3 Rskahy Uhemla 21
4 Ben Victor 85         -> 4 Elp Ypeyry 12
5 Chinmay Oliver 129    -> 5 Fokspha Rskahy 491
6 Racheal Alice 49      -> 6 Uhemhhn Dskhh 76
7 Martin Luke 25        -> 7 Phtylu Obmj 52
8 Rishil Chinmay 10     -> 8 Upumls Fokspha 47
9 Ali Luke 155          -> 9 Dsk Obmj 427
```

Please copy the encrypted lines into the appropriate block*.txt files as-is, rather than running the executables to recreate the ciphertext yourself.

Please run the programs in the following order: ./client, ./client, and then ./monitor.
It’s best to provide the correct number of input arguments(Even though I’ve added boundary checks).
If you accidentally run a command with an invalid parameter (e.g., ./client mary100),
there might be unexpected behavior or zombie processes.
If the system freezes or hangs, it’s recommended to terminate all servers,
run make clean, and then make to rebuild everything.


## Message Exchange Formats
### Check Wallet:
```text
client: ./client username
client -> serverM: username
serverM -> A,B,C: username
A,B,C ->: serverM: (i)balance in X, X  = {A,B,C} if username is in the network
                   (ii)INT_MIN, if username is not in the network
serverM -> client: (i)username, total_balance
                   (ii) Negative
```
### Transaction:
```text
client: ./client sender receiver amount
client -> serverM: sender + receiver + amount
serverM -> A,B,C: sender + receiver + amount
A,B,C -> M: tag in X + X_highest_serial + X_balance, X  = {A,B,C}, tag = {NONE, SENDER, RECEIVER, BOTH}
serverM -> A,B,C: (i)ERROR ,if someone or both are not in the network, if transcation fail
            (ii)sender + receiver + balance_sender + who_stroe, if transcation success
serverM -> client: (i)WHO is not in the network, if someone or both are not in the network
             (ii)sender + receiver + balance_sender, if sender doesn't have sufficient amount
A,B,C -> serverM: balance_sender in X, X  = {A,B,C}
serverM -> client: total balance of sender
```

### Monitor:
```text
monitor: ./monitor TXLIST
monitor -> serverM: TXLIST
serverM -> A,B,C: TXLIST
A,B,C -> serverM: for each serverX, X = {A,B,C}, it sends such message to main: {serial number + sender + receiver + amount + \n + serial number + sender + receiver +amount + \n + serial numeber + .....}, include all transacaiton list saved in serverX.

```

## references:
- USC CSCI. *Sample C++ TCP Client Code*.  
  Provided via EE450 
  URL: *(internal course site, no public link)*  
- USC CSCI. *Sample C++ TCP Server Code*.  
  Provided via EE450
  URL: *(internal course site, no public link)* 
- USC CSCI. *Sample C++ UDP Client Code*.  
  Provided via EE450
  URL: *(internal course site, no public link)* 
- USC CSCI. *Sample C++ UDP Server Code*.  
  Provided via EE450
  URL: *(internal course site, no public link)* 