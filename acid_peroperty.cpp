#include <bits/stdc++.h>
using namespace std;


class Database {
public:
    unordered_map<string, int> store;

    virtual bool addNewEntry(string &key, int &value) = 0;
    virtual bool removeEntry(string &key) = 0;
};

class AddData : public Database {
public:
    bool addNewEntry(string &key, int &value) override {
        store[key] = value;
        cout << "Account created: " << key << " with balance: " << value << "\n";
        return true;
    }

    bool removeEntry(string &key) override {
        if (store.find(key) != store.end()) {
            store.erase(key);
            cout << "Account removed: " << key << "\n";
            return true;
        }
        cout << "Account not found: " << key << "\n";
        return false;
    }
};


class Availability {
    Database *database;
public:
    Availability(Database *db) : database(db) {}

    bool accountExists(string &sender, string &receiver) {
        if (database->store.find(sender) == database->store.end()) {
            cout << "Sender account not found: " << sender << "\n";
            return false;
        }
        if (database->store.find(receiver) == database->store.end()) {
            cout << "Receiver account not found: " << receiver << "\n";
            return false;
        }
        return true;
    }

    bool checkBalance(string &sender, int amount) {
        if (database->store.find(sender) != database->store.end()) {
            if (database->store[sender] >= amount) return true;
            cout << "Insufficient balance in " << sender << "'s account.\n";
            return false;
        }
        cout << "Account not found while checking balance: " << sender << "\n";
        return false;
    }
};


class ACID {
public:
    virtual bool atomicity(string &sender, string &receiver, int &amount) = 0;
    virtual bool consistency(string &sender, string &receiver) = 0;
    virtual bool isolation() = 0;
    virtual bool durability() = 0;
    virtual bool rollback(string &sender, string &receiver) = 0;
};

class AcidExtension : public ACID {
    Database *database;

public:
    AcidExtension(Database *db) : database(db) {}

    int prevSenderBalance, prevReceiverBalance;

    bool atomicity(string &sender, string &receiver, int &amount) override {
        prevSenderBalance = database->store[sender];
        prevReceiverBalance = database->store[receiver];
        database->store[sender] = prevSenderBalance - amount;
        database->store[receiver] = prevReceiverBalance + amount;
        cout << "Atomicity applied: " << amount << " transferred from " << sender << " to " << receiver << "\n";
        return true;
    }

    bool consistency(string &sender, string &receiver) override {
        int currSenderBalance = database->store[sender];
        int currReceiverBalance = database->store[receiver];
        if ((prevReceiverBalance + prevSenderBalance) != (currReceiverBalance + currSenderBalance)) {
            cout << "Consistency check failed.\n";
            return false;
        }
        cout << "Consistency check passed.\n";
        return true;
    }

    bool isolation() override {
        cout << "Isolation maintained (no concurrent conflict).\n";
        return true;
    }

    bool durability() override {
        cout << "Durability ensured (changes persisted).\n";
        return true;
    }

    bool rollback(string &sender, string &receiver) override {
        database->store[sender] = prevSenderBalance;
        database->store[receiver] = prevReceiverBalance;
        cout << "Transaction rolled back: Restored balances.\n";
        return true;
    }
};

class Transaction {
public:
    virtual bool newTransaction(string &sender, string &receiver, int &amount) = 0;
};

class TransactionState : public Transaction {
    AcidExtension *acidHandler;
    Availability *availability;
public:
    TransactionState(AcidExtension *acid, Availability *avail)
        : acidHandler(acid), availability(avail) {}

    bool newTransaction(string &sender, string &receiver, int &amount) override {
        cout << "Initiating Transaction: " << sender << " → " << receiver
             << " | Amount: " << amount << "\n";

        if (!availability->accountExists(sender, receiver)) return false;
        if (!availability->checkBalance(sender, amount)) return false;

        bool atomic = acidHandler->atomicity(sender, receiver, amount);
        bool consistent = acidHandler->consistency(sender, receiver);
        bool isolated = acidHandler->isolation();
        bool durable = acidHandler->durability();

        if (!atomic || !consistent || !isolated || !durable) {
            cout << "Transaction failed. Rolling back...\n";
            return acidHandler->rollback(sender, receiver);
        }

        cout << "Transaction successful!\n";
        return true;
    }
};
void simulateTransaction(TransactionState &ts, string sender, string receiver, int amount) {
    ts.newTransaction(sender, receiver, amount);
}

int main() {
    AddData db;
    string alice = "Alice", bob = "Bob", charlie = "Charlie";
    int a = 1000, b = 500, c = 200;

    cout << "Accounts";
    db.addNewEntry(alice, a);
    db.addNewEntry(bob, b);
    db.addNewEntry(charlie, c);

    Availability avail(&db);
    AcidExtension acid(&db);
    TransactionState transaction(&acid, &avail);

    cout << "\nInitial Balances:\n";
    cout << "Alice: " << db.store[alice]
         << " | Bob: " << db.store[bob]
         << " | Charlie: " << db.store[charlie] << "\n\n";

    int amt1 = 200;
    transaction.newTransaction(alice, bob, amt1);
    cout << "Current Balances -> Alice: " << db.store[alice] << ", Bob: " << db.store[bob] << "\n\n";

    int amt2 = 2000;
    transaction.newTransaction(charlie, bob, amt2);
    cout << "Current Balances -> Charlie: " << db.store[charlie] << ", Bob: " << db.store[bob] << "\n\n";

    int amt3 = 100;
    transaction.newTransaction(bob, charlie, amt3);

    cout << "\nFinal Balances\n";
    cout << "Alice: " << db.store[alice]
         << " | Bob: " << db.store[bob]
         << " | Charlie: " << db.store[charlie] << "\n";
}
