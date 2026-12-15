#include <iostream>
#include <fstream>
#include <string>
#include <cstdlib>
#include <ctime>
#include <cstdint>
#include <cctype>
#include <conio.h>
#include <windows.h>
using namespace std;

const int MAX = 100;
const int LOCK_SECONDS = 60;

struct Entry {
    string site, username, password;
};

string encryptionKey;

// --- MASTER PASSWORD ---

uint64_t hashPassword(const string& password) {
    uint64_t hash = 5381;
    for (unsigned char ch : password)
        hash = hash * 33 + ch;
    return hash;
}

bool setupMasterPassword() {
    string password, confirm;

    cout << "\n--- CREATE MASTER PASSWORD ---\n";
    do {
        cout << "Create password (minimum 6 characters): ";
        cin >> password;
    } while (password.length() < 6);

    do {
        cout << "Confirm password: ";
        cin >> confirm;
        if (password != confirm)
            cout << "Passwords do not match. Try again.\n";
    } while (password != confirm);

    uint64_t savedHash = hashPassword(password);
    ofstream file("master.dat", ios::binary);
    if (!file) {
        cout << "Could not create master.dat\n";
        return false;
    }

    file.write(reinterpret_cast<const char*>(&savedHash), sizeof(savedHash));
    if (!file) {
        cout << "Could not save master password.\n";
        return false;
    }

    encryptionKey = password;
    cout << "Master password created!\n";
    return true;
}

bool login() {
    uint64_t savedHash;
    ifstream file("master.dat", ios::binary);

    if (!file.read(reinterpret_cast<char*>(&savedHash), sizeof(savedHash))) {
        cout << "Master file is missing or damaged.\n";
        return false;
    }
    file.close();

    string password;
    cout << "\n--- SECUREVAULT LOGIN ---\n";

    for (int attempt = 1; attempt <= 3; attempt++) {
        cout << "Enter master password: ";
        cin >> password;

        if (hashPassword(password) == savedHash) {
            encryptionKey = password;
            cout << "Login successful!\n";
            return true;
        }

        cout << "Wrong password. Attempts left: " << 3 - attempt << "\n";
    }

    cout << "Access denied.\n";
    return false;
}

// --- SIMPLE FILE ENCRYPTION ---
// XOR is only an educational demonstration, not strong encryption.

string encryptDecrypt(string text) {
    if (encryptionKey.empty())
        return text;

    for (size_t i = 0; i < text.length(); i++)
        text[i] ^= encryptionKey[i % encryptionKey.length()];

    return text;
}

bool writeString(ofstream& file, string text) {
    text = encryptDecrypt(text);
    uint32_t length = static_cast<uint32_t>(text.length());

    file.write(reinterpret_cast<const char*>(&length), sizeof(length));
    if (length > 0)
        file.write(text.data(), length);

    return file.good();
}

bool readString(ifstream& file, string& text) {
    uint32_t length = 0;
    file.read(reinterpret_cast<char*>(&length), sizeof(length));

    if (!file || length > 4096)
        return false;

    text.resize(length);
    if (length > 0)
        file.read(&text[0], length);

    if (!file)
        return false;

    text = encryptDecrypt(text);
    return true;
}

bool saveVault(Entry vault[], int count) {
    ofstream file("vault.dat", ios::binary | ios::trunc);
    if (!file) {
        cout << "Error: Could not save vault.\n";
        return false;
    }

    int32_t total = count;
    file.write(reinterpret_cast<const char*>(&total), sizeof(total));

    for (int i = 0; i < count; i++) {
        if (!writeString(file, vault[i].site) ||
            !writeString(file, vault[i].username) ||
            !writeString(file, vault[i].password)) {
            cout << "Error writing vault data.\n";
            return false;
        }
    }

    cout << "Vault saved.\n";
    return true;
}

bool loadVault(Entry vault[], int& count) {
    ifstream file("vault.dat", ios::binary);

    if (!file) {
        count = 0;
        cout << "No saved vault found. Starting with an empty vault.\n";
        return true;
    }

    int32_t total = 0;
    file.read(reinterpret_cast<char*>(&total), sizeof(total));

    if (!file || total < 0 || total > MAX) {
        cout << "Vault file is invalid.\n";
        return false;
    }

    for (int i = 0; i < total; i++) {
        if (!readString(file, vault[i].site) ||
            !readString(file, vault[i].username) ||
            !readString(file, vault[i].password)) {
            cout << "Vault data is damaged or the key may be incorrect.\n";
            return false;
        }
    }

    if (file.peek() != EOF) {
        cout << "Unexpected data found in vault file.\n";
        return false;
    }

    count = total;
    cout << "Vault loaded. Accounts: " << count << "\n";
    return true;
}

