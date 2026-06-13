#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <ctime>
#include <iomanip>
#include <string>
#include <stdexcept>
#include <algorithm>
#include <map>

using namespace std;

// Encryption key
const char encryptionKey = 'H'; // XOR key for encryption

// Utility function to get current date in YYYY-MM-DD format
string getCurrentDate() {
    time_t now = time(0);
    tm *ltm = localtime(&now);
    stringstream ss;
    ss << 1900 + ltm->tm_year << "-"
       << setw(2) << setfill('0') << 1 + ltm->tm_mon << "-"
       << setw(2) << setfill('0') << ltm->tm_mday;
    return ss.str();
}

// Encryption function using XOR
string encryptDecrypt(const string& data) {
    string result = data;
    for (size_t i = 0; i < result.size(); ++i) {
        result[i] ^= encryptionKey;
    }
    return result;
}

// Base class Task
class Task {
protected:
    string taskName;
    string priority;
    string deadline;
    bool isCompleted;

public:
    Task(string name = "", string pr = "", string dl = "", bool complete = false)
        : taskName(name), priority(pr), deadline(dl), isCompleted(complete) {}

    virtual void displayDetails() const {
        cout << "Task Name: " << taskName << "\nPriority: " << priority << "\nDeadline: " << deadline
             << "\nStatus: " << (isCompleted ? "Completed" : "Pending") << endl;
    }

    virtual string serialize() const = 0;

    string getDeadline() const { return deadline; }
    string getPriority() const { return priority; }
    bool getStatus() const { return isCompleted; }
    void markCompleted() { isCompleted = true; }

    void updateTask(string name, string pr, string dl) {
        if (dl < getCurrentDate()) throw invalid_argument("Deadline cannot be in the past.");
        taskName = name;
        priority = pr;
        deadline = dl;
    }
};

// Derived PersonalTask
class PersonalTask : public Task {
    string note;
public:
    PersonalTask(string name, string pr, string dl, string note, bool complete = false)
        : Task(name, pr, dl, complete), note(note) {}

    void displayDetails() const override {
        Task::displayDetails();
        cout << "Note: " << note << endl;
    }

    string serialize() const override {
        return "Personal," + taskName + "," + priority + "," + deadline + "," + (isCompleted ? "1" : "0") + "," + note;
    }
};

// Derived WorkTask
class WorkTask : public Task {
    string projectName;
public:
    WorkTask(string name, string pr, string dl, string project, bool complete = false)
        : Task(name, pr, dl, complete), projectName(project) {}

    void displayDetails() const override {
        Task::displayDetails();
        cout << "Project Name: " << projectName << endl;
    }

    string serialize() const override {
        return "Work," + taskName + "," + priority + "," + deadline + "," + (isCompleted ? "1" : "0") + "," + projectName;
    }
};

// Derived ShoppingTask
class ShoppingTask : public Task {
    string storeName;
    string itemList;
public:
    ShoppingTask(string name, string pr, string dl, string store, string items, bool complete = false)
        : Task(name, pr, dl, complete), storeName(store), itemList(items) {}

    void displayDetails() const override {
        Task::displayDetails();
        cout << "Store: " << storeName << "\nItems: " << itemList << endl;
    }

    string serialize() const override {
        return "Shopping," + taskName + "," + priority + "," + deadline + "," + (isCompleted ? "1" : "0") + "," + storeName + "," + itemList;
    }
};

// Task Manager Class
class TaskManager {
    map<int, Task*> tasks;
    int nextId = 1;

public:
    ~TaskManager() {
        for (auto &pair : tasks) delete pair.second;
    }

    void addTask(Task* t) {
        tasks[nextId++] = t;
    }

    void deleteTask(int id) {
        if (tasks.count(id)) {
            delete tasks[id];
            tasks.erase(id);
        } else {
            throw invalid_argument("Task ID not found.");
        }
    }

    void markTaskCompleted(int id) {
        if (tasks.count(id)) {
            tasks[id]->markCompleted();
        } else {
            throw invalid_argument("Task ID not found.");
        }
    }

