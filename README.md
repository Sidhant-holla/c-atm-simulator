# C ATM Chatbot Simulator

A simple command-line ATM interface written in C. This project simulates basic banking transactions like checking balance, withdrawing, depositing, and transferring funds through a chatbot-style interface.

> ⚠️ **Disclaimer:** This project is for educational purposes only. The PINs are stored in an obfuscated, not encrypted, format and should not be considered secure. This code should **not** be used in any real-world application.

---

### ## Features

- User authentication via card number and PIN.
- PINs are obfuscated in the data file (not stored as plaintext).
- Each user has their own private transaction history.
- Check account balance, withdraw, deposit, and transfer funds.
- View a list of the last 10 transactions.
- Change account PIN.
- All data is saved to local text files (`auth.csv`, `*_history.txt`).

---

### ## How to Compile and Run

#### 1. Prerequisites

C compiler

#### 2. Setup

Before running, you must create an `auth.csv` file in the same directory. The program **cannot** create users for you. The format is `cardNumber,obfuscatedPin,balance`.

**Example `auth.csv`:**
```csv
1111222233334444,/,./4,5000.75
5555666677778888,5,./8,12340.50