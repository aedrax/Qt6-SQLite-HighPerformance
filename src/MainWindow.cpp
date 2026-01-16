#include "MainWindow.h"
#include "db/DatabaseManager.h"
#include "db/DataGenerator.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QTableView>
#include <QLabel>
#include <QPushButton>
#include <QProgressBar>
#include <QStatusBar>
#include <QHeaderView>
#include <QMessageBox>
#include <QSqlTableModel>
#include <QSqlError>
#include <QLoggingCategory>

Q_LOGGING_CATEGORY(lcMainWindow, "qt6sqlitedemo.mainwindow")

MainWindow::MainWindow(DatabaseManager *dbManager, QWidget *parent)
    : QMainWindow(parent)
    , m_dbManager(dbManager)
    , m_generator(nullptr)
    , m_model(nullptr)
    , m_searchEdit(nullptr)
    , m_tableView(nullptr)
    , m_statusLabel(nullptr)
    , m_generateBtn(nullptr)
    , m_progressBar(nullptr)
{
    setupUi();
    setupModel();
    updateRecordCount();
}

MainWindow::~MainWindow()
{
    if (m_generator) {
        m_generator->cancel();
        delete m_generator;
    }
}

void MainWindow::setupUi()
{
    // Set minimum window size
    setMinimumSize(800, 600);
    setWindowTitle(tr("Qt6 SQLite High-Performance Demo"));

    // Create central widget and main layout
    QWidget *centralWidget = new QWidget(this);
    QVBoxLayout *mainLayout = new QVBoxLayout(centralWidget);
    mainLayout->setContentsMargins(10, 10, 10, 10);
    mainLayout->setSpacing(10);

    // Top bar with search and generate button
    QHBoxLayout *topLayout = new QHBoxLayout();
    
    // Search bar
    QLabel *searchLabel = new QLabel(tr("Search:"), this);
    m_searchEdit = new QLineEdit(this);
    m_searchEdit->setPlaceholderText(tr("Enter search term..."));
    m_searchEdit->setClearButtonEnabled(true);
    
    // Generate button
    m_generateBtn = new QPushButton(tr("Generate Data"), this);
    m_generateBtn->setToolTip(tr("Generate 5 million test records"));
    
    // Progress bar (hidden by default)
    m_progressBar = new QProgressBar(this);
    m_progressBar->setRange(0, 100);
    m_progressBar->setValue(0);
    m_progressBar->setVisible(false);
    m_progressBar->setMinimumWidth(150);
    
    topLayout->addWidget(searchLabel);
    topLayout->addWidget(m_searchEdit, 1);
    topLayout->addWidget(m_progressBar);
    topLayout->addWidget(m_generateBtn);
    
    mainLayout->addLayout(topLayout);

    // Table view as main content area
    m_tableView = new QTableView(this);
    m_tableView->setAlternatingRowColors(true);
    m_tableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_tableView->setSelectionMode(QAbstractItemView::SingleSelection);
    
    // Enable sorting with visual indicator
    m_tableView->setSortingEnabled(true);
    m_tableView->horizontalHeader()->setSortIndicatorShown(true);
    m_tableView->horizontalHeader()->setSectionsClickable(true);
    
    m_tableView->horizontalHeader()->setStretchLastSection(true);
    m_tableView->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    m_tableView->verticalHeader()->setVisible(false);
    
    mainLayout->addWidget(m_tableView, 1);

    setCentralWidget(centralWidget);

    // Status bar
    m_statusLabel = new QLabel(this);
    statusBar()->addPermanentWidget(m_statusLabel);

    // Connect signals
    connect(m_searchEdit, &QLineEdit::textChanged, 
            this, &MainWindow::onSearchTextChanged);
    connect(m_generateBtn, &QPushButton::clicked, 
            this, &MainWindow::onGenerateClicked);
}


void MainWindow::setupModel()
{
    // Verify database connection is valid
    if (!m_dbManager || !m_dbManager->database().isOpen()) {
        qCCritical(lcMainWindow) << "Cannot setup model: database is not open";
        showError(tr("Database Error"), 
                  tr("Cannot display data: database connection is not available."));
        return;
    }

    // Create and configure QSqlTableModel
    m_model = new QSqlTableModel(this, m_dbManager->database());
    m_model->setTable("demo_data");
    m_model->setEditStrategy(QSqlTableModel::OnManualSubmit);
    
    // Set column headers with meaningful names
    m_model->setHeaderData(0, Qt::Horizontal, tr("ID"));
    m_model->setHeaderData(1, Qt::Horizontal, tr("Name"));
    m_model->setHeaderData(2, Qt::Horizontal, tr("Description"));
    m_model->setHeaderData(3, Qt::Horizontal, tr("Category"));
    m_model->setHeaderData(4, Qt::Horizontal, tr("Value"));
    m_model->setHeaderData(5, Qt::Horizontal, tr("Quantity"));
    m_model->setHeaderData(6, Qt::Horizontal, tr("Created At"));
    m_model->setHeaderData(7, Qt::Horizontal, tr("Updated At"));
    
    // Set default sort order (by ID ascending) - SQL-side sorting
    m_model->setSort(0, Qt::AscendingOrder);
    
    // Select data (lazy-loading handled by Qt automatically)
    if (!m_model->select()) {
        QString errorMsg = m_model->lastError().text();
        qCCritical(lcMainWindow) << "Failed to select data from model:" << errorMsg;
        showError(tr("Database Error"), 
                  tr("Failed to load data from database:\n%1").arg(errorMsg));
    }
    
    // Set model on view
    m_tableView->setModel(m_model);
    
    // Set initial sort indicator to match model's default sort
    m_tableView->horizontalHeader()->setSortIndicator(0, Qt::AscendingOrder);
    
    // Set reasonable column widths
    m_tableView->setColumnWidth(0, 80);   // ID
    m_tableView->setColumnWidth(1, 120);  // Name
    m_tableView->setColumnWidth(2, 250);  // Description
    m_tableView->setColumnWidth(3, 100);  // Category
    m_tableView->setColumnWidth(4, 80);   // Value
    m_tableView->setColumnWidth(5, 80);   // Quantity
    m_tableView->setColumnWidth(6, 150);  // Created At
    m_tableView->setColumnWidth(7, 150);  // Updated At
    
    // Update generate button visibility based on data presence
    m_generateBtn->setEnabled(!m_dbManager->hasData());
}

