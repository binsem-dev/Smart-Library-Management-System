// SMART LIBRARY MANAGEMENT SYSTEM
// Contents | Books, members, loans, reports and automatic calendar dates.
// Staff manage records. Browse Library lets visitors read the catalog.
// Data is saved in binary files.
// This project used functions, arrays, C-strings, Pointers, structures and files.

#include <iostream>
#include <iomanip>
#include <fstream>
#include <cstring>
#include <cstdlib>
#include <ctime>
using namespace std;

/* Calendar dates are stored as whole days and this is used for getting real time from the computer and to do our projects closes to real library managment systems. We use this formula, <ctime> library from ineternet seaarch.*/
int getToday() {
    time_t now = time(NULL);
    return (now + 3 * 3600) / 86400;  // UTC+3 (Ethiopia)
}

void formatDate(int dayNumber, char result[11]) {
    time_t seconds = (time_t)dayNumber * 86400;
    tm date = *gmtime(&seconds);
    strftime(result, 11, "%d/%m/%Y", &date);
}

const bool CLEAR_SCREEN = true;
const int MAX_BOOKS = 100, MAX_MEMBERS = 100, MAX_LOANS = 5000;
const int LOAN_DAYS = 14, FINE_PER_DAY = 2, BORROW_LIMIT = 3;

// ---------- Structures ----------
struct Book {
    int id;
    char title[26];
    char author[18];
    char category[13];
    int total, available, deleted;
};

struct Member {
    int id;
    char name[26];
    char department[16];
    char phone[11];
    int fine;
};

struct Loan {
    int bookId, memberId, borrowDay, returnDay;
};

struct SystemData {
    int today;
    unsigned long passwordHash;
};

// ---------- Global data ----------
Book books[MAX_BOOKS];              int bookCount = 0;
Member members[MAX_MEMBERS];        int memberCount = 0;
Loan loans[MAX_LOANS];              int loanCount = 0;
int today = getToday();
unsigned long passwordHash = 0;

bool saveAll();

// ---------- Screen and input helpers ----------
void printLine(char ch = '-', int n = 80) {
    for (int i = 0; i < n; i++)
        cout << ch;
    cout << endl;
}

void clearScreen() {
    if (CLEAR_SCREEN) {
#ifdef _WIN32
        system("cls");
#else
        cout << "\n\n";
#endif
    }
}

int length(const char s[]) {
    return (int)strlen(s);
}

void readLine(const char prompt[], char text[], int size) {
    cout << prompt;
    text[0] = '\0';
    cin.getline(text, size);

    if (cin.eof() && text[0] == '\0') {
        cout << "\nInput ended. Saving and closing." << endl;
        saveAll();
        exit(0);
    }

    if (cin.fail()) {
        cin.clear();
        cin.ignore(1000, '\n');
        text[0] = '\0';
    }

    int n = length(text);
    if (n > 0 && text[n - 1] == '\r')
        text[n - 1] = '\0';
}

void pauseScreen() {
    char buffer[100];
    readLine("\nPress Enter to continue...", buffer, 100);
}

bool isNumber(const char s[]) {
    if (s[0] == '\0')
        return false;
    for (int i = 0; s[i] != '\0'; i++)
        if (s[i] < '0' || s[i] > '9')
            return false;
    return true;
}

bool isBlank(const char s[]) {
    for (int i = 0; s[i] != '\0'; i++)
        if (s[i] != ' ' && s[i] != '\t')
            return false;
    return true;
}

int readInt(const char prompt[]) {
    char buffer[100];
    while (true) {
        readLine(prompt, buffer, 100);
        if (isNumber(buffer) && length(buffer) <= 9)
            return atoi(buffer);
        cout << "Please enter a whole number (digits only)." << endl;
    }
}

void readText(const char prompt[], char text[], int maxLen) {
    char buffer[100];
    while (true) {
        readLine(prompt, buffer, 100);
        if (isBlank(buffer) || length(buffer) > maxLen)
            cout << "Enter 1 to " << maxLen << " characters." << endl;
        else {
            strcpy(text, buffer);
            return;
        }
    }
}

void keepOrChangeText(const char label[], char field[], int maxLen) {
    char buffer[100];
    while (true) {
        cout << label << " [" << field << "]: ";
        readLine("", buffer, 100);
        if (buffer[0] == '\0')
            return;
        if (isBlank(buffer) || length(buffer) > maxLen)
            cout << "Enter 1 to " << maxLen << " characters, or press Enter to keep it." << endl;
        else {
            strcpy(field, buffer);
            return;
        }
    }
}

bool readYesNo(const char prompt[]) {
    char buffer[100];
    readLine(prompt, buffer, 100);
    return buffer[0] == 'y' || buffer[0] == 'Y';
}

