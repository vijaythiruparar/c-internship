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
#include <map>

using namespace std;

const string DATA_FILE = "students.dat";
const int    COL_ID    = 10;
const int    COL_NAME  = 25;
const int    COL_AGE   = 6;
const int    COL_GPA   = 7;
const int    COL_DEPT  = 20;


struct Student {
    int    id;
    string name;
    int    age;
    double gpa;
    string department;
};

void clearScreen() {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

void pauseScreen() {
    cout << "\n  Press Enter to continue...";
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    cin.get();
}

void printLine(char c = '-', int width = 72) {
    cout << "  " << string(width, c) << "\n";
}

void printHeader(const string& title) {
    clearScreen();
    printLine('=');
    cout << "  " << setw(36 + title.size() / 2) << right << title << "\n";
    printLine('=');
    cout << "\n";
}


vector<Student> loadStudents() {
    vector<Student> students;
    ifstream file(DATA_FILE);
    if (!file.is_open()) return students;

    string line;
    while (getline(file, line)) {
        if (line.empty()) continue;
        istringstream ss(line);
        Student s;
        string gpaStr, ageStr, idStr;
        if (getline(ss, idStr, '|') &&
            getline(ss, s.name, '|') &&
            getline(ss, ageStr, '|') &&
            getline(ss, gpaStr, '|') &&
            getline(ss, s.department)) {
            try {
                s.id  = stoi(idStr);
                s.age = stoi(ageStr);
                s.gpa = stod(gpaStr);
                students.push_back(s);
            } catch (...) { /* skip malformed lines */ }
        }
    }
    file.close();
    return students;
}

bool saveStudents(const vector<Student>& students) {
    ofstream file(DATA_FILE, ios::trunc);
    if (!file.is_open()) return false;
    for (const auto& s : students) {
        file << s.id << "|" << s.name << "|" << s.age << "|"
             << fixed << setprecision(2) << s.gpa << "|"
             << s.department << "\n";
    }
    file.close();
    return true;
}


bool idExists(const vector<Student>& students, int id) {
    for (const auto& s : students)
        if (s.id == id) return true;
    return false;
}

int nextAutoId(const vector<Student>& students) {
    int maxId = 1000;
    for (const auto& s : students)
        if (s.id > maxId) maxId = s.id;
    return maxId + 1;
}


void printTableHeader() {
    cout << "  " << left
         << setw(COL_ID)   << "ID"
         << setw(COL_NAME) << "Name"
         << setw(COL_AGE)  << "Age"
         << setw(COL_GPA)  << "GPA"
         << setw(COL_DEPT) << "Department"
         << "\n";
    printLine();
}

void printStudent(const Student& s) {
    cout << "  " << left
         << setw(COL_ID)   << s.id
         << setw(COL_NAME) << s.name
         << setw(COL_AGE)  << s.age
         << setw(COL_GPA)  << fixed << setprecision(2) << s.gpa
         << setw(COL_DEPT) << s.department
         << "\n";
}


int readInt(const string& prompt, int min = INT_MIN, int max = INT_MAX) {
    int value;
    while (true) {
        cout << prompt;
        if (cin >> value && value >= min && value <= max) {
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            return value;
        }
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "  [!] Invalid input. Please enter a number";
        if (min != INT_MIN || max != INT_MAX)
            cout << " between " << min << " and " << max;
        cout << ".\n";
    }
}

double readDouble(const string& prompt, double min = 0.0, double max = 4.0) {
    double value;
    while (true) {
        cout << prompt;
        if (cin >> value && value >= min && value <= max) {
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            return value;
        }
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "  [!] Invalid input. Enter a value between "
             << min << " and " << max << ".\n";
    }
}

string readString(const string& prompt, bool allowEmpty = false) {
    string value;
    while (true) {
        cout << prompt;
        getline(cin, value);
        // trim leading/trailing spaces
        size_t start = value.find_first_not_of(" \t");
        size_t end   = value.find_last_not_of(" \t");
        value = (start == string::npos) ? "" : value.substr(start, end - start + 1);
        if (allowEmpty || !value.empty()) return value;
        cout << "  [!] This field cannot be empty.\n";
    }
}


void addStudent(vector<Student>& students) {
    printHeader("ADD NEW STUDENT");

    Student s;
    s.id = nextAutoId(students);
    cout << "  Auto-assigned Student ID : " << s.id << "\n\n";

    s.name       = readString("  Name         : ");
    s.age        = readInt   ("  Age          : ", 5, 100);
    s.gpa        = readDouble("  GPA (0-4.0)  : ", 0.0, 4.0);
    s.department = readString("  Department   : ");

    students.push_back(s);

    if (saveStudents(students)) {
        cout << "\n  [✓] Student added successfully! (ID: " << s.id << ")\n";
    } else {
        cout << "\n  [!] Error saving to file.\n";
    }
    pauseScreen();
}


void displayAllStudents(const vector<Student>& students) {
    printHeader("ALL STUDENT RECORDS");

    if (students.empty()) {
        cout << "  No student records found.\n";
        pauseScreen();
        return;
    }

    printTableHeader();
    for (const auto& s : students)
        printStudent(s);

    printLine();
    cout << "  Total records: " << students.size() << "\n";
    pauseScreen();
}


void searchStudent(const vector<Student>& students) {
    printHeader("SEARCH STUDENT");

    cout << "  Search by:\n"
         << "    1. Student ID\n"
         << "    2. Name (partial match)\n\n";
    int choice = readInt("  Choice: ", 1, 2);

    bool found = false;

    if (choice == 1) {
        int id = readInt("  Enter Student ID: ");
        printTableHeader();
        for (const auto& s : students) {
            if (s.id == id) { printStudent(s); found = true; }
        }
    } else {
        string query = readString("  Enter name (or part of name): ");
        string lQuery = query;
        transform(lQuery.begin(), lQuery.end(), lQuery.begin(), ::tolower);

        printTableHeader();
        for (const auto& s : students) {
            string lName = s.name;
            transform(lName.begin(), lName.end(), lName.begin(), ::tolower);
            if (lName.find(lQuery) != string::npos) {
                printStudent(s);
                found = true;
            }
        }
    }

    printLine();
    if (!found) cout << "  No matching records found.\n";
    pauseScreen();
}


void updateStudent(vector<Student>& students) {
    printHeader("UPDATE STUDENT RECORD");

    int id = readInt("  Enter Student ID to update: ");

    for (auto& s : students) {
        if (s.id == id) {
            cout << "\n  Current record:\n";
            printTableHeader();
            printStudent(s);
            printLine();

            cout << "\n  Enter new values (press Enter to keep current):\n\n";

            // Name
            cout << "  Name [" << s.name << "]: ";
            string tmp; getline(cin, tmp);
            if (!tmp.empty()) {
                size_t st = tmp.find_first_not_of(" \t");
                size_t en = tmp.find_last_not_of(" \t");
                if (st != string::npos) s.name = tmp.substr(st, en - st + 1);
            }

            // Age
            cout << "  Age [" << s.age << "]: ";
            getline(cin, tmp);
            if (!tmp.empty()) {
                try { int v = stoi(tmp); if (v >= 5 && v <= 100) s.age = v; }
                catch (...) {}
            }

            // GPA
            cout << "  GPA [" << fixed << setprecision(2) << s.gpa << "]: ";
            getline(cin, tmp);
            if (!tmp.empty()) {
                try { double v = stod(tmp); if (v >= 0.0 && v <= 4.0) s.gpa = v; }
                catch (...) {}
            }

            // Department
            cout << "  Department [" << s.department << "]: ";
            getline(cin, tmp);
            if (!tmp.empty()) {
                size_t st = tmp.find_first_not_of(" \t");
                size_t en = tmp.find_last_not_of(" \t");
                if (st != string::npos) s.department = tmp.substr(st, en - st + 1);
            }

            if (saveStudents(students))
                cout << "\n  [✓] Record updated successfully!\n";
            else
                cout << "\n  [!] Error saving to file.\n";

            pauseScreen();
            return;
        }
    }

    cout << "\n  [!] Student with ID " << id << " not found.\n";
    pauseScreen();
}

void deleteStudent(vector<Student>& students) {
    printHeader("DELETE STUDENT RECORD");

    int id = readInt("  Enter Student ID to delete: ");

    for (auto it = students.begin(); it != students.end(); ++it) {
        if (it->id == id) {
            cout << "\n  Record to be deleted:\n";
            printTableHeader();
            printStudent(*it);
            printLine();

            cout << "\n  Are you sure? (y/n): ";
            char confirm;
            cin >> confirm;
            cin.ignore(numeric_limits<streamsize>::max(), '\n');

            if (tolower(confirm) == 'y') {
                students.erase(it);
                if (saveStudents(students))
                    cout << "\n  [✓] Student record deleted successfully.\n";
                else
                    cout << "\n  [!] Error saving to file.\n";
            } else {
                cout << "\n  [–] Deletion cancelled.\n";
            }
            pauseScreen();
            return;
        }
    }

    cout << "\n  [!] Student with ID " << id << " not found.\n";
    pauseScreen();
}

void showStatistics(const vector<Student>& students) {
    printHeader("STATISTICS");

    if (students.empty()) {
        cout << "  No records to analyse.\n";
        pauseScreen();
        return;
    }

    double totalGpa = 0.0, maxGpa = -1.0, minGpa = 5.0;
    int    totalAge = 0,   maxAge = 0,    minAge = 999;
    Student topStudent = students[0], bottomStudent = students[0];

    
    map<string, int> deptCount;  

    for (const auto& s : students) {
        totalGpa += s.gpa;
        totalAge += s.age;
        if (s.gpa > maxGpa) { maxGpa = s.gpa; topStudent    = s; }
        if (s.gpa < minGpa) { minGpa = s.gpa; bottomStudent = s; }
        if (s.age > maxAge)   maxAge = s.age;
        if (s.age < minAge)   minAge = s.age;
        deptCount[s.department]++;
    }

    size_t n = students.size();
    cout << "  Total Students   : " << n           << "\n";
    cout << "  Average GPA      : " << fixed << setprecision(2) << totalGpa / n << "\n";
    cout << "  Highest GPA      : " << maxGpa << "  (" << topStudent.name    << ")\n";
    cout << "  Lowest  GPA      : " << minGpa << "  (" << bottomStudent.name << ")\n";
    cout << "  Average Age      : " << fixed << setprecision(1) << (double)totalAge / n << "\n";
    cout << "  Age Range        : " << minAge << " - " << maxAge << "\n\n";

    cout << "  Students per Department:\n";
    printLine('-', 40);
    for (const auto& kv : deptCount)
        cout << "  " << left << setw(30) << kv.first << ": " << kv.second << "\n";

    pauseScreen();
}

void showMenu() {
    printHeader("STUDENT MANAGEMENT SYSTEM");
    cout << "  1.  Add Student\n"
         << "  2.  Display All Students\n"
         << "  3.  Search Student\n"
         << "  4.  Update Student\n"
         << "  5.  Delete Student\n"
         << "  6.  Statistics\n"
         << "  0.  Exit\n\n";
    printLine();
}

int main() {
    vector<Student> students = loadStudents();

    while (true) {
        showMenu();
        int choice = readInt("  Select option: ", 0, 6);

        switch (choice) {
            case 1: addStudent(students);           break;
            case 2: displayAllStudents(students);   break;
            case 3: searchStudent(students);        break;
            case 4: updateStudent(students);        break;
            case 5: deleteStudent(students);        break;
            case 6: showStatistics(students);       break;
            case 0:
                printHeader("GOODBYE");
                cout << "  Thank you for using the Student Management System.\n\n";
                return 0;
        }
    }
}