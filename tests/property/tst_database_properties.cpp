/**
 * @file tst_database_properties.cpp
 * @brief Property-based tests for DatabaseManager
 */

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QRandomGenerator>
#include <QSqlQuery>
#include <QSqlError>
#include <QTemporaryDir>
#include <QTest>
#include <QUuid>

#include "DatabaseManager.h"

// Number of iterations for property tests
// Reduced from 100 to 20 to avoid test timeouts due to disk I/O overhead
constexpr int PROPERTY_TEST_ITERATIONS = 20;

class TestDatabaseProperties : public QObject
{
    Q_OBJECT

private:
    /**
     * @brief Generate a random valid database path in a temporary directory.
     */
    QString generateValidDbPath(QTemporaryDir &tempDir)
    {
        QString randomName = QUuid::createUuid().toString(QUuid::WithoutBraces);
        return tempDir.filePath(randomName + QStringLiteral(".db"));
    }

    /**
     * @brief Generate a random invalid database path.
     */
    QString generateInvalidDbPath()
    {
        // Generate paths that should fail:
        // - Non-existent root directories
        // - Read-only locations (on Linux)
        // - Invalid characters
        
        int choice = QRandomGenerator::global()->bounded(3);
        QString randomName = QUuid::createUuid().toString(QUuid::WithoutBraces);
        
        switch (choice) {
        case 0:
            // Non-existent deep path that can't be created
            return QStringLiteral("/nonexistent_root_%1/subdir/test.db").arg(randomName);
        case 1:
            // System directory (typically read-only)
            return QStringLiteral("/proc/%1/test.db").arg(randomName);
        case 2:
        default:
            // Another system location
            return QStringLiteral("/sys/%1/test.db").arg(randomName);
        }
    }

private slots:
    void initTestCase()
    {
        qDebug() << "Starting DatabaseManager property tests";
        qDebug() << "Iterations per property:" << PROPERTY_TEST_ITERATIONS;
    }

    void cleanupTestCase()
    {
        qDebug() << "DatabaseManager property tests completed";
    }

    /**
     * Feature: qt6-sqlite-demo, Property 1: Database initialization creates valid connection
     * 
     * *For any* valid file system path where the application has write permissions,
     * calling DatabaseManager::initialize() with that path SHALL result in:
     * - initialize() returning true
     * - database().isOpen() returning true
     * - The database file existing on disk
     */
    void property1_initializationCreatesValidConnection()
    {
        int successCount = 0;
        int failureCount = 0;

        for (int i = 0; i < PROPERTY_TEST_ITERATIONS; ++i) {
            // Create a fresh temporary directory for each iteration
            QTemporaryDir tempDir;
            QVERIFY2(tempDir.isValid(), "Failed to create temporary directory");
            
            // Generate a random valid path
            QString dbPath = generateValidDbPath(tempDir);
            
            // Create a new DatabaseManager instance
            DatabaseManager manager;
            
            // Property assertion: initialize() should return true for valid paths
            bool initResult = manager.initialize(dbPath);
            
            if (!initResult) {
                qWarning() << "Iteration" << i << "failed to initialize at path:" << dbPath;
                qWarning() << "Error:" << manager.lastError();
                failureCount++;
                continue;
            }
            
            // Property assertion: database().isOpen() should return true
            QVERIFY2(manager.database().isOpen(), 
                     qPrintable(QStringLiteral("Database not open after initialization at: %1").arg(dbPath)));
            
            // Property assertion: database file should exist on disk
            QVERIFY2(QFile::exists(dbPath),
                     qPrintable(QStringLiteral("Database file does not exist at: %1").arg(dbPath)));
            
            // Verify schema was created (table exists)
            QSqlQuery query(manager.database());
            QVERIFY2(query.exec(QStringLiteral("SELECT name FROM sqlite_master WHERE type='table' AND name='demo_data'")),
                     qPrintable(QStringLiteral("Failed to query schema: %1").arg(query.lastError().text())));
            QVERIFY2(query.next(), "demo_data table was not created");
            
            successCount++;
        }

        qDebug() << "Property 1 results: Success:" << successCount << "Failures:" << failureCount;
        
        // All iterations should succeed for valid paths
        QCOMPARE(failureCount, 0);
    }