void toLowerCopy(const char source[], char dest[]) {
    int i = 0;
    while (source[i] != '\0') {
        char c = source[i];
        if (c >= 'A' && c <= 'Z')
            c = (char)(c + 32);
        dest[i] = c;
        i++;
    }
    dest[i] = '\0';
}

unsigned long hashPassword(const char text[]) {
    unsigned long h = 5381;
    for (int i = 0; text[i] != '\0'; i++)
        h = (h * 33 + (unsigned char)text[i]) % 1000003UL;
    return h;
}

// ---------- Finding things ----------
int findBook(int id) {
    for (int i = 0; i < bookCount; i++)
        if (books[i].id == id)
            return i;
    return -1;
}

int findMember(int id) {
    for (int i = 0; i < memberCount; i++)
        if (members[i].id == id)
            return i;
    return -1;
}

int askBook() {
    int i = findBook(readInt("Book ID: "));
    if (i == -1 || books[i].deleted) {
        cout << "Book not found." << endl;
        return -1;
    }
    return i;
}

int askMember() {
    int i = findMember(readInt("Member ID: "));
    if (i == -1)
        cout << "Member not found." << endl;
    return i;
}

int findActiveLoan(int bookId, int memberId) {
    for (int i = 0; i < loanCount; i++)
        if (loans[i].bookId == bookId && loans[i].memberId == memberId
            && loans[i].returnDay == -1)
            return i;
    return -1;
}

int lateDays(const Loan &l) {
    int late = getToday() - (l.borrowDay + LOAN_DAYS);
    return late > 0 ? late : 0;
}

int booksHeld(int memberId) {
    int count = 0;
    for (int i = 0; i < loanCount; i++)
        if (loans[i].memberId == memberId && loans[i].returnDay == -1)
            count++;
    return count;
}

bool hasOverdue(int memberId) {
    for (int i = 0; i < loanCount; i++)
        if (loans[i].memberId == memberId && loans[i].returnDay == -1
            && lateDays(loans[i]) > 0)
            return true;
    return false;
}

void getBookTitle(int bookId, char dest[]) {
    int i = findBook(bookId);
    if (i == -1 || books[i].deleted)
        strcpy(dest, "Deleted book");
    else
        strcpy(dest, books[i].title);
}

void getMemberName(int memberId, char dest[]) {
    int i = findMember(memberId);
    if (i == -1)
        strcpy(dest, "Unknown");
    else
        strcpy(dest, members[i].name);
}

// ---------- Saving and loading (binary files) ----------
bool saveRecords(const char filename[], const char *data, int recordSize, int count) {
    ofstream out(filename, ios::out | ios::binary);
    if (!out)
        return false;

    out.write((const char*)&count, sizeof(count));
    if (count > 0)
        out.write(data, count * recordSize);

    bool success = !out.fail();
    out.close();
    return success && !out.fail();
}

bool saveAll() {
    bool booksSaved = saveRecords("books.dat", (const char*)books, sizeof(Book), bookCount);
    bool membersSaved = saveRecords("members.dat", (const char*)members, sizeof(Member), memberCount);
    bool loansSaved = saveRecords("loans.dat", (const char*)loans, sizeof(Loan), loanCount);

    SystemData systemData;
    systemData.today = today;
    systemData.passwordHash = passwordHash;

    ofstream out("system.dat", ios::out | ios::binary);
    bool systemSaved = (bool)out;
    if (systemSaved) {
        out.write((const char*)&systemData, sizeof(systemData));
        systemSaved = !out.fail();
        out.close();
        systemSaved = systemSaved && !out.fail();
    }

    if (!(booksSaved && membersSaved && loansSaved && systemSaved)) {
        cout << "ERROR: could not save the data files." << endl;
        return false;
    }
    return true;
}

bool loadRecords(const char filename[], char *data, int recordSize,
                 int maxCount, int &count) {
    count = 0;
    ifstream in(filename, ios::in | ios::binary);
    if (!in)
        return true;

    int n = 0;
    in.read((char*)&n, sizeof(n));
    if (in.fail() || n < 0 || n > maxCount) {
        cout << "WARNING: " << filename << " is damaged." << endl;
        return false;
    }

    if (n > 0)
        in.read(data, n * recordSize);

    if (in.fail()) {
        cout << "WARNING: " << filename << " is damaged." << endl;
        return false;
    }

    count = n;
    in.close();
    return true;
}

