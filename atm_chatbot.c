#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MAX_USERS 100
#define MAX_ATTEMPTS 3
#define MAX_HISTORY 10
#define XOR_KEY 'S'

typedef struct {
    char type[20];
    float amount;
    char partner[20];
    char timestamp[30];
} Transaction;

typedef struct {
    char cardNumber[20];
    char obfuscatedPin[20];
    float balance;
    Transaction history[MAX_HISTORY];
    int transactionCount;
} User;

User users[MAX_USERS];
int userCount = 0;

void loadUsers();
void saveUsers();
void loadUserHistory(User* user);
void saveUserHistory(const User* user);
int authenticateUser(const char* cardNumber);
void chatbotUI(User* currentUser);
void saveTransaction(User* user, const char* type, float amount, const char* partner);
void showHistory(const User* user);
void changePIN(User* user);
void chatbotPrint(const char* message);
void safe_gets(char* buffer, int size);
void transform_pin(const char* input, char* output, int size);

int main() {
    char cardNumber[20];
    int userIndex;

    loadUsers();

    chatbotPrint("Welcome to Smart ATM Chatbot!");
    printf("\nEnter your card number: ");
    safe_gets(cardNumber, sizeof(cardNumber));

    userIndex = authenticateUser(cardNumber);

    if (userIndex == -1) {
        chatbotPrint("Access denied. Exiting...");
        return 0;
    }

    User* currentUser = &users[userIndex];
    loadUserHistory(currentUser);

    chatbotUI(currentUser);

    saveUsers();
    saveUserHistory(currentUser);

    chatbotPrint("Thank you for using Smart ATM. Have a great day!");
    return 0;
}

void transform_pin(const char* input, char* output, int size) {
    for (int i = 0; i < size; ++i) {
        if (input[i] == '\0') {
            output[i] = '\0';
            break;
        }
        output[i] = input[i] ^ XOR_KEY;
    }
    output[size - 1] = '\0';
}

void loadUsers() {
    FILE* file = fopen("auth.csv", "r");
    if (!file) {
        chatbotPrint("auth.csv not found. Please create it to store user data.");
        return;
    }
    char line[200];
    while (fgets(line, sizeof(line), file) && userCount < MAX_USERS) {
        sscanf(line, "%19[^,],%19[^,],%f",
               users[userCount].cardNumber,
               users[userCount].obfuscatedPin,
               &users[userCount].balance);
        users[userCount].transactionCount = 0;
        userCount++;
    }
    fclose(file);
}

void saveUsers() {
    FILE* file = fopen("auth.csv", "w");
    if (!file) {
        chatbotPrint("Failed to save user data.");
        return;
    }
    for (int i = 0; i < userCount; i++) {
        fprintf(file, "%s,%s,%.2f\n", users[i].cardNumber, users[i].obfuscatedPin, users[i].balance);
    }
    fclose(file);
}

void loadUserHistory(User* user) {
    char filename[50];
    snprintf(filename, sizeof(filename), "%s_history.txt", user->cardNumber);

    FILE* file = fopen(filename, "r");
    if (!file) return;

    char line[200];
    while (fgets(line, sizeof(line), file) && user->transactionCount < MAX_HISTORY) {
        Transaction* t = &user->history[user->transactionCount];
        sscanf(line, "%29[^|]|%19[^|]|%f|%19[^\n]",
               t->timestamp, t->type, &t->amount, t->partner);
        user->transactionCount++;
    }
    fclose(file);
}

void saveUserHistory(const User* user) {
    char filename[50];
    snprintf(filename, sizeof(filename), "%s_history.txt", user->cardNumber);

    FILE* file = fopen(filename, "w");
    if (!file) {
        chatbotPrint("Failed to save transaction history.");
        return;
    }
    int start = user->transactionCount > MAX_HISTORY ? user->transactionCount - MAX_HISTORY : 0;
    for (int i = start; i < user->transactionCount; i++) {
        const Transaction* t = &user->history[i % MAX_HISTORY];
        fprintf(file, "%s | %s | %.2f | %s\n", t->timestamp, t->type, t->amount, t->partner);
    }
    fclose(file);
}

int authenticateUser(const char* cardNumber) {
    for (int i = 0; i < userCount; i++) {
        if (strcmp(users[i].cardNumber, cardNumber) == 0) {
            int attempts = 0;
            while (attempts < MAX_ATTEMPTS) {
                char inputPIN[20];
                char transformedInput[20];

                printf("Enter PIN: ");
                safe_gets(inputPIN, sizeof(inputPIN));

                transform_pin(inputPIN, transformedInput, sizeof(transformedInput));

                if (strcmp(users[i].obfuscatedPin, transformedInput) == 0) {
                    return i;
                }
                chatbotPrint("Incorrect PIN. Try again.");
                attempts++;
            }
            return -1;
        }
    }
    chatbotPrint("Card number not found.");
    return -1;
}

