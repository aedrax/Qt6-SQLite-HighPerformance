#ifndef DATAGENERATOR_H
#define DATAGENERATOR_H

#include <QObject>
#include <QThread>
#include <atomic>

// Placeholder - will be implemented in task 3
class DataGenerator : public QObject
{
    Q_OBJECT

public:
    explicit DataGenerator(const QString &connectionName, QObject *parent = nullptr);
    ~DataGenerator();

    void start(qint64 recordCount = 5000000);
    void cancel();
    bool isRunning() const;

signals:
    void progressChanged(int percent);
    void finished(qint64 recordsGenerated);
    void errorOccurred(const QString &error);

private slots:
    void doGenerate();

private:
    QString m_connectionName;
    qint64 m_targetCount;
    std::atomic<bool> m_cancelled;
    QThread *m_thread;
};

#endif // DATAGENERATOR_H