void loadAll() {
    bool booksLoaded = loadRecords("books.dat", (char*)books, sizeof(Book), MAX_BOOKS, bookCount);
    bool membersLoaded = loadRecords("members.dat", (char*)members, sizeof(Member), MAX_MEMBERS, memberCount);
    bool loansLoaded = loadRecords("loans.dat", (char*)loans, sizeof(Loan), MAX_LOANS, loanCount);

    if (!(booksLoaded && membersLoaded && loansLoaded)) {
        cout << "Back up or repair the damaged data file, then run again." << endl;
        exit(1);
    }

    SystemData systemData;
    ifstream in("system.dat", ios::in | ios::binary);
    if (!in) {
        passwordHash = hashPassword("1234");
    }
    else {
        in.read((char*)&systemData, sizeof(systemData));
        if (in.fail()) {
            cout << "WARNING: system.dat is damaged." << endl;
            exit(1);
        }
        passwordHash = systemData.passwordHash;
        in.close();
    }
}

// ---------- Books ----------
void showBookHeader() {
    cout << left << setw(6) << "ID" << setw(26) << "Title" << setw(18) << "Author"
         << setw(13) << "Category" << right << setw(7) << "Total"
         << setw(11) << "Available" << "  " << left << setw(14) << "Status" << endl;
    printLine('-', 97);
}

void showBookRow(const Book &b) {
    cout << left << setw(6) << b.id << setw(26) << b.title << setw(18) << b.author
         << setw(13) << b.category << right << setw(7) << b.total
         << setw(11) << b.available << "  " << left << setw(14)
         << (b.available > 0 ? "Available" : "No copies") << endl;
}

bool bookMatches(const Book &b, int mode, const char key[]) {
    if (b.deleted)
        return false;
    if (mode == 1)
        return true;

    char lowerText[100];
    if (mode == 2) {
        if (isNumber(key) && length(key) <= 9 && atoi(key) == b.id)
            return true;
        toLowerCopy(b.title, lowerText);
        if (strstr(lowerText, key) != NULL)
            return true;
        toLowerCopy(b.author, lowerText);
        return strstr(lowerText, key) != NULL;
    }
    toLowerCopy(b.category, lowerText);
    return strstr(lowerText, key) != NULL;
}

void listBooks(int mode) {
    char raw[30], key[30];
    key[0] = '\0';

    if (mode == 2)
        readText("Search (ID, title or author): ", raw, 25);
    if (mode == 3)
        readText("Category: ", raw, 25);
    if (mode == 2 || mode == 3)
        toLowerCopy(raw, key);

    int titles = 0, copies = 0, available = 0;
    for (int i = 0; i < bookCount; i++)
        if (bookMatches(books[i], mode, key)) {
            titles++;
            copies += books[i].total;
            available += books[i].available;
        }

    cout << endl;
    if (titles == 0) {
        cout << "No books found." << endl;
        return;
    }

    if (mode == 1) cout << "--- ALL BOOKS ---" << endl;
    if (mode == 2) cout << "--- SEARCH RESULTS ---" << endl;
    if (mode == 3) cout << "--- BOOKS BY CATEGORY ---" << endl;

    showBookHeader();
    for (int i = 0; i < bookCount; i++)
        if (bookMatches(books[i], mode, key))
            showBookRow(books[i]);

    printLine('-', 97);
    cout << "Titles: " << titles << "   Copies: " << copies
         << "   Available: " << available << endl;
}

void addBook() {
    if (bookCount >= MAX_BOOKS) {
        cout << "The book list is full." << endl;
        return;
    }

    int id = readInt("New book ID: ");
    if (id < 1 || findBook(id) != -1) {
        cout << "The ID must be positive and never used before." << endl;
        return;
    }

    Book newBook;
    newBook.id = id;
    readText("Title (max 25): ", newBook.title, 25);
    readText("Author (max 17): ", newBook.author, 17);
    readText("Category (max 12): ", newBook.category, 12);

    do {
        newBook.total = readInt("Copies (1-99): ");
        if (newBook.total < 1 || newBook.total > 99)
            cout << "Enter 1 to 99 copies." << endl;
    } while (newBook.total < 1 || newBook.total > 99);

    newBook.available = newBook.total;
    newBook.deleted = 0;
    books[bookCount++] = newBook;
    saveAll();
    cout << "Book added successfully." << endl;
}

void editBook() {
    int i = askBook();
    if (i == -1)
        return;

    int borrowedCopies = books[i].total - books[i].available;
    cout << "Press Enter to keep the old value." << endl;
    keepOrChangeText("Title", books[i].title, 25);
    keepOrChangeText("Author", books[i].author, 17);
    keepOrChangeText("Category", books[i].category, 12);

    char buffer[100];
    while (true) {
        cout << "Total copies [" << books[i].total << "]: ";
        readLine("", buffer, 100);
        if (buffer[0] == '\0')
            break;

        int n = 0;
        if (isNumber(buffer) && length(buffer) <= 9)
            n = atoi(buffer);

        if (n >= 1 && n <= 99 && n >= borrowedCopies) {
            books[i].total = n;
            break;
        }
        cout << "Enter 1 to 99 copies, and not below the " << borrowedCopies << " borrowed." << endl;
    }

    books[i].available = books[i].total - borrowedCopies;
    saveAll();
    cout << "Book updated." << endl;
}