void chatbotUI(User* currentUser) {
    char command[100];
    chatbotPrint("How can I help you? Try 'balance', 'withdraw <amount>', 'deposit <amount>', 'transfer <amount> to <card>', 'history', 'change pin', or 'exit'.");

    while (1) {
        printf("\nYou: ");
        safe_gets(command, sizeof(command));

        char* token = strtok(command, " ");
        if (token == NULL) continue;

        if (strcmp(token, "balance") == 0) {
            printf("[ATM Chatbot]: Your balance is: ₹%.2f\n", currentUser->balance);
        }
        else if (strcmp(token, "withdraw") == 0) {
            char* amountStr = strtok(NULL, " ");
            if (amountStr) {
                float amount = atof(amountStr);
                if (amount <= 0) {
                     chatbotPrint("Withdrawal amount must be positive.");
                } else if (amount > currentUser->balance) {
                    chatbotPrint("Insufficient balance.");
                } else {
                    currentUser->balance -= amount;
                    saveTransaction(currentUser, "Withdrawal", amount, "-");
                    printf("[ATM Chatbot]: Withdrawn ₹%.2f successfully.\n", amount);
                }
            } else {
                chatbotPrint("Please specify an amount. Example: withdraw 500");
            }
        }
        else if (strcmp(token, "deposit") == 0) {
             char* amountStr = strtok(NULL, " ");
            if (amountStr) {
                float amount = atof(amountStr);
                 if (amount <= 0) {
                     chatbotPrint("Deposit amount must be positive.");
                } else {
                    currentUser->balance += amount;
                    saveTransaction(currentUser, "Deposit", amount, "-");
                    printf("[ATM Chatbot]: Deposited ₹%.2f successfully.\n", amount);
                }
            } else {
                chatbotPrint("Please specify an amount. Example: deposit 1000");
            }
        }
        else if (strcmp(token, "transfer") == 0) {
            char* amountStr = strtok(NULL, " ");
            strtok(NULL, " ");
            char* card = strtok(NULL, " ");

            if (amountStr && card) {
                float amount = atof(amountStr);
                int recipientIdx = -1;
                for (int i = 0; i < userCount; i++) {
                    if (strcmp(users[i].cardNumber, card) == 0) {
                        recipientIdx = i;
                        break;
                    }
                }
                if (recipientIdx == -1) {
                    chatbotPrint("Recipient card number not found.");
                } else if (amount <= 0) {
                    chatbotPrint("Transfer amount must be positive.");
                } else if (amount > currentUser->balance) {
                    chatbotPrint("Insufficient balance for transfer.");
                } else {
                    currentUser->balance -= amount;
                    users[recipientIdx].balance += amount;
                    saveTransaction(currentUser, "Transfer Out", amount, card);
                    saveTransaction(&users[recipientIdx], "Transfer In", amount, currentUser->cardNumber);
                    printf("[ATM Chatbot]: Transferred ₹%.2f to %s.\n", amount, card);
                }
            } else {
                 chatbotPrint("Please use correct format: transfer <amount> to <card>");
            }
        }
        else if (strcmp(token, "history") == 0) {
            showHistory(currentUser);
        }
        else if (strcmp(token, "change") == 0) {
            char* next_token = strtok(NULL, " ");
            if (next_token && strcmp(next_token, "pin") == 0) {
                changePIN(currentUser);
            } else {
                chatbotPrint("Did you mean 'change pin'?");
            }
        }
        else if (strcmp(token, "exit") == 0) {
            chatbotPrint("Logging out...");
            break;
        }
        else {
            chatbotPrint("Sorry, I didn't understand that command.");
        }
    }
}

// THIS IS THE MISSING FUNCTION
void saveTransaction(User* user, const char* type, float amount, const char* partner) {
    time_t now = time(NULL);
    struct tm* t = localtime(&now);
    char timeStr[30];
    strftime(timeStr, sizeof(timeStr), "%Y-%m-%d %H:%M:%S", t);

    int index = user->transactionCount % MAX_HISTORY;
    Transaction* new_t = &user->history[index];

    strcpy(new_t->type, type);
    new_t->amount = amount;
    strcpy(new_t->partner, partner);
    strcpy(new_t->timestamp, timeStr);

    user->transactionCount++;
}

void showHistory(const User* user) {
    printf("\n[ATM Chatbot]: Your Last Transactions:\n");
    if (user->transactionCount == 0) {
        printf("No transactions found.\n");
        return;
    }

    int start = user->transactionCount > MAX_HISTORY ? user->transactionCount - MAX_HISTORY : 0;
    for (int i = start; i < user->transactionCount; i++) {
        const Transaction* t = &user->history[i % MAX_HISTORY];
        printf("%s | %-12s | ₹%-10.2f | Partner: %s\n", t->timestamp, t->type, t->amount, t->partner);
    }
}

void changePIN(User* user) {
    char oldPIN[20], newPIN[20], transformedOldPIN[20];

    printf("Enter current PIN: ");
    safe_gets(oldPIN, sizeof(oldPIN));

    transform_pin(oldPIN, transformedOldPIN, sizeof(transformedOldPIN));

    if (strcmp(user->obfuscatedPin, transformedOldPIN) != 0) {
        chatbotPrint("Incorrect current PIN.");
        return;
    }

    printf("Enter new PIN: ");
    safe_gets(newPIN, sizeof(newPIN));

    transform_pin(newPIN, user->obfuscatedPin, sizeof(user->obfuscatedPin));
    chatbotPrint("PIN changed successfully.");
}

void chatbotPrint(const char* message) {
    printf("\n[ATM Chatbot]: %s\n", message);
}

void safe_gets(char* buffer, int size) {
    fgets(buffer, size, stdin);
    buffer[strcspn(buffer, "\n")] = 0;
}