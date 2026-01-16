/**
 * @file main.cpp
 * @brief Application entry point for Qt6 SQLite High-Performance Demo.
 */

#include <QApplication>
#include <QMessageBox>
#include <QDebug>

#include "MainWindow.h"
#include "db/DatabaseManager.h"

int main(int argc, char *argv[])
{
    // Initialize Qt application instance
    QApplication app(argc, argv);
    app.setApplicationName("Qt6SQLiteDemo");
    app.setApplicationVersion("1.0");

    // Initialize database connection before showing main window
    DatabaseManager dbManager;
    
    if (!dbManager.initialize()) {
        // Display error and exit gracefully if initialization fails
        QString errorMsg = dbManager.lastError();
        if (errorMsg.isEmpty()) {
            errorMsg = "Unknown database initialization error";
        }
        
        qCritical() << "Database initialization failed:" << errorMsg;
        
        QMessageBox::critical(
            nullptr,
            "Database Error",
            QString("Failed to initialize database:\n\n%1\n\nThe application will now exit.")
                .arg(errorMsg)
        );
        
        // Return non-zero exit code for errors
        return 1;
    }

    // Create and show main window with database manager
    MainWindow mainWindow(&dbManager);
    mainWindow.show();

    // Return 0 for success
    return app.exec();
}