void deleteBook() {
    int i = askBook();
    if (i == -1)
        return;

    if (books[i].available < books[i].total) {
        cout << "Cannot delete: a copy is borrowed." << endl;
        return;
    }

    if (!readYesNo("Are you sure? (yes/no): "))
        return;

    books[i].deleted = 1;
    saveAll();
    cout << "Book deleted." << endl;
}

void checkAvailability() {
    char input[30], key[30];
    readText("Enter book title, ID, or author: ", input, 25);
    toLowerCopy(input, key);

    int matches = 0;
    for (int i = 0; i < bookCount; i++) {
        if (!bookMatches(books[i], 2, key))
            continue;
        if (matches == 0) {
            cout << "\n=== BOOK AVAILABILITY ===" << endl;
            showBookHeader();
        }
        showBookRow(books[i]);
        matches++;
    }

    if (matches == 0)
        cout << "No matching books found." << endl;
    else
        printLine('-', 97);
}

// ---------- Members ----------
void showMemberHeader() {
    cout << left << setw(7) << "ID" << setw(26) << "Name" << setw(17) << "Department"
         << setw(12) << "Phone" << right << setw(7) << "Books" << setw(8) << "Fine" << endl;
    printLine('-', 77);
}

void showMemberRow(const Member &m) {
    cout << left << setw(7) << m.id << setw(26) << m.name << setw(17) << m.department
         << setw(12) << m.phone << right << setw(7) << booksHeld(m.id)
         << setw(8) << m.fine << endl;
}

void readPhone(char phone[]) {
    char buffer[100];
    while (true) {
        readLine("Phone (10 digits): ", buffer, 100);
        if (isNumber(buffer) && length(buffer) == 10) {
            strcpy(phone, buffer);
            return;
        }
        cout << "Enter exactly 10 digits." << endl;
    }
}

void registerMember() {
    if (memberCount >= MAX_MEMBERS) {
        cout << "The member list is full." << endl;
        return;
    }

    int id = readInt("New member ID: ");
    if (id < 1 || findMember(id) != -1) {
        cout << "The ID must be positive and unused." << endl;
        return;
    }

    Member newMember;
    newMember.id = id;
    readText("Full name (max 25): ", newMember.name, 25);
    readText("Department (max 15): ", newMember.department, 15);
    readPhone(newMember.phone);
    newMember.fine = 0;

    members[memberCount++] = newMember;
    saveAll();
    cout << "Member registered successfully." << endl;
}

void viewMembers() {
    if (memberCount == 0) {
        cout << "No members yet." << endl;
        return;
    }

    cout << "\n--- ALL MEMBERS ---" << endl;
    showMemberHeader();
    for (int i = 0; i < memberCount; i++)
        showMemberRow(members[i]);

    printLine('-', 77);
    cout << "Members: " << memberCount << endl;
}

void memberHistory() {
    int memberIndex = askMember();
    if (memberIndex == -1)
        return;

    char title[30];
    int found = 0;

    for (int i = 0; i < loanCount; i++) {
        if (loans[i].memberId != members[memberIndex].id)
            continue;

        if (found == 0) {
            cout << "\nHistory of " << members[memberIndex].name << endl;
            cout << left << setw(26) << "Book" << right << setw(12) << "Borrowed"
                 << setw(12) << "Due" << setw(15) << "Returned" << endl;
            printLine('-', 65);
        }

        getBookTitle(loans[i].bookId, title);
        char borrowDate[11], dueDate[11];
        formatDate(loans[i].borrowDay, borrowDate);
        formatDate(loans[i].borrowDay + LOAN_DAYS, dueDate);

        cout << left << setw(26) << title << right << setw(12) << borrowDate
             << setw(12) << dueDate;

        if (loans[i].returnDay == -1)
            cout << setw(15) << "not returned" << endl;
        else {
            char returnDate[11];
            formatDate(loans[i].returnDay, returnDate);
            cout << setw(15) << returnDate << endl;
        }
        found++;
    }

    if (found == 0)
        cout << "This member has no borrowing history." << endl;
}

void payFine() {
    int memberIndex = askMember();
    if (memberIndex == -1)
        return;

    if (members[memberIndex].fine == 0) {
        cout << "This member owes nothing." << endl;
        return;
    }

    cout << members[memberIndex].name << " owes " << members[memberIndex].fine << " birr." << endl;
    int pay = readInt("Amount paid: ");

    if (pay < 1 || pay > members[memberIndex].fine) {
        cout << "Invalid amount." << endl;
        return;
    }

    members[memberIndex].fine -= pay;
    saveAll();

    if (members[memberIndex].fine == 0)
        cout << "Fine paid in full. The member can borrow again." << endl;
    else
        cout << "Payment received. Remaining fine: " << members[memberIndex].fine << " birr." << endl;
}

