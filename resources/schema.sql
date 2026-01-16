-- Main data table for demonstration
CREATE TABLE IF NOT EXISTS demo_data (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    name TEXT NOT NULL,
    description TEXT,
    category TEXT NOT NULL,
    value REAL NOT NULL,
    quantity INTEGER NOT NULL,
    created_at TEXT NOT NULL DEFAULT (datetime('now')),
    updated_at TEXT NOT NULL DEFAULT (datetime('now'))
);

-- Indices for search and filter performance
CREATE INDEX IF NOT EXISTS idx_demo_data_name ON demo_data(name);
CREATE INDEX IF NOT EXISTS idx_demo_data_category ON demo_data(category);
CREATE INDEX IF NOT EXISTS idx_demo_data_value ON demo_data(value);
CREATE INDEX IF NOT EXISTS idx_demo_data_created_at ON demo_data(created_at);

-- Composite index for common filter combinations
CREATE INDEX IF NOT EXISTS idx_demo_data_category_value ON demo_data(category, value);