void MainWindow::onSearchTextChanged(const QString &text)
{
    applyFilter(text);
}

void MainWindow::applyFilter(const QString &searchText)
{
    if (!m_model) {
        qCWarning(lcMainWindow) << "Cannot apply filter: model is not initialized";
        return;
    }

    if (searchText.isEmpty()) {
        // Clear filter and show all records
        m_model->setFilter(QString());
    } else {
        // Apply SQL LIKE filter across text columns
        QString escapedText = searchText;
        escapedText.replace("'", "''");  // Escape single quotes
        
        QString filter = QString(
            "name LIKE '%%1%' OR description LIKE '%%1%' OR category LIKE '%%1%'"
        ).arg(escapedText);
        
        m_model->setFilter(filter);
    }
    
    if (!m_model->select()) {
        QString errorMsg = m_model->lastError().text();
        qCCritical(lcMainWindow) << "Failed to apply filter:" << errorMsg;
        showError(tr("Filter Error"), 
                  tr("Failed to apply search filter:\n%1").arg(errorMsg));
    }
    
    updateRecordCount();
}

void MainWindow::updateRecordCount()
{
    if (!m_dbManager) {
        qCWarning(lcMainWindow) << "Cannot update record count: database manager is null";
        m_statusLabel->setText(tr("Database not available"));
        return;
    }

    // Fetch all to get accurate count for display
    qint64 totalCount = m_dbManager->recordCount();
    
    // Get filtered count from model
    // Note: For large datasets, we show the model's current row count
    // which represents the filtered/loaded subset
    int displayedCount = m_model ? m_model->rowCount() : 0;
    
    QString filterText = m_model ? m_model->filter() : QString();
    if (filterText.isEmpty()) {
        m_statusLabel->setText(tr("Total records: %1").arg(totalCount));
    } else {
        // When filtered, show both filtered and total
        m_statusLabel->setText(tr("Showing %1 records (filtered) | Total: %2")
                              .arg(displayedCount)
                              .arg(totalCount));
    }
}

void MainWindow::onGenerateClicked()
{
    if (m_generator && m_generator->isRunning()) {
        qCDebug(lcMainWindow) << "Data generation already in progress";
        return;
    }
    
    if (!m_dbManager || !m_dbManager->database().isOpen()) {
        qCCritical(lcMainWindow) << "Cannot generate data: database is not available";
        showError(tr("Database Error"), 
                  tr("Cannot generate data: database connection is not available."));
        return;
    }
    
    // Disable generate button and show progress bar
    m_generateBtn->setEnabled(false);
    m_progressBar->setValue(0);
    m_progressBar->setVisible(true);
    m_statusLabel->setText(tr("Generating data..."));
    
    // Create generator with the database connection name
    if (!m_generator) {
        // Get connection name from database
        QString connectionName = m_dbManager->database().connectionName();
        m_generator = new DataGenerator(connectionName, this);
        
        connect(m_generator, &DataGenerator::progressChanged,
                this, &MainWindow::onGenerationProgress);
        connect(m_generator, &DataGenerator::finished,
                this, &MainWindow::onGenerationFinished);
        connect(m_generator, &DataGenerator::errorOccurred,
                this, &MainWindow::onGenerationError);
    }
    
    qCInfo(lcMainWindow) << "Starting data generation for 5 million records";
    
    // Start generation with 5 million records
    m_generator->start(5000000);
}

void MainWindow::onGenerationProgress(int percent)
{
    m_progressBar->setValue(percent);
    m_statusLabel->setText(tr("Generating data... %1%").arg(percent));
}

void MainWindow::onGenerationFinished(qint64 count)
{
    m_progressBar->setVisible(false);
    m_generateBtn->setEnabled(false);  // Keep disabled since data exists now
    
    qCInfo(lcMainWindow) << "Data generation completed:" << count << "records created";
    
    // Refresh the model to show new data
    if (m_model && !m_model->select()) {
        QString errorMsg = m_model->lastError().text();
        qCCritical(lcMainWindow) << "Failed to refresh model after generation:" << errorMsg;
        showError(tr("Database Error"), 
                  tr("Data was generated but failed to refresh display:\n%1").arg(errorMsg));
    }
    
    updateRecordCount();
    
    if (count > 0) {
        m_statusLabel->setText(tr("Generation complete. %1 records created.").arg(count));
    }
}

void MainWindow::onGenerationError(const QString &error)
{
    m_progressBar->setVisible(false);
    m_generateBtn->setEnabled(true);
    
    qCCritical(lcMainWindow) << "Data generation failed:" << error;
    showError(tr("Data Generation Error"), error);
    updateRecordCount();
}

void MainWindow::showError(const QString &title, const QString &message)
{
    // Log error to console for debugging
    qCCritical(lcMainWindow) << title << ":" << message;
    
    // Display error dialog with details
    QMessageBox::critical(this, title, message);
}
