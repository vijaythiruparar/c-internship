#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <iomanip>
#include <limits>
#include <algorithm>
#include <cstdlib>
#include <climits>
#include <ctime>
#include <map>

using namespace std;

const string ACCOUNTS_FILE    = "accounts.dat";
const string TRANSACTIONS_FILE = "transactions.dat";
const double MIN_BALANCE      = 500.0;   // minimum balance required
const double WITHDRAWAL_LIMIT = 50000.0; // per-transaction limit
const int    PIN_LENGTH        = 4;

void clearScreen() {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

void pause() {
    cout << "\n  Press Enter to continue...";
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    cin.get();
}

void printLine(char c = '-', int w = 70) {
    cout << "  " << string(w, c) << "\n";
}

void printHeader(const string& title) {
    clearScreen();
    printLine('=');
    int pad = (int)(34 + title.size() / 2);
    cout << "  " << setw(pad) << right << title << "\n";
    printLine('=');
    cout << "\n";
}

string currentTimestamp() {
    time_t now = time(nullptr);
    char buf[20];
    strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", localtime(&now));
    return string(buf);
}

string currentDate() {
    time_t now = time(nullptr);
    char buf[11];
    strftime(buf, sizeof(buf), "%Y-%m-%d", localtime(&now));
    return string(buf);
}

double readDouble(const string& prompt, double minV = 0.0, double maxV = 1e12) {
    double v;
    while (true) {
        cout << prompt;
        if (cin >> v && v >= minV && v <= maxV) {
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            return v;
        }
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "  [!] Invalid amount. Enter a value between "
             << fixed << setprecision(2) << minV << " and " << maxV << ".\n";
    }
}

int readInt(const string& prompt, int minV = INT_MIN, int maxV = INT_MAX) {
    int v;
    while (true) {
        cout << prompt;
        if (cin >> v && v >= minV && v <= maxV) {
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            return v;
        }
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "  [!] Invalid input.\n";
    }
}

string readString(const string& prompt, bool allowEmpty = false) {
    string v;
    while (true) {
        cout << prompt;
        getline(cin, v);
        size_t s = v.find_first_not_of(" \t");
        size_t e = v.find_last_not_of(" \t");
        v = (s == string::npos) ? "" : v.substr(s, e - s + 1);
        if (allowEmpty || !v.empty()) return v;
        cout << "  [!] This field cannot be empty.\n";
    }
}

string readPin(const string& prompt) {
    string pin;
    while (true) {
        cout << prompt;
        getline(cin, pin);
        if (pin.size() == PIN_LENGTH && all_of(pin.begin(), pin.end(), ::isdigit))
            return pin;
        cout << "  [!] PIN must be exactly " << PIN_LENGTH << " digits.\n";
    }
}

class Transaction {
public:
    string accountNo;
    string type;       
    double amount;
    double balanceAfter;
    string timestamp;
    string note;

    Transaction() : amount(0), balanceAfter(0) {}

    Transaction(const string& acc, const string& t, double amt,
                double bal, const string& note_ = "")
        : accountNo(acc), type(t), amount(amt),
          balanceAfter(bal), note(note_) {
        timestamp = currentTimestamp();
    }

    string serialize() const {
        return accountNo + "|" + type + "|" +
               to_string(amount) + "|" + to_string(balanceAfter) + "|" +
               timestamp + "|" + note;
    }

    static Transaction deserialize(const string& line) {
        Transaction t;
        istringstream ss(line);
        string amt, bal;
        getline(ss, t.accountNo,  '|');
        getline(ss, t.type,       '|');
        getline(ss, amt,          '|');
        getline(ss, bal,          '|');
        getline(ss, t.timestamp,  '|');
        getline(ss, t.note);
        try { t.amount = stod(amt); t.balanceAfter = stod(bal); } catch (...) {}
        return t;
    }
};

class Account {
protected:
    string accountNo;
    string holderName;
    string pin;          
    double balance;
    string accountType;
    string createdDate;
    bool   active;

public:
    Account()
        : balance(0), active(true) {}

    Account(const string& no, const string& name,
            const string& p, double bal, const string& type)
        : accountNo(no), holderName(name), pin(p),
          balance(bal), accountType(type), active(true) {
        createdDate = currentDate();
    }

    
    string getAccountNo()   const { return accountNo; }
    string getHolderName()  const { return holderName; }
    double getBalance()     const { return balance; }
    string getAccountType() const { return accountType; }
    string getCreatedDate() const { return createdDate; }
    bool   isActive()       const { return active; }

    bool verifyPin(const string& p) const { return pin == p; }
    void changePin(const string& newPin) { pin = newPin; }
    void setActive(bool a) { active = a; }
    void setHolderName(const string& n) { holderName = n; }

    virtual bool deposit(double amount, vector<Transaction>& txns) {
        if (amount <= 0) return false;
        balance += amount;
        txns.emplace_back(accountNo, "DEPOSIT", amount, balance);
        return true;
    }

    virtual bool withdraw(double amount, vector<Transaction>& txns) {
        if (amount <= 0 || amount > WITHDRAWAL_LIMIT) return false;
        if (balance - amount < MIN_BALANCE) return false;
        balance -= amount;
        txns.emplace_back(accountNo, "WITHDRAWAL", amount, balance);
        return true;
    }

    virtual void displaySummary() const {
        printLine();
        cout << "  Account No   : " << accountNo   << "\n"
             << "  Holder       : " << holderName   << "\n"
             << "  Type         : " << accountType  << "\n"
             << "  Balance      : INR " << fixed << setprecision(2) << balance << "\n"
             << "  Opened       : " << createdDate  << "\n"
             << "  Status       : " << (active ? "Active" : "Closed") << "\n";
        printLine();
    }

    virtual string serialize() const {
        return accountNo + "|" + holderName + "|" + pin + "|" +
               to_string(balance) + "|" + accountType + "|" +
               createdDate + "|" + (active ? "1" : "0");
    }

    virtual void deserialize(const string& line) {
        istringstream ss(line);
        string bal, act;
        getline(ss, accountNo,   '|');
        getline(ss, holderName,  '|');
        getline(ss, pin,         '|');
        getline(ss, bal,         '|');
        getline(ss, accountType, '|');
        getline(ss, createdDate, '|');
        getline(ss, act);
        try { balance = stod(bal); } catch (...) { balance = 0; }
        active = (act == "1");
    }

    virtual ~Account() {}
};

class SavingsAccount : public Account {
    double interestRate; // annual %
public:
    SavingsAccount() : Account(), interestRate(4.0) { accountType = "Savings"; }

    SavingsAccount(const string& no, const string& name,
                   const string& p, double bal)
        : Account(no, name, p, bal, "Savings"), interestRate(4.0) {}

    void applyInterest(vector<Transaction>& txns) {
        double interest = balance * interestRate / 100.0;
        balance += interest;
        txns.emplace_back(accountNo, "INTEREST", interest, balance, "Annual interest");
    }

    void displaySummary() const override {
        Account::displaySummary();
        cout << "  Interest Rate: " << interestRate << "% p.a.\n";
        printLine();
    }

    string serialize() const override {
        return Account::serialize() + "|" + to_string(interestRate);
    }

    void deserialize(const string& line) override {
        // split off the last field
        size_t lastPipe = line.rfind('|');
        string base = line.substr(0, lastPipe);
        string ir   = line.substr(lastPipe + 1);
        Account::deserialize(base);
        try { interestRate = stod(ir); } catch (...) { interestRate = 4.0; }
    }
};

class CurrentAccount : public Account {
    double overdraftLimit;
public:
    CurrentAccount() : Account(), overdraftLimit(10000.0) { accountType = "Current"; }

    CurrentAccount(const string& no, const string& name,
                   const string& p, double bal)
        : Account(no, name, p, bal, "Current"), overdraftLimit(10000.0) {}

    bool withdraw(double amount, vector<Transaction>& txns) override {
        if (amount <= 0 || amount > WITHDRAWAL_LIMIT) return false;
        if (balance - amount < -overdraftLimit) return false;
        balance -= amount;
        txns.emplace_back(accountNo, "WITHDRAWAL", amount, balance);
        return true;
    }

    void displaySummary() const override {
        Account::displaySummary();
        cout << "  Overdraft    : INR " << fixed << setprecision(2) << overdraftLimit << "\n";
        printLine();
    }

    string serialize() const override {
        return Account::serialize() + "|" + to_string(overdraftLimit);
    }

    void deserialize(const string& line) override {
        size_t lastPipe = line.rfind('|');
        string base = line.substr(0, lastPipe);
        string od   = line.substr(lastPipe + 1);
        Account::deserialize(base);
        try { overdraftLimit = stod(od); } catch (...) { overdraftLimit = 10000.0; }
    }
};

class Bank {
    vector<Account*>     accounts;
    vector<Transaction>  transactions;

    
    string nextAccountNo() {
        int maxNo = 100000;
        for (auto* a : accounts) {
            try { int n = stoi(a->getAccountNo()); if (n > maxNo) maxNo = n; }
            catch (...) {}
        }
        return to_string(maxNo + 1);
    }

    Account* findAccount(const string& no) {
        for (auto* a : accounts)
            if (a->getAccountNo() == no) return a;
        return nullptr;
    }

public:
    Bank() { load(); }
    ~Bank() { for (auto* a : accounts) delete a; }

    
    void load() {
        
        ifstream af(ACCOUNTS_FILE);
        if (af.is_open()) {
            string line;
            while (getline(af, line)) {
                if (line.empty()) continue;
                
                istringstream ss(line);
                string f1, f2, f3, f4, type;
                getline(ss, f1, '|'); getline(ss, f2, '|');
                getline(ss, f3, '|'); getline(ss, f4, '|');
                getline(ss, type, '|');

                Account* acc = nullptr;
                if (type == "Savings")
                    acc = new SavingsAccount();
                else
                    acc = new CurrentAccount();

                acc->deserialize(line);
                accounts.push_back(acc);
            }
            af.close();
        }

       
        ifstream tf(TRANSACTIONS_FILE);
        if (tf.is_open()) {
            string line;
            while (getline(tf, line)) {
                if (!line.empty())
                    transactions.push_back(Transaction::deserialize(line));
            }
            tf.close();
        }
    }

    void save() {
        ofstream af(ACCOUNTS_FILE, ios::trunc);
        for (auto* a : accounts)
            af << a->serialize() << "\n";
        af.close();

        ofstream tf(TRANSACTIONS_FILE, ios::trunc);
        for (const auto& t : transactions)
            tf << t.serialize() << "\n";
        tf.close();
    }

    void createAccount() {
        printHeader("OPEN NEW ACCOUNT");

        cout << "  Account Type:\n"
             << "    1. Savings Account  (min balance INR " << MIN_BALANCE << ")\n"
             << "    2. Current Account  (overdraft up to INR 10,000)\n\n";
        int type = readInt("  Choice: ", 1, 2);

        string name = readString("  Full Name        : ");
        string pin  = readPin   ("  Set 4-digit PIN  : ");
        string cpin = readPin   ("  Confirm PIN      : ");
        if (pin != cpin) {
            cout << "\n  [!] PINs do not match. Account not created.\n";
            pause(); return;
        }

        double initial = readDouble("  Initial Deposit (min INR " +
                                    to_string((int)MIN_BALANCE) + "): ",
                                    MIN_BALANCE, 1e7);

        string accNo = nextAccountNo();
        Account* acc = nullptr;
        if (type == 1)
            acc = new SavingsAccount(accNo, name, pin, initial);
        else
            acc = new CurrentAccount(accNo, name, pin, initial);

        transactions.emplace_back(accNo, "DEPOSIT", initial, initial, "Account opening");
        accounts.push_back(acc);
        save();

        cout << "\n  [✓] Account created successfully!\n";
        cout << "  Your Account Number: " << accNo << "\n";
        cout << "  Keep this number safe.\n";
        pause();
    }

    
    Account* login() {
        string accNo = readString("  Account Number : ");
        string pin   = readPin   ("  PIN            : ");

        Account* acc = findAccount(accNo);
        if (!acc) {
            cout << "\n  [!] Account not found.\n";
            pause(); return nullptr;
        }
        if (!acc->isActive()) {
            cout << "\n  [!] This account is closed.\n";
            pause(); return nullptr;
        }
        if (!acc->verifyPin(pin)) {
            cout << "\n  [!] Incorrect PIN.\n";
            pause(); return nullptr;
        }
        return acc;
    }

    
    void deposit() {
        printHeader("DEPOSIT");
        Account* acc = login();
        if (!acc) return;

        acc->displaySummary();
        double amt = readDouble("  Deposit Amount (INR): ", 1.0, 1e7);
        acc->deposit(amt, transactions);
        save();

        cout << "\n  [✓] INR " << fixed << setprecision(2) << amt << " deposited.\n";
        cout << "  New Balance: INR " << acc->getBalance() << "\n";
        pause();
    }

    
    void withdraw() {
        printHeader("WITHDRAWAL");
        Account* acc = login();
        if (!acc) return;

        acc->displaySummary();
        double amt = readDouble("  Withdrawal Amount (INR): ", 1.0, WITHDRAWAL_LIMIT);

        if (!acc->withdraw(amt, transactions)) {
            cout << "\n  [!] Withdrawal failed.\n";
            cout << "  Reason: Insufficient balance or limit exceeded.\n";
            cout << "  Min balance required: INR " << MIN_BALANCE << "\n";
        } else {
            save();
            cout << "\n  [✓] INR " << fixed << setprecision(2) << amt << " withdrawn.\n";
            cout << "  Remaining Balance: INR " << acc->getBalance() << "\n";
        }
        pause();
    }

    
    void checkBalance() {
        printHeader("BALANCE INQUIRY");
        Account* acc = login();
        if (!acc) return;
        acc->displaySummary();
        pause();
    }

    
    void transfer() {
        printHeader("FUND TRANSFER");
        cout << "  === Sender Login ===\n";
        Account* from = login();
        if (!from) return;

        string toNo = readString("\n  Recipient Account No: ");
        Account* to = findAccount(toNo);
        if (!to || !to->isActive()) {
            cout << "\n  [!] Recipient account not found or inactive.\n";
            pause(); return;
        }
        if (to->getAccountNo() == from->getAccountNo()) {
            cout << "\n  [!] Cannot transfer to the same account.\n";
            pause(); return;
        }

        cout << "  Recipient: " << to->getHolderName() << "\n\n";
        double amt = readDouble("  Transfer Amount (INR): ", 1.0, WITHDRAWAL_LIMIT);

        if (!from->withdraw(amt, transactions)) {
            cout << "\n  [!] Transfer failed: insufficient balance.\n";
            pause(); return;
        }

        
        to->deposit(amt, transactions);
        
        transactions[transactions.size()-2].note = "Transfer to "   + toNo;
        transactions[transactions.size()-1].note = "Transfer from " + from->getAccountNo();
        transactions[transactions.size()-2].type = "TRANSFER_OUT";
        transactions[transactions.size()-1].type = "TRANSFER_IN";

        save();
        cout << "\n  [✓] INR " << fixed << setprecision(2) << amt
             << " transferred to " << to->getHolderName() << ".\n";
        cout << "  Your remaining balance: INR " << from->getBalance() << "\n";
        pause();
    }

    
    void miniStatement() {
        printHeader("MINI STATEMENT");
        Account* acc = login();
        if (!acc) return;

        string accNo = acc->getAccountNo();
        vector<Transaction> mine;
        for (const auto& t : transactions)
            if (t.accountNo == accNo) mine.push_back(t);

        cout << "  Account : " << accNo << "  |  "
             << acc->getHolderName() << "\n\n";

        if (mine.empty()) {
            cout << "  No transactions found.\n";
            pause(); return;
        }

        
        int start = max(0, (int)mine.size() - 10);
        cout << "  " << left
             << setw(20) << "Date/Time"
             << setw(16) << "Type"
             << setw(12) << "Amount"
             << setw(14) << "Balance"
             << "Note\n";
        printLine();

        for (int i = start; i < (int)mine.size(); ++i) {
            const auto& t = mine[i];
            cout << "  " << left
                 << setw(20) << t.timestamp
                 << setw(16) << t.type
                 << setw(12) << fixed << setprecision(2) << t.amount
                 << setw(14) << t.balanceAfter
                 << t.note << "\n";
        }
        printLine();
        cout << "  Current Balance: INR " << fixed << setprecision(2)
             << acc->getBalance() << "\n";
        pause();
    }

    
    void changePin() {
        printHeader("CHANGE PIN");
        Account* acc = login();
        if (!acc) return;

        string newPin  = readPin("  New PIN        : ");
        string confirm = readPin("  Confirm PIN    : ");
        if (newPin != confirm) {
            cout << "\n  [!] PINs do not match. No change made.\n";
            pause(); return;
        }
        acc->changePin(newPin);
        save();
        cout << "\n  [✓] PIN changed successfully.\n";
        pause();
    }

    
    void closeAccount() {
        printHeader("CLOSE ACCOUNT");
        Account* acc = login();
        if (!acc) return;

        acc->displaySummary();
        if (acc->getBalance() > MIN_BALANCE) {
            cout << "  [!] Please withdraw remaining funds before closing.\n";
            cout << "  Current balance: INR " << fixed << setprecision(2)
                 << acc->getBalance() << "\n";
            pause(); return;
        }

        cout << "  Type CONFIRM to close this account: ";
        string conf;
        getline(cin, conf);
        if (conf != "CONFIRM") {
            cout << "\n  [–] Closure cancelled.\n";
            pause(); return;
        }
        acc->setActive(false);
        save();
        cout << "\n  [✓] Account closed successfully.\n";
        pause();
    }

    
    void displayAllAccounts() {
        printHeader("ALL ACCOUNTS  [ADMIN VIEW]");

        if (accounts.empty()) {
            cout << "  No accounts found.\n";
            pause(); return;
        }

        cout << "  " << left
             << setw(12) << "Acc No"
             << setw(25) << "Name"
             << setw(10) << "Type"
             << setw(16) << "Balance (INR)"
             << "Status\n";
        printLine();

        double total = 0;
        for (auto* a : accounts) {
            cout << "  " << left
                 << setw(12) << a->getAccountNo()
                 << setw(25) << a->getHolderName()
                 << setw(10) << a->getAccountType()
                 << setw(16) << fixed << setprecision(2) << a->getBalance()
                 << (a->isActive() ? "Active" : "Closed") << "\n";
            if (a->isActive()) total += a->getBalance();
        }
        printLine();
        cout << "  Total Deposits held: INR " << fixed << setprecision(2) << total << "\n";
        cout << "  Total Accounts     : " << accounts.size() << "\n";
        pause();
    }

    
    void customerMenu() {
        while (true) {
            printHeader("CUSTOMER PORTAL");
            cout << "  1.  Open New Account\n"
                 << "  2.  Deposit\n"
                 << "  3.  Withdrawal\n"
                 << "  4.  Balance Inquiry\n"
                 << "  5.  Fund Transfer\n"
                 << "  6.  Mini Statement\n"
                 << "  7.  Change PIN\n"
                 << "  8.  Close Account\n"
                 << "  0.  Back to Main Menu\n\n";
            printLine();
            int ch = readInt("  Select: ", 0, 8);
            switch (ch) {
                case 1: createAccount();    break;
                case 2: deposit();          break;
                case 3: withdraw();         break;
                case 4: checkBalance();     break;
                case 5: transfer();         break;
                case 6: miniStatement();    break;
                case 7: changePin();        break;
                case 8: closeAccount();     break;
                case 0: return;
            }
        }
    }

    void adminMenu() {
        printHeader("ADMIN LOGIN");
        string pass = readString("  Admin Password: ");
        if (pass != "admin@123") {
            cout << "\n  [!] Incorrect password.\n";
            pause(); return;
        }

        while (true) {
            printHeader("ADMIN PANEL");
            cout << "  1.  View All Accounts\n"
                 << "  0.  Back to Main Menu\n\n";
            printLine();
            int ch = readInt("  Select: ", 0, 1);
            if (ch == 1) displayAllAccounts();
            else return;
        }
    }

    void run() {
        while (true) {
            printHeader("BANK MANAGEMENT SYSTEM");
            cout << "  Welcome to C++ Bank\n\n";
            cout << "  1.  Customer Portal\n"
                 << "  2.  Admin Panel\n"
                 << "  0.  Exit\n\n";
            printLine();
            int ch = readInt("  Select: ", 0, 2);
            if (ch == 0) {
                printHeader("THANK YOU");
                cout << "  Thank you for banking with us. Goodbye!\n\n";
                return;
            }
            if (ch == 1) customerMenu();
            if (ch == 2) adminMenu();
        }
    }
};

int main() {
    Bank bank;
    bank.run();
    return 0;
}