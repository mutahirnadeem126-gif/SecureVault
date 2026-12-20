#include <iostream>
#include <fstream>
#include <string>
#include <cstdlib>
#include <ctime>
#include <cctype>
using namespace std;

const int MAX = 100;

struct Account {
    string website;
    string username;
    string password;
};

// Create a master password for the first use.
bool createMasterPassword() {
    string password, confirm;

    cout << "\nCreate a master password: ";
    cin >> password;

    if (password.length() < 6) {
        cout << "Password must have at least 6 characters.\n";
        return false;
    }

    cout << "Confirm master password: ";
    cin >> confirm;

    if (password != confirm) {
        cout << "Passwords do not match.\n";
        return false;
    }

    // This is plain-text storage for a classroom demonstration only.
    ofstream file("master.txt");
    if (!file) {
        cout << "Could not create master.txt\n";
        return false;
    }

    file << password;
    file.close();

    cout << "Master password created.\n";
    return true;
}

// Check the master password.
bool login() {
    ifstream file("master.txt");
    string savedPassword, enteredPassword;

    if (!file) {
        return createMasterPassword();
    }

    getline(file, savedPassword);
    file.close();

    for (int attempt = 1; attempt <= 3; attempt++) {
        cout << "Enter master password: ";
        cin >> enteredPassword;

        if (enteredPassword == savedPassword) {
            cout << "Login successful.\n";
            return true;
        }

        cout << "Wrong password. Attempts left: "
             << 3 - attempt << "\n";
    }

    cout << "Access denied.\n";
    return false;
}

// Load saved accounts from the file.
void loadAccounts(Account accounts[], int &total) {
    ifstream file("accounts.txt");
    total = 0;

    while (total < MAX &&
           getline(file, accounts[total].website, '|') &&
           getline(file, accounts[total].username, '|') &&
           getline(file, accounts[total].password)) {
        total++;
    }

    file.close();
}

// Save all accounts in the file.
void saveAccounts(Account accounts[], int total) {
    ofstream file("accounts.txt");

    for (int i = 0; i < total; i++) {
        file << accounts[i].website << "|"
             << accounts[i].username << "|"
             << accounts[i].password << "\n";
    }

    file.close();
}

// Find an account by website name.
int searchIndex(Account accounts[], int total, string website) {
    for (int i = 0; i < total; i++) {
        if (accounts[i].website == website) {
            return i;
        }
    }

    return -1;
}

// Add a new account.
void addAccount(Account accounts[], int &total) {
    if (total == MAX) {
        cout << "Vault is full.\n";
        return;
    }

    cout << "Enter website: ";
    getline(cin >> ws, accounts[total].website);

    cout << "Enter username: ";
    getline(cin, accounts[total].username);

    cout << "Enter password: ";
    getline(cin, accounts[total].password);

    total++;
    saveAccounts(accounts, total);

    cout << "Account added successfully.\n";
}

// Display all saved accounts. Passwords stay hidden.
void viewAccounts(Account accounts[], int total) {
    if (total == 0) {
        cout << "No accounts saved.\n";
        return;
    }

    for (int i = 0; i < total; i++) {
        cout << "\nAccount " << i + 1 << "\n";
        cout << "Website: " << accounts[i].website << "\n";
        cout << "Username: " << accounts[i].username << "\n";
        cout << "Password: ********\n";
    }
}

// Search for an account.
void searchAccount(Account accounts[], int total) {
    string website;

    cout << "Enter website name: ";
    getline(cin >> ws, website);

    int index = searchIndex(accounts, total, website);

    if (index == -1) {
        cout << "Account not found.\n";
        return;
    }

    cout << "Website: " << accounts[index].website << "\n";
    cout << "Username: " << accounts[index].username << "\n";
    cout << "Password: ********\n";
}

// Show the password of a selected account.
void showPassword(Account accounts[], int total) {
    if (total == 0) {
        cout << "Vault is empty.\n";
        return;
    }

    viewAccounts(accounts, total);

    int number;
    cout << "\nEnter account number: ";
    cin >> number;

    if (cin.fail()) {
        cin.clear();
        cin.ignore(10000, '\n');
        cout << "Enter a valid number.\n";
        return;
    }

    if (number < 1 || number > total) {
        cout << "Invalid account number.\n";
        return;
    }

    int index = number - 1;

    cout << "Website: " << accounts[index].website << "\n";
    cout << "Username: " << accounts[index].username << "\n";
    cout << "Password: " << accounts[index].password << "\n";
}

// Update an account.
void updateAccount(Account accounts[], int total) {
    string website;

    cout << "Enter website to update: ";
    getline(cin >> ws, website);

    int index = searchIndex(accounts, total, website);

    if (index == -1) {
        cout << "Account not found.\n";
        return;
    }

    cout << "Enter new username: ";
    getline(cin, accounts[index].username);

    cout << "Enter new password: ";
    getline(cin, accounts[index].password);

    saveAccounts(accounts, total);
    cout << "Account updated.\n";
}

