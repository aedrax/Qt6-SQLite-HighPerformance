# Qt6 SQLite High-Performance Demo
A reference implementation demonstrating how to setup a Modern C++ (C++20) and Qt 6 project using CMake. The core focus is demonstrating how to efficiently display, scroll through, and query a dataset of 5 million records stored in a SQLite database without blocking the UI or consuming excessive memory.

## 🚀 Key Features
- Modern Toolchain: Built with C++20 standards and CMake.

- Efficient Data Handling:

  - Uses `QSqlTableModel` with `QTableView` for native lazy-loading (only fetches rows as the user scrolls).

  - Demonstrates proper SQLite Indexing strategies for instant search results on millions of rows.

- Responsive UI: Search/Filter functionality that updates the view dynamically.

- Data Generator: Includes a threaded utility to generate a dummy database with 5,000,000 entries for testing.

## 🛠️ Prerequisites
- C++ Compiler: GCC 10+, Clang 10+, or MSVC 2019+ (Must support C++20).

- Qt 6 SDK: (Core, Gui, Widgets, Sql modules).

- CMake: Version 3.16 or higher.

- Ninja (Optional): Recommended for faster builds.

## 📦 Project Structure
```Plaintext
├── CMakeLists.txt          # Main CMake configuration
├── src/
│   ├── main.cpp            # Entry point
│   ├── MainWindow.cpp      # UI Logic
│   ├── MainWindow.h
│   └── db/
│       ├── DatabaseManager.cpp  # Handles connections & schema
│       └── DataGenerator.cpp    # Generates 5M rows (run once)
└── resources/
    └── schema.sql          # SQL setup scripts
```

## 🔧 Building and Running

### 1. Clone the Repository
```bash
git clone https://github.com/aedrax/Qt6-SQLite-HighPerformance.git
cd Qt6-SQLite-HighPerformance
```

### 2. Configure with CMake
```bash
# Create a build directory
mkdir build && cd build

# Configure (Replace "Ninja" with "Unix Makefiles" or "Visual Studio 17 2022" if preferred)
cmake -GNinja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="path/to/Qt6" ..
```

### 3. Build
```bash
cmake --build .
```

### 4. Run
On the first run, the application will detect that the database is missing and will generate the 5 million records. This may take 10-30 seconds depending on your disk speed.

```bash
./Qt6SQLiteDemo
```

## 🧠 Architectural Deep Dive
This project demonstrates several "Best Practices" for handling large datasets in Qt.

### 1. The CMake Setup (Modern C++)
We strictly enforce C++20 to utilize concepts and modern STL features. `CMakeLists.txt` snippet:

```cmake
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets Sql)

add_executable(Qt6SQLiteDemo src/main.cpp ...)
target_link_libraries(Qt6SQLiteDemo PRIVATE Qt6::Core Qt6::Sql Qt6::Widgets)
```

### 2. The "FetchMore" Pattern (Lazy Loading)
Instead of loading 5 million rows into a `std::vector` (which would consume GBs of RAM and freeze startup), we utilize Qt's Model/View architecture.

- View: `QTableView`

- Model: `QSqlTableModel`

The `QSqlTableModel` does not load all data. It defaults to fetching 256 rows. As the user drags the scrollbar, the View requests more data, and the Model calls `fetchMore()` internally to retrieve the next batch from SQLite.

### 3. SQLite Performance (The Secret Sauce)
The C++ code is only fast if the database is fast. We use Transactions for insertion and Indices for querying.

Insertion (Batching): To generate 5M rows quickly, we wrap insertions in a transaction:

```c++
QSqlDatabase::database().transaction();
// ... execute 5,000,000 INSERT statements ...
QSqlDatabase::database().commit();
```

Without transactions, SQLite waits for disk I/O on every row, which would take hours.

Querying (Indexing): The search feature filters by the `name` column. We apply a SQL index:

```sql
CREATE INDEX IF NOT EXISTS idx_name ON people(name);
```

Without this index, searching for "John" in 5 million rows requires a "Full Table Scan" (O(n)), causing UI freezes. With the index, lookup is logarithmic (O(log n)), returning results instantly.

### 4. Search Implementation
We use the `setFilter` method to leverage the SQL engine rather than filtering in C++.

```c++
// Bad: Iterating over rows in C++
// Good: Let SQLite do the work
void MainWindow::onSearchTextChanged(const QString &text) {
    if (text.isEmpty()) {
        m_model->setFilter("");
    } else {
        // Uses the 'idx_name' index for speed
        m_model->setFilter(std::format("name LIKE '{}%'", text.toStdString()).c_str());
    }
}
```

## 📝 Usage Guide
1. Launch: Wait for the generation progress bar to finish.

2. Scroll: Grab the scroll bar and drag it to the bottom. Notice memory usage remains low (approx 50-100MB) despite the row count.

3. Filter: Type in the search box (e.g., `User_400`). The table updates instantly.