    // Comparison function to sort tasks by deadline
    static bool compareByDeadline(const pair<int, Task*>& a, const pair<int, Task*>& b) {
        return a.second->getDeadline() < b.second->getDeadline();
    }

    // Sort and display all tasks
    void displayAllTasks() const {
        if (tasks.empty()) {
            cout << "No tasks found." << endl;
            return;
        }

        // Sort tasks by deadline
        vector<pair<int, Task*>> sortedTasks(tasks.begin(), tasks.end());
        sort(sortedTasks.begin(), sortedTasks.end(), compareByDeadline);

        // Display sorted tasks
        for (const auto &pair : sortedTasks) {
            cout << "\nID: " << pair.first << endl;
            pair.second->displayDetails();
        }
    }

    // Save tasks to a file with encryption
    void saveToFile(const string& filename) {
        ofstream fout(filename, ios::out | ios::trunc);
        if (!fout.is_open()) {
            cout << "Error opening file for writing." << endl;
            return;
        }
        for (const auto& [id, task] : tasks) {
            fout << id << "," << encryptDecrypt(task->serialize()) << endl;
        }
        fout.close();
        cout << "Tasks saved successfully to file." << endl;
    }

    // Load tasks from a file with decryption
    void loadFromFile(const string& filename) {
        ifstream fin(filename);
        if (!fin.is_open()) {
            cout << "No existing tasks file found. Starting fresh." << endl;
            return;
        }
        string line;
        while (getline(fin, line)) {
            stringstream ss(line);
            string idStr, encryptedData;
            getline(ss, idStr, ',');
            getline(ss, encryptedData);

            string decryptedData = encryptDecrypt(encryptedData);
            stringstream decryptedSS(decryptedData);
            string type, name, pr, dl, statusStr, extra1, extra2;
            getline(decryptedSS, type, ',');
            getline(decryptedSS, name, ',');
            getline(decryptedSS, pr, ',');
            getline(decryptedSS, dl, ',');
            getline(decryptedSS, statusStr, ',');
            getline(decryptedSS, extra1, ',');
            getline(decryptedSS, extra2);

            bool status = (statusStr == "1");
            int id = stoi(idStr);
            Task* t = nullptr;
            if (type == "Personal") {
                t = new PersonalTask(name, pr, dl, extra1, status);
            } else if (type == "Work") {
                t = new WorkTask(name, pr, dl, extra1, status);
            } else if (type == "Shopping") {
                t = new ShoppingTask(name, pr, dl, extra1, extra2, status);
            }
            if (t) {
                tasks[id] = t;
                nextId = max(nextId, id + 1);
            }
        }
        fin.close();
    }
};

// Function to handle user registration
void registerUser() {
    string username, password;
    cout << "Enter a username: ";
    cin >> username;
    cout << "Enter a password: ";
    cin >> password;

    // Check if username already exists
    ifstream fin("user.txt");
    string line;
    bool exists = false;
    string encryptedUsername = encryptDecrypt(username);
    while (getline(fin, line)) {
        size_t commaPos = line.find(',');
        if (commaPos != string::npos) {
            string storedUser = line.substr(0, commaPos);
            if (storedUser == encryptedUsername) {
                exists = true;
                break;
            }
        }
    }
    fin.close();

    if (exists) {
        cout << "Username already exists. Please choose another." << endl;
        return;
    }

    // Encrypt username and password
    string encryptedUser = encryptDecrypt(username);
    string encryptedPass = encryptDecrypt(password);

    // Save to user.txt
    ofstream fout("user.txt", ios::app);
    if (fout.is_open()) {
        fout << encryptedUser << "," << encryptedPass << endl;
        fout.close();
        cout << "Registration successful. You can now login." << endl;
    } else {
        cout << "Error saving user data." << endl;
    }
}

