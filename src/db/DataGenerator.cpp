#include "DataGenerator.h"

// Placeholder - will be implemented in task 3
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
}

void DataGenerator::start(qint64 recordCount)
{
    Q_UNUSED(recordCount)
}

void DataGenerator::cancel()
{
}

bool DataGenerator::isRunning() const
{
    return false;
}

void DataGenerator::doGenerate()
{
}