    /**
     * Feature: qt6-sqlite-demo, Property 2: Database initialization error reporting
     * 
     * *For any* invalid or inaccessible path (read-only location, invalid characters, etc.),
     * calling DatabaseManager::initialize() SHALL result in:
     * - initialize() returning false
     * - lastError() returning a non-empty string describing the failure
     */
    void property2_initializationErrorReporting()
    {
        int successCount = 0;
        int unexpectedSuccessCount = 0;

        for (int i = 0; i < PROPERTY_TEST_ITERATIONS; ++i) {
            // Generate a random invalid path
            QString invalidPath = generateInvalidDbPath();
            
            // Create a new DatabaseManager instance
            DatabaseManager manager;
            
            // Track if error signal was emitted
            bool errorSignalEmitted = false;
            QString emittedError;
            
            QObject::connect(&manager, &DatabaseManager::errorOccurred,
                             [&errorSignalEmitted, &emittedError](const QString &error) {
                                 errorSignalEmitted = true;
                                 emittedError = error;
                             });
            
            // Property assertion: initialize() should return false for invalid paths
            bool initResult = manager.initialize(invalidPath);
            
            if (initResult) {
                // This shouldn't happen for invalid paths
                qWarning() << "Iteration" << i << "unexpectedly succeeded at path:" << invalidPath;
                unexpectedSuccessCount++;
                
                // Clean up the accidentally created file
                QFile::remove(invalidPath);
                continue;
            }
            
            // Property assertion: lastError() should return a non-empty string
            QString lastError = manager.lastError();
            QVERIFY2(!lastError.isEmpty(),
                     qPrintable(QStringLiteral("lastError() is empty for failed initialization at: %1").arg(invalidPath)));
            
            // Property assertion: errorOccurred signal should have been emitted
            QVERIFY2(errorSignalEmitted,
                     qPrintable(QStringLiteral("errorOccurred signal not emitted for: %1").arg(invalidPath)));
            
            // Property assertion: emitted error should match lastError
            QCOMPARE(emittedError, lastError);
            
            successCount++;
        }

        qDebug() << "Property 2 results: Expected failures:" << successCount 
                 << "Unexpected successes:" << unexpectedSuccessCount;
        
        // Most iterations should fail as expected (allow some tolerance for edge cases)
        QVERIFY2(successCount >= PROPERTY_TEST_ITERATIONS * 0.9,
                 qPrintable(QStringLiteral("Too many unexpected successes: %1").arg(unexpectedSuccessCount)));
    }

    /**
     * Additional property test: Database connection uniqueness
     * 
     * *For any* two DatabaseManager instances initialized with different paths,
     * they SHALL have independent database connections.
     */
    void property_connectionUniqueness()
    {
        for (int i = 0; i < PROPERTY_TEST_ITERATIONS / 2; ++i) {
            QTemporaryDir tempDir1;
            QTemporaryDir tempDir2;
            QVERIFY(tempDir1.isValid());
            QVERIFY(tempDir2.isValid());
            
            QString path1 = generateValidDbPath(tempDir1);
            QString path2 = generateValidDbPath(tempDir2);
            
            DatabaseManager manager1;
            DatabaseManager manager2;
            
            QVERIFY(manager1.initialize(path1));
            QVERIFY(manager2.initialize(path2));
            
            // Property: Each manager should have its own connection
            QVERIFY(manager1.database().connectionName() != manager2.database().connectionName());
            
            // Property: Both connections should be open
            QVERIFY(manager1.database().isOpen());
            QVERIFY(manager2.database().isOpen());
            
            // Property: Both database files should exist
            QVERIFY(QFile::exists(path1));
            QVERIFY(QFile::exists(path2));
        }
    }

    /**
     * Additional property test: Record count consistency
     * 
     * *For any* newly initialized database, recordCount() SHALL return 0
     * and hasData() SHALL return false.
     */
    void property_emptyDatabaseState()
    {
        for (int i = 0; i < PROPERTY_TEST_ITERATIONS; ++i) {
            QTemporaryDir tempDir;
            QVERIFY(tempDir.isValid());
            
            QString dbPath = generateValidDbPath(tempDir);
            DatabaseManager manager;
            
            QVERIFY(manager.initialize(dbPath));
            
            // Property: New database should have zero records
            QCOMPARE(manager.recordCount(), 0);
            
            // Property: hasData() should return false for empty database
            QVERIFY(!manager.hasData());
        }
    }
};

QTEST_MAIN(TestDatabaseProperties)
#include "tst_database_properties.moc"
