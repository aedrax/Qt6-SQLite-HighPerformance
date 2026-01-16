#include "DataGenerator.h"
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QRandomGenerator>
#include <QDateTime>
#include <QDebug>

namespace {
    // Categories for realistic data distribution
    const QStringList CATEGORIES = {
        "Electronics", "Clothing", "Home & Garden", "Sports", "Books",
        "Toys", "Automotive", "Health", "Food", "Office"
    };

    // Description templates for variety
    const QStringList DESCRIPTION_TEMPLATES = {
        "High-quality %1 product with excellent features",
        "Premium %1 item for everyday use",
        "Best-selling %1 with great reviews",
        "Affordable %1 with reliable performance",
        "Professional-grade %1 for demanding users"
    };

    QString generateDescription(const QString &category) {
        int templateIdx = QRandomGenerator::global()->bounded(DESCRIPTION_TEMPLATES.size());
        return DESCRIPTION_TEMPLATES[templateIdx].arg(category);
    }

    QString generateRandomTimestamp() {
        // Random timestamp within last 2 years
        qint64 now = QDateTime::currentSecsSinceEpoch();
        qint64 twoYearsAgo = now - (2 * 365 * 24 * 60 * 60);
        qint64 randomTime = twoYearsAgo + QRandomGenerator::global()->bounded(now - twoYearsAgo);
        return QDateTime::fromSecsSinceEpoch(randomTime).toString(Qt::ISODate);
    }
}

DataGenerator::DataGenerator(const QString &connectionName, QObject *parent)
    : QObject(parent)
    , m_connectionName(connectionName)
    , m_targetCount(0)
    , m_cancelled(false)
    , m_thread(nullptr)
{
}

DataGenerator::~DataGenerator()
{
    cancel();
    if (m_thread) {
        // Safely check if thread is running before attempting to quit
        // Use try-catch to handle potential race conditions during destruction
        m_thread->quit();
        if (!m_thread->wait(5000)) {
            // Force terminate if thread doesn't respond
            m_thread->terminate();
            m_thread->wait();
        }
        // Don't delete the thread here - it's set to deleteLater on finished
        m_thread = nullptr;
    }
}

void DataGenerator::start(qint64 recordCount)
{
    if (isRunning()) {
        qWarning() << "DataGenerator: Already running";
        return;
    }

    m_targetCount = recordCount;
    m_cancelled.store(false);

    // Create and configure the worker thread
    // Note: We don't move 'this' to the thread - instead we invoke doGenerate directly
    // This avoids thread ownership issues during destruction
    m_thread = new QThread();
    
    connect(m_thread, &QThread::started, this, &DataGenerator::doGenerate, Qt::DirectConnection);
    connect(m_thread, &QThread::finished, m_thread, &QThread::deleteLater);

    m_thread->start();
}

void DataGenerator::cancel()
{
    m_cancelled.store(true);
}

bool DataGenerator::isRunning() const
{
    return m_thread != nullptr && m_thread->isRunning();
}

void DataGenerator::doGenerate()
{
    // Create a new database connection for this thread
    QString threadConnectionName = m_connectionName + "_generator_" + 
                                   QString::number(reinterpret_cast<quintptr>(QThread::currentThread()));
    
    {
        QSqlDatabase db = QSqlDatabase::cloneDatabase(m_connectionName, threadConnectionName);
        
        if (!db.open()) {
            emit errorOccurred(QString("Failed to open database: %1").arg(db.lastError().text()));
            m_thread->quit();
            return;
        }

        // Apply PRAGMA optimizations for bulk insert performance
        QSqlQuery pragmaQuery(db);
        pragmaQuery.exec("PRAGMA synchronous = OFF");
        pragmaQuery.exec("PRAGMA journal_mode = MEMORY");
        pragmaQuery.exec("PRAGMA cache_size = 10000");
        pragmaQuery.exec("PRAGMA temp_store = MEMORY");

        // Prepare the insert statement
        QSqlQuery insertQuery(db);
        insertQuery.prepare(
            "INSERT INTO demo_data (name, description, category, value, quantity, created_at, updated_at) "
            "VALUES (?, ?, ?, ?, ?, ?, ?)"
        );

        const qint64 BATCH_SIZE = 10000;
        qint64 recordsGenerated = 0;
        int lastPercent = 0;

        while (recordsGenerated < m_targetCount && !m_cancelled.load()) {
            // Begin transaction for batch
            if (!db.transaction()) {
                emit errorOccurred(QString("Failed to begin transaction: %1").arg(db.lastError().text()));
                break;
            }

            qint64 batchEnd = qMin(recordsGenerated + BATCH_SIZE, m_targetCount);
            
            for (qint64 i = recordsGenerated; i < batchEnd && !m_cancelled.load(); ++i) {
                QString category = CATEGORIES[QRandomGenerator::global()->bounded(CATEGORIES.size())];
                QString timestamp = generateRandomTimestamp();
                
                insertQuery.addBindValue(QString("Item_%1").arg(i + 1));
                insertQuery.addBindValue(generateDescription(category));
                insertQuery.addBindValue(category);
                // Generate random double between 0.01 and 9999.99
                double value = 0.01 + QRandomGenerator::global()->generateDouble() * 9999.98;
                insertQuery.addBindValue(value);
                insertQuery.addBindValue(QRandomGenerator::global()->bounded(1, 1001));
                insertQuery.addBindValue(timestamp);
                insertQuery.addBindValue(timestamp);

                if (!insertQuery.exec()) {
                    db.rollback();
                    emit errorOccurred(QString("Insert failed: %1").arg(insertQuery.lastError().text()));
                    goto cleanup;
                }
            }

            // Commit the batch
            if (!db.commit()) {
                emit errorOccurred(QString("Failed to commit transaction: %1").arg(db.lastError().text()));
                break;
            }

            recordsGenerated = batchEnd;

            // Emit progress
            int percent = static_cast<int>((recordsGenerated * 100) / m_targetCount);
            if (percent != lastPercent) {
                lastPercent = percent;
                emit progressChanged(percent);
            }
        }

        // Restore safe PRAGMA settings
        pragmaQuery.exec("PRAGMA synchronous = FULL");
        pragmaQuery.exec("PRAGMA journal_mode = DELETE");

cleanup:
        db.close();
    }

    // Remove the thread-specific connection
    QSqlDatabase::removeDatabase(threadConnectionName);

    if (!m_cancelled.load()) {
        emit finished(m_targetCount);
    } else {
        // Report partial completion on cancellation
        emit finished(0);
    }

    m_thread->quit();
}