void editMember() {
    int i = askMember();
    if (i == -1)
        return;

    cout << "Press Enter to keep the old value." << endl;
    keepOrChangeText("Name", members[i].name, 25);
    keepOrChangeText("Department", members[i].department, 15);

    char buffer[100];
    while (true) {
        cout << "Phone [" << members[i].phone << "]: ";
        readLine("", buffer, 100);

        if (buffer[0] == '\0')
            break;

        if (isNumber(buffer) && length(buffer) == 10) {
            strcpy(members[i].phone, buffer);
            break;
        }
        cout << "Enter exactly 10 digits, or press Enter to keep it." << endl;
    }

    saveAll();
    cout << "Member updated." << endl;
}

// ---------- Borrow and return ----------
void borrowBook() {
    today = getToday();

    int memberIndex = askMember();
    if (memberIndex == -1)
        return;

    int bookIndex = askBook();
    if (bookIndex == -1)
        return;

    if (members[memberIndex].fine > 0) {
        cout << "Cannot borrow: " << members[memberIndex].name << " has an unpaid fine of "
             << members[memberIndex].fine << " birr." << endl;
        cout << "Please pay the fine first (Members menu, option 4)." << endl;
    }
    else if (hasOverdue(members[memberIndex].id))
        cout << "Cannot borrow: return the overdue book first." << endl;
    else if (booksHeld(members[memberIndex].id) >= BORROW_LIMIT)
        cout << "Cannot borrow: the limit of " << BORROW_LIMIT << " books is reached." << endl;
    else if (findActiveLoan(books[bookIndex].id, members[memberIndex].id) != -1)
        cout << "The member already has this book." << endl;
    else if (books[bookIndex].available < 1)
        cout << "Sorry, \"" << books[bookIndex].title << "\" has no copies available." << endl;
    else if (loanCount >= MAX_LOANS)
        cout << "The loan list is full." << endl;
    else {
        loans[loanCount].bookId = books[bookIndex].id;
        loans[loanCount].memberId = members[memberIndex].id;
        loans[loanCount].borrowDay = today;
        loans[loanCount].returnDay = -1;
        loanCount++;

        books[bookIndex].available--;
        saveAll();

        cout << "Borrowed: \"" << books[bookIndex].title << "\" by " << books[bookIndex].author << endl;
        cout << "Member: " << members[memberIndex].name << " (books held: "
             << booksHeld(members[memberIndex].id) << " of " << BORROW_LIMIT << ")" << endl;

        char borrowDate[11], dueDate[11];
        formatDate(today, borrowDate);
        formatDate(today + LOAN_DAYS, dueDate);

        cout << "Borrow date: " << borrowDate << "     Due date: " << dueDate << endl;
        cout << "Copies left: " << books[bookIndex].available << endl;
    }
}

void returnBook() {
    today = getToday();

    int memberIndex = askMember();
    if (memberIndex == -1)
        return;

    int bookIndex = askBook();
    if (bookIndex == -1)
        return;

    int loanIndex = findActiveLoan(books[bookIndex].id, members[memberIndex].id);
    if (loanIndex == -1) {
        cout << "This member has no active loan for this book." << endl;
        return;
    }

    int late = lateDays(loans[loanIndex]);
    int fine = late * FINE_PER_DAY;

    loans[loanIndex].returnDay = today;
    books[bookIndex].available++;
    members[memberIndex].fine += fine;
    saveAll();

    cout << "Returned: \"" << books[bookIndex].title << "\"" << endl;

    if (late > 0) {
        char returnDate[11], dueDate[11];
        formatDate(today, returnDate);
        formatDate(loans[loanIndex].borrowDay + LOAN_DAYS, dueDate);

        cout << "Returned on " << returnDate << ", due " << dueDate
             << ": " << late << " days late." << endl;
        cout << "Fine added: " << fine << " birr (" << late << " days x "
             << FINE_PER_DAY << " birr)" << endl;
    }
    else
        cout << "Returned on time. No fine." << endl;
}

void showLoans() {
    char title[30], name[30];
    int found = 0;

    for (int i = 0; i < loanCount; i++) {
        if (loans[i].returnDay != -1)
            continue;

        if (found == 0) {
            char todayDate[11];
            formatDate(getToday(), todayDate);
            cout << "\n--- CURRENT LOANS (" << todayDate << ") ---" << endl;
            cout << left << setw(26) << "Book" << setw(26) << "Member" << right
                 << setw(12) << "Borrowed" << setw(12) << "Due" << "  Status" << endl;
            printLine('-', 94);
        }

        getBookTitle(loans[i].bookId, title);
        getMemberName(loans[i].memberId, name);

        int late = lateDays(loans[i]);
        char borrowDate[11], dueDate[11];
        formatDate(loans[i].borrowDay, borrowDate);
        formatDate(loans[i].borrowDay + LOAN_DAYS, dueDate);

        cout << left << setw(26) << title << setw(26) << name << right
             << setw(12) << borrowDate << setw(12) << dueDate << "  ";

        if (late > 0)
            cout << "OVERDUE " << late << " day(s)" << endl;
        else
            cout << "OK" << endl;

        found++;
    }

    if (found == 0)
        cout << "No current loans." << endl;
    else {
        printLine('-', 94);
        cout << "Loans out: " << found << endl;
    }
}

