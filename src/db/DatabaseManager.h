#ifndef DATABASEMANAGER_H
#define DATABASEMANAGER_H

#include <QObject>
#include <QSqlDatabase>
#include <QString>

/**
 * @brief Manages SQLite database connections, schema creation, and index management.
 * 
 * Responsible for database lifecycle management including:
 * - Opening/closing database connections
 * - Creating schema from resources/schema.sql
 * - Creating indices for search optimization
 * - Providing database access to other components
 */
class DatabaseManager : public QObject
{
    Q_OBJECT

public:
    explicit DatabaseManager(QObject *parent = nullptr);
    ~DatabaseManager() override;

    /**
     * @brief Initialize database connection and schema.
     * @param dbPath Path to database file. If empty, uses default "demo_data.db" in current directory.
     * @return true if initialization succeeded, false otherwise.
     */
    bool initialize(const QString &dbPath = QString());

    /**
     * @brief Get the database connection.
     * @return QSqlDatabase instance for this manager's connection.
     */
    QSqlDatabase database() const;

    /**
     * @brief Check if database has any data in the demo_data table.
     * @return true if records exist, false otherwise.
     */
    bool hasData() const;

    /**
     * @brief Get the total record count in demo_data table.
     * @return Number of records, or 0 if table is empty or error occurred.
     */
    qint64 recordCount() const;

    /**
     * @brief Get the last error message.
     * @return Description of the last error, or empty string if no error.
     */
    QString lastError() const;

signals:
    /**
     * @brief Emitted when a database error occurs.
     * @param error Description of the error.
     */
    void errorOccurred(const QString &error);

private:
    /**
     * @brief Open database connection to the specified path.
     * @param dbPath Path to the database file.
     * @return true if connection opened successfully.
     */
    bool openDatabase(const QString &dbPath);

    /**
     * @brief Create database schema from resources/schema.sql.
     * @return true if schema created successfully.
     */
    bool createSchema();

    /**
     * @brief Create indices for search optimization.
     * @return true if indices created successfully.
     */
    bool createIndices();

    QString m_connectionName;
    QString m_lastError;
    QString m_dbPath;
};

#endif // DATABASEMANAGER_H
