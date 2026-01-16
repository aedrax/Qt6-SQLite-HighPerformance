#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QSqlTableModel>

class QLineEdit;
class QTableView;
class QLabel;
class QPushButton;
class QProgressBar;
class DatabaseManager;
class DataGenerator;

/**
 * @brief Primary UI component managing the table view, search functionality, and user interactions.
 * 
 * Implements:
 * - Search bar for filtering records
 * - Table view with lazy-loading for 5M+ records
 * - Status bar showing record count
 * - Data generation controls with progress indicator
 */
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(DatabaseManager *dbManager, QWidget *parent = nullptr);
    ~MainWindow() override;

private slots:
    /**
     * @brief Handle search text changes with debounced filter application.
     * @param text The current search text.
     */
    void onSearchTextChanged(const QString &text);

    /**
     * @brief Handle generate button click to start data generation.
     */
    void onGenerateClicked();

    /**
     * @brief Handle progress updates from DataGenerator.
     * @param percent Progress percentage (0-100).
     */
    void onGenerationProgress(int percent);

    /**
     * @brief Handle data generation completion.
     * @param count Number of records generated.
     */
    void onGenerationFinished(qint64 count);

    /**
     * @brief Handle data generation errors.
     * @param error Error description.
     */
    void onGenerationError(const QString &error);

    /**
     * @brief Update the record count display in status bar.
     */
    void updateRecordCount();

private:
    /**
     * @brief Set up the UI components and layout.
     */
    void setupUi();

    /**
     * @brief Configure the QSqlTableModel for the table view.
     */
    void setupModel();

    /**
     * @brief Apply a filter to the model based on search text.
     * @param searchText The text to search for in text columns.
     */
    void applyFilter(const QString &searchText);

    /**
     * @brief Display an error message dialog.
     * @param title Dialog title.
     * @param message Error message to display.
     */
    void showError(const QString &title, const QString &message);

    DatabaseManager *m_dbManager;
    DataGenerator *m_generator;
    QSqlTableModel *m_model;

    // UI components
    QLineEdit *m_searchEdit;
    QTableView *m_tableView;
    QLabel *m_statusLabel;
    QPushButton *m_generateBtn;
    QProgressBar *m_progressBar;
};

#endif // MAINWINDOW_H