// ---------- Reports ----------
void popularTop5() {
    int borrowCounts[MAX_BOOKS];
    bool alreadyShown[MAX_BOOKS];

    for (int i = 0; i < bookCount; i++) {
        borrowCounts[i] = 0;
        alreadyShown[i] = false;

        for (int j = 0; j < loanCount; j++)
            if (loans[j].bookId == books[i].id)
                borrowCounts[i]++;
    }

    int shown = 0;
    while (shown < 5) {
        int best = -1;

        for (int i = 0; i < bookCount; i++) {
            if (alreadyShown[i] || books[i].deleted || borrowCounts[i] == 0)
                continue;
            if (best == -1 || borrowCounts[i] > borrowCounts[best])
                best = i;
        }

        if (best == -1)
            break;

        alreadyShown[best] = true;

        if (shown == 0) {
            cout << "\n--- MOST POPULAR BOOKS ---" << endl;
            cout << left << setw(6) << "Rank" << setw(26) << "Title" << setw(18) << "Author"
                 << right << setw(8) << "Times" << endl;
            printLine('-', 58);
        }

        shown++;
        cout << left << setw(6) << shown << setw(26) << books[best].title
             << setw(18) << books[best].author << right << setw(8) << borrowCounts[best] << endl;
    }

    if (shown == 0)
        cout << "No books have been borrowed yet." << endl;
    else
        cout << "(Books that were never borrowed are not listed.)" << endl;
}

void overdueReport() {
    char title[30], name[30];
    int found = 0, totalFine = 0;

    for (int i = 0; i < loanCount; i++) {
        if (loans[i].returnDay != -1 || lateDays(loans[i]) == 0)
            continue;

        if (found == 0) {
            char todayDate[11];
            formatDate(getToday(), todayDate);
            cout << "\n--- OVERDUE BOOKS (" << todayDate << ") ---" << endl;
            cout << left << setw(26) << "Book" << setw(26) << "Member" << right
                 << setw(12) << "Due" << setw(6) << "Late" << setw(12) << "Fine (birr)" << endl;
            printLine('-', 82);
        }

        getBookTitle(loans[i].bookId, title);
        getMemberName(loans[i].memberId, name);

        int late = lateDays(loans[i]);
        char dueDate[11];
        formatDate(loans[i].borrowDay + LOAN_DAYS, dueDate);

        cout << left << setw(26) << title << setw(26) << name << right
             << setw(12) << dueDate << setw(6) << late
             << setw(12) << late * FINE_PER_DAY << endl;

        totalFine += late * FINE_PER_DAY;
        found++;
    }

    if (found == 0)
        cout << "\nNo overdue books." << endl;
    else {
        printLine('-', 82);
        cout << "Fines if all are returned today: " << totalFine << " birr" << endl;
    }

    int membersOwing = 0, totalUnpaid = 0;
    for (int i = 0; i < memberCount; i++) {
        if (members[i].fine > 0) {
            if (membersOwing == 0) {
                cout << "\n--- UNPAID FINES ---" << endl;
                showMemberHeader();
            }
            showMemberRow(members[i]);
            totalUnpaid += members[i].fine;
            membersOwing++;
        }
    }

    if (membersOwing == 0)
        cout << "\nNo unpaid fines." << endl;
    else {
        printLine('-', 77);
        cout << "Total unpaid fines: " << totalUnpaid << " birr" << endl;
    }
}

// ---------- System ----------
void changePassword() {
    char oldPass[100], newPass[100], again[100];

    readLine("Old password: ", oldPass, 100);
    if (hashPassword(oldPass) != passwordHash) {
        cout << "Wrong password." << endl;
        return;
    }

    readLine("New password: ", newPass, 100);
    if (length(newPass) < 4 || strchr(newPass, ' ') != NULL
        || hashPassword(newPass) == passwordHash) {
        cout << "Use at least 4 characters, no spaces, and not the old password." << endl;
        return;
    }

    readLine("Type it again: ", again, 100);
    if (strcmp(newPass, again) != 0) {
        cout << "The passwords do not match." << endl;
        return;
    }

    passwordHash = hashPassword(newPass);
    saveAll();
    cout << "Password changed." << endl;
}