// --- ACCOUNT FEATURES ---

void addAccount(Entry vault[], int& count) {
    if (count == MAX) {
        cout << "Vault is full.\n";
        return;
    }

    cout << "Website: ";
    cin >> vault[count].site;
    cout << "Username: ";
    cin >> vault[count].username;
    cout << "Password: ";
    cin >> vault[count].password;

    count++;
    saveVault(vault, count);
    cout << "Account added.\n";
}

void viewAccounts(Entry vault[], int count) {
    if (count == 0) {
        cout << "No accounts saved.\n";
        return;
    }

    cout << "\n===== SAVED ACCOUNTS =====\n";
    for (int i = 0; i < count; i++) {
        cout << "\nAccount " << i + 1 << "\n";
        cout << "Website: " << vault[i].site << "\n";
        cout << "Username: " << vault[i].username << "\n";
        cout << "Password: ********\n";
    }
}

int findAccount(Entry vault[], int count, const string& site) {
    for (int i = 0; i < count; i++)
        if (vault[i].site == site)
            return i;
    return -1;
}

void searchAccount(Entry vault[], int count) {
    string site;
    cout << "Enter website to search: ";
    cin >> site;

    int index = findAccount(vault, count, site);
    if (index == -1) {
        cout << "Account not found.\n";
        return;
    }

    cout << "Website: " << vault[index].site << "\n";
    cout << "Username: " << vault[index].username << "\n";
    cout << "Password: ********\n";
}

void showPassword(Entry vault[], int count) {
    if (count == 0) {
        cout << "Vault is empty.\n";
        return;
    }

    cout << "\n--- CHOOSE ACCOUNT ---\n";
    for (int i = 0; i < count; i++)
        cout << i + 1 << ". " << vault[i].site
             << " (" << vault[i].username << ")\n";

    int number;
    cout << "Enter account number: ";
    cin >> number;

    if (cin.fail()) {
        cin.clear();
        cin.ignore(10000, '\n');
        cout << "Please enter a valid number.\n";
        return;
    }

    if (number < 1 || number > count) {
        cout << "Invalid account number.\n";
        return;
    }

    int index = number - 1;
    cout << "\nWebsite: " << vault[index].site << "\n";
    cout << "Username: " << vault[index].username << "\n";
    cout << "Password: " << vault[index].password << "\n";
}

void updateAccount(Entry vault[], int count) {
    string site;
    cout << "Enter website to update: ";
    cin >> site;

    int index = findAccount(vault, count, site);
    if (index == -1) {
        cout << "Account not found.\n";
        return;
    }

    cout << "New username: ";
    cin >> vault[index].username;
    cout << "New password: ";
    cin >> vault[index].password;

    saveVault(vault, count);
    cout << "Account updated.\n";
}

void deleteAccount(Entry vault[], int& count) {
    string site;
    cout << "Enter website to delete: ";
    cin >> site;

    int index = findAccount(vault, count, site);
    if (index == -1) {
        cout << "Account not found.\n";
        return;
    }

    for (int i = index; i < count - 1; i++)
        vault[i] = vault[i + 1];

    count--;
    saveVault(vault, count);
    cout << "Account deleted.\n";
}

// --- PASSWORD TOOLS ---

int passwordStrength(const string& password) {
    int score = 0;
    bool upper = false, lower = false, digit = false, symbol = false;

    if (password.length() >= 8) score += 25;
    if (password.length() >= 12) score += 15;

    for (unsigned char ch : password) {
        if (isupper(ch)) upper = true;
        else if (islower(ch)) lower = true;
        else if (isdigit(ch)) digit = true;
        else symbol = true;
    }

    if (upper) score += 15;
    if (lower) score += 15;
    if (digit) score += 15;
    if (symbol) score += 15;

    return score;
}

string strengthLabel(int score) {
    if (score < 50) return "Weak";
    if (score < 75) return "Medium";
    return "Strong";
}

bool isCommonPassword(const string& password) {
    ifstream file("common.txt");
    if (!file)
        return false;

    string common;
    while (getline(file, common)) {
        if (!common.empty() && common.back() == '\r')
            common.pop_back();

        if (password == common)
            return true;
    }
    return false;
}