// Delete an account.
void deleteAccount(Account accounts[], int &total) {
    string website;

    cout << "Enter website to delete: ";
    getline(cin >> ws, website);

    int index = searchIndex(accounts, total, website);

    if (index == -1) {
        cout << "Account not found.\n";
        return;
    }

    for (int i = index; i < total - 1; i++) {
        accounts[i] = accounts[i + 1];
    }

    total--;
    saveAccounts(accounts, total);

    cout << "Account deleted.\n";
}

// Give a simple password strength score.
int passwordStrength(string password) {
    int score = 0;
    bool hasUpper = false;
    bool hasLower = false;
    bool hasNumber = false;
    bool hasSymbol = false;

    if (password.length() >= 8) score += 25;
    if (password.length() >= 12) score += 15;

    for (int i = 0; i < password.length(); i++) {
        if (isupper((unsigned char)password[i]))
            hasUpper = true;
        else if (islower((unsigned char)password[i]))
            hasLower = true;
        else if (isdigit((unsigned char)password[i]))
            hasNumber = true;
        else
            hasSymbol = true;
    }

    if (hasUpper) score += 15;
    if (hasLower) score += 15;
    if (hasNumber) score += 15;
    if (hasSymbol) score += 15;

    return score;
}

// Check if a password is in common.txt.
bool isCommonPassword(string password) {
    ifstream file("common.txt");
    string commonPassword;

    while (getline(file, commonPassword)) {
        if (password == commonPassword) {
            file.close();
            return true;
        }
    }

    file.close();
    return false;
}

// Create a random password.
void passwordGenerator() {
    int length;
    char addNumbers, addSymbols;

    cout << "Enter password length (4 to 30): ";
    cin >> length;

    if (cin.fail()) {
        cin.clear();
        cin.ignore(10000, '\n');
        cout << "Invalid length.\n";
        return;
    }

    if (length < 4 || length > 30) {
        cout << "Length must be between 4 and 30.\n";
        return;
    }

    string characters =
        "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ";

    cout << "Include numbers? (y/n): ";
    cin >> addNumbers;

    cout << "Include symbols? (y/n): ";
    cin >> addSymbols;

    if (addNumbers == 'y' || addNumbers == 'Y')
        characters += "0123456789";

    if (addSymbols == 'y' || addSymbols == 'Y')
        characters += "!@#$%&*";

    string newPassword = "";

    for (int i = 0; i < length; i++) {
        int position = rand() % characters.length();
        newPassword += characters[position];
    }

    cout << "Generated password: " << newPassword << "\n";
    cout << "Strength score: "
         << passwordStrength(newPassword) << "/100\n";

    if (isCommonPassword(newPassword)) {
        cout << "Warning: This password is in common.txt.\n";
    }
}

// Show a basic security report.
void securityReport(Account accounts[], int total) {
    if (total == 0) {
        cout << "Vault is empty.\n";
        return;
    }

    int weak = 0, medium = 0, strong = 0;
    int common = 0, duplicate = 0;

    for (int i = 0; i < total; i++) {
        int score = passwordStrength(accounts[i].password);

        if (score < 50)
            weak++;
        else if (score < 75)
            medium++;
        else
            strong++;

        if (isCommonPassword(accounts[i].password))
            common++;

        for (int j = i + 1; j < total; j++) {
            if (accounts[i].password == accounts[j].password) {
                duplicate++;
                break;
            }
        }
    }

    cout << "\n--- SECURITY REPORT ---\n";
    cout << "Total accounts: " << total << "\n";
    cout << "Weak passwords: " << weak << "\n";
    cout << "Medium passwords: " << medium << "\n";
    cout << "Strong passwords: " << strong << "\n";
    cout << "Common passwords: " << common << "\n";
    cout << "Repeated password pairs: " << duplicate << "\n";
}

int main() {
    Account accounts[MAX];
    int total = 0;
    int choice;

    srand((unsigned int)time(0));

    cout << "===== SECUREVAULT =====\n";

    if (!login()) {
        return 0;
    }

    loadAccounts(accounts, total);

    do {
        cout << "\n===== MAIN MENU =====\n";
        cout << "1. Add Account\n";
        cout << "2. View All Accounts\n";
        cout << "3. Search Account\n";
        cout << "4. Update Account\n";
        cout << "5. Delete Account\n";
        cout << "6. Password Generator\n";
        cout << "7. Security Report\n";
        cout << "8. Show Password\n";
        cout << "0. Exit\n";
        cout << "Enter your choice: ";
        cin >> choice;

        if (cin.fail()) {
            cin.clear();
            cin.ignore(10000, '\n');
            cout << "Please enter a number.\n";
            continue;
        }

        switch (choice) {
            case 1:
                addAccount(accounts, total);
                break;

            case 2:
                viewAccounts(accounts, total);
                break;

            case 3:
                searchAccount(accounts, total);
                break;

            case 4:
                updateAccount(accounts, total);
                break;

            case 5:
                deleteAccount(accounts, total);
                break;

            case 6:
                passwordGenerator();
                break;

            case 7:
                securityReport(accounts, total);
                break;

            case 8:
                showPassword(accounts, total);
                break;

            case 0:
                cout << "Thank you for using SecureVault.\n";
                break;

            default:
                cout << "Invalid choice. Try again.\n";
        }

    } while (choice != 0);

    return 0;
}
