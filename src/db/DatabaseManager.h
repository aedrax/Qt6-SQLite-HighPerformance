#ifndef DATABASEMANAGER_H
#define DATABASEMANAGER_H

#include <QObject>
#include <QSqlDatabase>
#include <QString>

// Placeholder - will be implemented in task 2
class DatabaseManager : public QObject
{
    Q_OBJECT

public:
    explicit DatabaseManager(QObject *parent = nullptr);
    ~DatabaseManager();

    bool initialize(const QString &dbPath = QString());
    QSqlDatabase database() const;
    bool hasData() const;
    qint64 recordCount() const;
    QString lastError() const;

signals:
    void errorOccurred(const QString &error);

private:
    bool openDatabase(const QString &dbPath);
    bool createSchema();
    bool createIndices();

    QString m_connectionName;
    QString m_lastError;
};

#endif // DATABASEMANAGER_H