void passwordGenerator() {
    int length;
    char numbers, symbols;

    cout << "Password length (4-64): ";
    cin >> length;

    if (cin.fail() || length < 4 || length > 64) {
        cin.clear();
        cin.ignore(10000, '\n');
        cout << "Invalid length.\n";
        return;
    }

    string chars = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ";

    cout << "Include numbers? (yes/no): ";
    cin >> numbers;
    cout << "Include symbols? (y/no): ";
    cin >> symbols;

    if (numbers == 'y' || numbers == 'Y')
        chars += "0123456789";
    if (symbols == 'y' || symbols == 'Y')
        chars += "!@#$%^&*";

    string password;
    for (int i = 0; i < length; i++)
        password += chars[rand() % chars.length()];

    int score = passwordStrength(password);
    cout << "\nGenerated password: " << password << "\n";
    cout << "Strength: " << score << "/100 (" << strengthLabel(score) << ")\n";

    if (isCommonPassword(password))
        cout << "Warning: This is in common.txt!\n";
}

void securityReport(Entry vault[], int count) {
    if (count == 0) {
        cout << "Vault is empty.\n";
        return;
    }

    int weak = 0, medium = 0, strong = 0, common = 0, duplicateAccounts = 0;
    bool duplicate[MAX] = {false};

    for (int i = 0; i < count; i++) {
        int score = passwordStrength(vault[i].password);

        if (score < 50) weak++;
        else if (score < 75) medium++;
        else strong++;

        if (isCommonPassword(vault[i].password))
            common++;

        for (int j = i + 1; j < count; j++) {
            if (vault[i].password == vault[j].password) {
                duplicate[i] = true;
                duplicate[j] = true;
            }
        }
    }

    for (int i = 0; i < count; i++)
        if (duplicate[i])
            duplicateAccounts++;

    cout << "\n===== SECURITY REPORT =====\n";
    cout << "Total accounts: " << count << "\n";
    cout << "Weak passwords: " << weak << "\n";
    cout << "Medium passwords: " << medium << "\n";
    cout << "Strong passwords: " << strong << "\n";
    cout << "Common passwords: " << common << "\n";
    cout << "Accounts using duplicate passwords: " << duplicateAccounts << "\n";

    if (weak == 0 && common == 0 && duplicateAccounts == 0)
        cout << "No issues detected by these checks.\n";
    else
        cout << "Consider improving the passwords.\n";
}

// --- AUTO-LOCK ---
// Windows console: locks after 60 seconds waiting at the main menu.

int getMenuChoice() {
    cout << "\nEnter choice (0-8): " << flush;
    time_t start = time(0);
    string input;

    while (true) {
        if (difftime(time(0), start) >= LOCK_SECONDS) {
            cout << "\nVault locked due to inactivity.\n";
            return -1;
        }

        if (_kbhit()) {
            char ch = _getch();

            if (ch == '\r') {
                cout << "\n";
                if (input.length() == 1 && input[0] >= '0' && input[0] <= '8')
                    return input[0] - '0';

                cout << "Invalid choice.\n";
                return -2;
            }

            if (ch == '\b') {
                if (!input.empty()) {
                    input.pop_back();
                    cout << "\b \b";
                }
            }
            else if (ch >= '0' && ch <= '8' && input.empty()) {
                input += ch;
                cout << ch;
            }
        }

        Sleep(100);
    }
}

// --- MAIN ---

int main() {
    Entry vault[MAX];
    int count = 0;

    srand(static_cast<unsigned int>(time(0)));

    ifstream masterFile("master.dat", ios::binary);
    if (!masterFile) {
        if (!setupMasterPassword())
            return 1;
    } else {
        masterFile.close();
        if (!login())
            return 0;
    }

    if (!loadVault(vault, count))
        return 1;

    bool running = true;

    while (running) {
        cout << "\n--- SECUREVAULT ---\n";
        cout << "1. Add Account\n";
        cout << "2. View All Accounts\n";
        cout << "3. Search Account\n";
        cout << "4. Update Account\n";
        cout << "5. Delete Account\n";
        cout << "6. Password Generator\n";
        cout << "7. Security Report\n";
        cout << "8. Show Password\n";
        cout << "0. Exit\n";

        int choice = getMenuChoice();

        if (choice == -1) {
            encryptionKey.clear();

            if (!login() || !loadVault(vault, count))
                break;

            continue;
        }

        if (choice == -2)
            continue;

        switch (choice) {
            case 1: addAccount(vault, count); break;
            case 2: viewAccounts(vault, count); break;
            case 3: searchAccount(vault, count); break;
            case 4: updateAccount(vault, count); break;
            case 5: deleteAccount(vault, count); break;
            case 6: passwordGenerator(); break;
            case 7: securityReport(vault, count); break;
            case 8: showPassword(vault, count); break;
            case 0:
                cout << "Exiting SecureVault...\n";
                running = false;
                break;
        }
    }

    encryptionKey.clear();
    return 0;
}