// Function to handle user login, returns the username if successful, empty string otherwise
string loginUser() {
    string username, password;
    cout << "Username: ";
    cin >> username;
    cout << "Password: ";
    cin >> password;

    string encryptedUser = encryptDecrypt(username);
    string encryptedPass = encryptDecrypt(password);

    ifstream fin("user.txt");
    string line;
    while (getline(fin, line)) {
        size_t commaPos = line.find(',');
        if (commaPos != string::npos) {
            string storedUser = line.substr(0, commaPos);
            string storedPass = line.substr(commaPos + 1);
            if (storedUser == encryptedUser && storedPass == encryptedPass) {
                fin.close();
                return username;
            }
        }
    }
    fin.close();
    return "";
}

// MAIN FUNCTION
int main() {
    cout<<"                                            TODO LIST MANAGEMENT SYSTEM                                       \n";
    int authChoice;
    string loggedInUser;

    do {
        cout << "1. Login\n2. Register\n3. Exit\nEnter choice: ";
        cin >> authChoice;

        switch (authChoice) {
            case 1: {
                loggedInUser = loginUser();
                if (loggedInUser.empty()) {
                    cout << "Login failed. Invalid username or password." << endl;
                } else {
                    cout << "Login successful. Welcome, " << loggedInUser << "!" << endl;
                }
                break;
            }
            case 2:
                registerUser();
                break;
            case 3:
                cout << "Exiting..." << endl;
                return 0;
            default:
                cout << "Invalid choice. Please try again." << endl;
                break;
        }
    } while (loggedInUser.empty());

    // Proceed to task management after successful login
    string taskFilename = loggedInUser + "_tasks.txt";
    TaskManager manager;
    manager.loadFromFile(taskFilename);

    int choice;
    do {
        cout << "\n1. Add Task\n2. Display All Tasks\n3. Delete Task\n4. Mark Completed\n5. Save Tasks\n6. Exit\nEnter choice: ";
        cin >> choice;

        if (choice == 1) {
            int type;
            cout << "\n1. Personal\n2. Work\n3. Shopping\nSelect Task Type: ";
            cin >> type;
            string name, pr, dl;
            cout << "Task Name: "; cin.ignore(); getline(cin, name);
            cout << "Priority (High/Medium/Low): "; getline(cin, pr);
            cout << "Deadline (YYYY-MM-DD): "; getline(cin, dl);

            try {
                if (dl < getCurrentDate()) throw invalid_argument("Deadline cannot be in the past.");
                if (pr != "High" && pr != "Medium" && pr != "Low") throw invalid_argument("Priority must be High, Medium, or Low.");
                if (type == 1) {
                    string note;
                    cout << "Note: "; getline(cin, note);
                    manager.addTask(new PersonalTask(name, pr, dl, note));
                } else if (type == 2) {
                    string proj;
                    cout << "Project Name: "; getline(cin, proj);
                    manager.addTask(new WorkTask(name, pr, dl, proj));
                } else if (type == 3) {
                    string store, items;
                    cout << "Store Name: "; getline(cin, store);
                    cout << "Items: "; getline(cin, items);
                    manager.addTask(new ShoppingTask(name, pr, dl, store, items));
                } else {
                    throw invalid_argument("Invalid task type.");
                }
            } catch (exception &e) {
                cout << "Error: " << e.what() << endl;
            }

        } else if (choice == 2) {
            manager.displayAllTasks();

        } else if (choice == 3) {
            int id;
            cout << "Enter Task ID to delete: "; cin >> id;
            try {
                manager.deleteTask(id);
                cout << "Task deleted." << endl;
            } catch (exception &e) {
                cout << "Error: " << e.what() << endl;
            }

        } else if (choice == 4) {
            int id;
            cout << "Enter Task ID to mark completed: "; cin >> id;
            try {
                manager.markTaskCompleted(id);
                cout << "Task marked as completed." << endl;
            } catch (exception &e) {
                cout << "Error: " << e.what() << endl;
            }

        } else if (choice == 5) {
            manager.saveToFile(taskFilename);
            cout << "Tasks saved successfully." << endl;

        } else if (choice == 6) {
            cout << "Exiting program..." << endl;

        } else {
            cout << "Invalid choice. Try again." << endl;
        }

    } while (choice != 6);

    return 0;
}
