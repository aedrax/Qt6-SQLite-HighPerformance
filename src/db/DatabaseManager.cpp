#include "DatabaseManager.h"

#include <QCoreApplication>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSqlError>
#include <QSqlQuery>
#include <QTextStream>
#include <QUuid>

namespace {
    constexpr const char* DEFAULT_DB_NAME = "demo_data.db";
    constexpr const char* TABLE_NAME = "demo_data";
}

DatabaseManager::DatabaseManager(QObject *parent)
    : QObject(parent)
    , m_connectionName(QUuid::createUuid().toString(QUuid::WithoutBraces))
{
}

DatabaseManager::~DatabaseManager()
{
    // Close and remove the database connection
    if (QSqlDatabase::contains(m_connectionName)) {
        {
            QSqlDatabase db = QSqlDatabase::database(m_connectionName);
            if (db.isOpen()) {
                db.close();
            }
        }
        QSqlDatabase::removeDatabase(m_connectionName);
    }
}

bool DatabaseManager::initialize(const QString &dbPath)
{
    // Determine the database path
    QString path = dbPath;
    if (path.isEmpty()) {
        path = QDir::currentPath() + QDir::separator() + DEFAULT_DB_NAME;
    }

    // Open the database connection
    if (!openDatabase(path)) {
        return false;
    }

    // Create schema (tables)
    if (!createSchema()) {
        return false;
    }

    // Create indices for search optimization
    if (!createIndices()) {
        return false;
    }

    m_dbPath = path;
    return true;
}

QSqlDatabase DatabaseManager::database() const
{
    return QSqlDatabase::database(m_connectionName);
}

bool DatabaseManager::hasData() const
{
    return recordCount() > 0;
}

qint64 DatabaseManager::recordCount() const
{
    QSqlDatabase db = database();
    if (!db.isOpen()) {
        return 0;
    }

    QSqlQuery query(db);
    if (!query.exec(QStringLiteral("SELECT COUNT(*) FROM %1").arg(TABLE_NAME))) {
        qWarning() << "Failed to get record count:" << query.lastError().text();
        return 0;
    }

    if (query.next()) {
        return query.value(0).toLongLong();
    }

    return 0;
}

QString DatabaseManager::lastError() const
{
    return m_lastError;
}

bool DatabaseManager::openDatabase(const QString &dbPath)
{
    // Create a new database connection with unique name
    QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), m_connectionName);
    
    if (!db.isValid()) {
        m_lastError = QStringLiteral("Failed to create SQLite database driver");
        emit errorOccurred(m_lastError);
        return false;
    }

    db.setDatabaseName(dbPath);

    // Ensure parent directory exists
    QFileInfo fileInfo(dbPath);
    QDir dir = fileInfo.absoluteDir();
    if (!dir.exists()) {
        if (!dir.mkpath(QStringLiteral("."))) {
            m_lastError = QStringLiteral("Failed to create directory: %1").arg(dir.absolutePath());
            emit errorOccurred(m_lastError);
            return false;
        }
    }

    // Open the database (creates file if it doesn't exist)
    if (!db.open()) {
        m_lastError = QStringLiteral("Failed to open database: %1").arg(db.lastError().text());
        emit errorOccurred(m_lastError);
        return false;
    }

    qDebug() << "Database opened successfully:" << dbPath;
    return true;
}

bool DatabaseManager::createSchema()
{
    QSqlDatabase db = database();
    if (!db.isOpen()) {
        m_lastError = QStringLiteral("Database is not open");
        emit errorOccurred(m_lastError);
        return false;
    }

    // Read schema from Qt resource file
    QFile schemaFile(QStringLiteral(":/schema.sql"));
    if (!schemaFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        m_lastError = QStringLiteral("Failed to open schema file: %1").arg(schemaFile.errorString());
        emit errorOccurred(m_lastError);
        return false;
    }

    QTextStream stream(&schemaFile);
    QString schemaContent = stream.readAll();
    schemaFile.close();

    // Split schema into individual statements
    // Remove comments and split by semicolons
    QStringList statements;
    QString currentStatement;
    
    const QStringList lines = schemaContent.split(QLatin1Char('\n'));
    for (const QString &line : lines) {
        QString trimmedLine = line.trimmed();
        
        // Skip empty lines and comments
        if (trimmedLine.isEmpty() || trimmedLine.startsWith(QLatin1String("--"))) {
            continue;
        }
        
        currentStatement += QLatin1Char(' ') + trimmedLine;
        
        if (trimmedLine.endsWith(QLatin1Char(';'))) {
            statements.append(currentStatement.trimmed());
            currentStatement.clear();
        }
    }

    // Execute each statement
    QSqlQuery query(db);
    for (const QString &statement : statements) {
        if (statement.isEmpty()) {
            continue;
        }
        
        if (!query.exec(statement)) {
            m_lastError = QStringLiteral("Failed to execute schema statement: %1\nError: %2")
                .arg(statement, query.lastError().text());
            emit errorOccurred(m_lastError);
            return false;
        }
    }

    qDebug() << "Schema created successfully";
    return true;
}

bool DatabaseManager::createIndices()
{
    // Indices are already created in schema.sql
    // This method exists for explicit index management if needed in the future
    // The schema.sql file contains:
    // - idx_demo_data_name
    // - idx_demo_data_category
    // - idx_demo_data_value
    // - idx_demo_data_created_at
    // - idx_demo_data_category_value (composite)
    
    QSqlDatabase db = database();
    if (!db.isOpen()) {
        m_lastError = QStringLiteral("Database is not open");
        emit errorOccurred(m_lastError);
        return false;
    }

    // Verify indices exist
    QSqlQuery query(db);
    if (!query.exec(QStringLiteral("SELECT name FROM sqlite_master WHERE type='index' AND name LIKE 'idx_demo_data_%'"))) {
        m_lastError = QStringLiteral("Failed to verify indices: %1").arg(query.lastError().text());
        emit errorOccurred(m_lastError);
        return false;
    }

    int indexCount = 0;
    while (query.next()) {
        qDebug() << "Index found:" << query.value(0).toString();
        indexCount++;
    }

    if (indexCount < 5) {
        qWarning() << "Expected 5 indices, found" << indexCount;
    }

    qDebug() << "Indices verified:" << indexCount << "indices found";
    return true;
}