void addDemoBook(int id, const char title[], const char author[],
                 const char category[], int copies) {
    Book newBook;
    newBook.id = id;
    strcpy(newBook.title, title);
    strcpy(newBook.author, author);
    strcpy(newBook.category, category);
    newBook.total = copies;
    newBook.available = copies;
    newBook.deleted = 0;
    books[bookCount++] = newBook;
}

void addDemoMember(int id, const char name[], const char department[], const char phone[]) {
    Member newMember;
    newMember.id = id;
    strcpy(newMember.name, name);
    strcpy(newMember.department, department);
    strcpy(newMember.phone, phone);
    newMember.fine = 0;
    members[memberCount++] = newMember;
}

void addDemoLoan(int bookId, int memberId, int borrowDay) {
    int bookIndex = findBook(bookId);
    if (bookIndex == -1 || loanCount >= MAX_LOANS || books[bookIndex].available < 1)
        return;

    loans[loanCount].bookId = bookId;
    loans[loanCount].memberId = memberId;
    loans[loanCount].borrowDay = borrowDay;
    loans[loanCount].returnDay = -1;
    loanCount++;
    books[bookIndex].available--;
}

void loadDemoData() {
    if (bookCount > 0 || memberCount > 0 || loanCount > 0) {
        cout << "Demo data can only be loaded into an empty library." << endl;
        return;
    }

    if (bookCount + 5 > MAX_BOOKS || memberCount + 3 > MAX_MEMBERS
        || loanCount + 2 > MAX_LOANS) {
        cout << "Not enough space to load demo data." << endl;
        return;
    }

    if (!readYesNo("Load demo books, members and loans? (yes/no): "))
        return;

    addDemoBook(101, "Learning C++", "A. Bekele", "Programming", 2);
    addDemoBook(102, "Database Basics", "M. Tadesse", "Computing", 1);
    addDemoBook(103, "Ethiopian History", "T. Alemu", "History", 3);
    addDemoBook(104, "Data Structures", "S. Kebede", "Programming", 2);
    addDemoBook(105, "World Geography", "L. Haile", "Geography", 2);

    addDemoMember(2001, "Selam Kebede", "Software Eng", "0911234567");
    addDemoMember(2002, "Dawit Mulugeta", "Computer Sci", "0922345678");
    addDemoMember(2003, "Hana Tesfaye", "Cyber Security", "0933456789");

    today = getToday();
    addDemoLoan(101, 2001, today - 19);
    addDemoLoan(102, 2002, today - 2);

    saveAll();
    cout << "Demo data loaded: 5 books, 3 members, 2 loans. Dates relative to today." << endl;
}

bool login() {
    char user[100], pass[100];

    cout << "=== STAFF LOGIN ===" << endl;
    if (passwordHash == hashPassword("1234"))
        cout << "(Default login: admin / 1234. Change it in the System menu.)" << endl;

    for (int attempt = 1; attempt <= 3; attempt++) {
        readLine("Username: ", user, 100);
        readLine("Password: ", pass, 100);

        if (strcmp(user, "admin") == 0 && hashPassword(pass) == passwordHash)
            return true;

        cout << "Wrong username or password. Attempts left: " << 3 - attempt << endl;
    }

    return false;
}

// ---------- Menus ----------
int showMenu(const char text[]) {
    today = getToday();
    clearScreen();

    printLine('=', 40);
    char todayDate[11];
    formatDate(today, todayDate);
    cout << "Today: " << todayDate << endl;
    printLine('=', 40);
    cout << text;
    printLine('=', 40);

    return readInt("Enter your choice: ");
}

void booksMenu() {
    int menuChoice;
    do {
        menuChoice = showMenu("=== BOOK MANAGEMENT ===\n1. Add Book\n2. View All Books\n3. Search Books\n"
                     "4. Search by Category\n5. Edit Book\n6. Delete Book\n0. Back\n");

        if (menuChoice == 1) addBook();
        else if (menuChoice == 2) listBooks(1);
        else if (menuChoice == 3) listBooks(2);
        else if (menuChoice == 4) listBooks(3);
        else if (menuChoice == 5) editBook();
        else if (menuChoice == 6) deleteBook();
        else if (menuChoice != 0) cout << "Invalid choice." << endl;

        if (menuChoice != 0)
            pauseScreen();
    } while (menuChoice != 0);
}

void membersMenu() {
    int menuChoice;
    do {
        menuChoice = showMenu("--- MEMBERS ---\n1. Register a member\n2. View all members\n"
                     "3. Member history\n4. Pay a fine\n5. Edit a member\n0. Back\n");

        if (menuChoice == 1) registerMember();
        else if (menuChoice == 2) viewMembers();
        else if (menuChoice == 3) memberHistory();
        else if (menuChoice == 4) payFine();
        else if (menuChoice == 5) editMember();
        else if (menuChoice != 0) cout << "Invalid choice." << endl;

        if (menuChoice != 0)
            pauseScreen();
    } while (menuChoice != 0);
}

