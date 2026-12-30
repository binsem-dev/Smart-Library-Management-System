# Smart-Library-Management-System
A C++ librarya# Smart Library Management System

A console-based C++ project for managing library books, members, borrowing, returns, and fines.

## Features

- Staff login
- Add, edit, and delete books
- Search by title, ID, author, or category
- Register and manage members
- Borrow and return books
- Automatic dates using Ethiopia time (UTC+3)
- Automatic overdue fine calculation
- Staff dashboard
- Book availability checking
- Popular books and overdue reports
- Binary file saving and loading

## C++ Concepts Used

- Functions
- Arrays
- Structures
- C-style Strings
- Pointers and References
- Conditional Statements
- Loops
- Binary File Handling
- Date and Time Handling

## How to Run

Compile using g++

```bash
g++ -std=c++98 Smart_Library_Management_System.cpp -o library
```

Run on Windows

```powershell
.\library.exe
```

## Default Staff Login

- Username: `admin`
- Password: `1234`

## Project Rules

- Loan period: 14 days
- Fine: 2 birr per overdue day
- Borrowing limit: 3 books per member

## Data Storage

The system uses binary files to save books, members, loans, and system settings. management system with book management, borrowing, returns, fines, and automatic dates.
