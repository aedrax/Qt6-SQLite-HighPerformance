/**
 * @file main.cpp
 * @brief Application entry point for Qt6 SQLite High-Performance Demo.
 */

#include <QApplication>
#include <QMessageBox>
#include <QLoggingCategory>

#include "MainWindow.h"
#include "db/DatabaseManager.h"

Q_LOGGING_CATEGORY(lcMain, "qt6sqlitedemo.main")

int main(int argc, char *argv[])
{
    // Initialize Qt application instance
    QApplication app(argc, argv);
    app.setApplicationName("Qt6SQLiteDemo");
    app.setApplicationVersion("1.0");

    qCInfo(lcMain) << "Starting Qt6 SQLite High-Performance Demo v1.0";

    // Initialize database connection before showing main window
    DatabaseManager dbManager;
    
    if (!dbManager.initialize()) {
        // Display error and offer options if initialization fails
        QString errorMsg = dbManager.lastError();
        if (errorMsg.isEmpty()) {
            errorMsg = "Unknown database initialization error";
        }
        
        qCCritical(lcMain) << "Database initialization failed:" << errorMsg;
        
        // Offer to create database if it's a missing file issue
        QMessageBox msgBox;
        msgBox.setIcon(QMessageBox::Critical);
        msgBox.setWindowTitle("Database Error");
        msgBox.setText("Failed to initialize database.");
        msgBox.setInformativeText(QString("Error: %1\n\nWould you like to try creating a new database?").arg(errorMsg));
        msgBox.setStandardButtons(QMessageBox::Retry | QMessageBox::Abort);
        msgBox.setDefaultButton(QMessageBox::Retry);
        
        if (msgBox.exec() == QMessageBox::Retry) {
            qCInfo(lcMain) << "User requested retry - attempting to create new database";
            // Try again - DatabaseManager::initialize() will create the file if missing
            if (!dbManager.initialize()) {
                QString retryError = dbManager.lastError();
                qCCritical(lcMain) << "Database retry failed:" << retryError;
                
                QMessageBox::critical(
                    nullptr,
                    "Database Error",
                    QString("Failed to create database:\n\n%1\n\nThe application will now exit.")
                        .arg(retryError)
                );
                return 1;
            }
            qCInfo(lcMain) << "Database created successfully on retry";
        } else {
            qCInfo(lcMain) << "User aborted - exiting application";
            return 1;
        }
    }

    qCInfo(lcMain) << "Database initialized successfully";

    // Create and show main window with database manager
    MainWindow mainWindow(&dbManager);
    mainWindow.show();

    qCInfo(lcMain) << "Main window displayed - entering event loop";

    // Return 0 for success
    return app.exec();
}