void borrowMenu() {
    int menuChoice;
    do {
        menuChoice = showMenu("--- BORROW / RETURN ---\n1. Borrow a book\n2. Return a book\n"
                     "3. Show current loans\n0. Back\n");

        if (menuChoice == 1) borrowBook();
        else if (menuChoice == 2) returnBook();
        else if (menuChoice == 3) showLoans();
        else if (menuChoice != 0) cout << "Invalid choice." << endl;

        if (menuChoice != 0)
            pauseScreen();
    } while (menuChoice != 0);
}

void reportsMenu() {
    int menuChoice;
    do {
        menuChoice = showMenu("--- REPORTS ---\n1. Most popular books (top 5)\n"
                     "2. Overdue books and fines\n0. Back\n");

        if (menuChoice == 1) popularTop5();
        else if (menuChoice == 2) overdueReport();
        else if (menuChoice != 0) cout << "Invalid choice." << endl;

        if (menuChoice != 0)
            pauseScreen();
    } while (menuChoice != 0);
}

void systemMenu() {
    int menuChoice;
    do {
        menuChoice = showMenu("--- SYSTEM ---\n1. Change password\n"
                     "2. Load demo data\n3. Save data now\n0. Back\n");

        if (menuChoice == 1) changePassword();
        else if (menuChoice == 2) loadDemoData();
        else if (menuChoice == 3) {
            if (saveAll())
                cout << "Data saved." << endl;
        }
        else if (menuChoice != 0) cout << "Invalid choice." << endl;

        if (menuChoice != 0)
            pauseScreen();
    } while (menuChoice != 0);
}

void staffDashboard() {
    int titles = 0, copies = 0, available = 0;
    int active = 0, overdue = 0;

    for (int i = 0; i < bookCount; i++) {
        if (books[i].deleted)
            continue;
        titles++;
        copies += books[i].total;
        available += books[i].available;
    }

    for (int i = 0; i < loanCount; i++) {
        if (loans[i].returnDay != -1)
            continue;
        active++;
        if (lateDays(loans[i]) > 0)
            overdue++;
    }

    cout << "\n=== STAFF DASHBOARD ===" << endl;
    printLine('-', 40);
    cout << "Book titles        : " << titles << endl;
    cout << "Total copies       : " << copies << endl;
    cout << "Available copies   : " << available << endl;
    cout << "Registered members : " << memberCount << endl;
    cout << "Active loans       : " << active << endl;
    cout << "Overdue loans      : " << overdue << endl;
    printLine('-', 40);
}

void staffMenu() {
    int menuChoice;
    do {
        menuChoice = showMenu("=== STAFF MENU ===\n1. Books\n2. Members\n3. Borrow / Return\n"
                     "4. Reports\n5. System\n6. Staff Dashboard\n0. Log out\n");

        if (menuChoice == 1) booksMenu();
        else if (menuChoice == 2) membersMenu();
        else if (menuChoice == 3) borrowMenu();
        else if (menuChoice == 4) reportsMenu();
        else if (menuChoice == 5) systemMenu();
        else if (menuChoice == 6) {
            staffDashboard();
            pauseScreen();
        }
        else if (menuChoice != 0) {
            cout << "Invalid choice." << endl;
            pauseScreen();
        }
    } while (menuChoice != 0);
}

void browseLibraryMenu() {
    int menuChoice;
    do {
        menuChoice = showMenu("=== BROWSE LIBRARY ===\n1. View All Books\n2. Search Books\n"
                     "3. Search by Category\n4. Check Book Availability\n0. Back\n");

        if (menuChoice == 1) listBooks(1);
        else if (menuChoice == 2) listBooks(2);
        else if (menuChoice == 3) listBooks(3);
        else if (menuChoice == 4) checkAvailability();
        else if (menuChoice != 0) cout << "Invalid choice." << endl;

        if (menuChoice != 0)
            pauseScreen();
    } while (menuChoice != 0);
}

// ---------- MAIN ----------
int main() {
    loadAll();

    int menuChoice;
    do {
        menuChoice = showMenu("=== SMART LIBRARY MANAGEMENT SYSTEM ===\n1. Staff Login\n2. Browse Library\n"
                     "0. Save and Exit\n");

        if (menuChoice == 1) {
            clearScreen();
            if (login())
                staffMenu();
            else {
                cout << "Too many wrong tries. The program will close." << endl;
                saveAll();
                return 0;
            }
        }
        else if (menuChoice == 2)
            browseLibraryMenu();
        else if (menuChoice != 0) {
            cout << "Invalid choice." << endl;
            pauseScreen();
        }
    } while (menuChoice != 0);

    saveAll();
    cout << "Data saved. Goodbye!" << endl;
    return 0;
}
