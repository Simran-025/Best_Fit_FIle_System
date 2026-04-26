#include "mainwindow.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , fs(new FileSystem::FileSystem())
    , currentDirectory(0)
    , currentFileId(0)
    , isFileOpen(false)
{
    setupUI();
    createMenuBar();
    createToolBar();
    
    if (!fs->initialize(5000)) {
        showError("Failed to initialize file system");
    }
    
    fs->createDirectory("Documents", 0);
    fs->createDirectory("Pictures", 0);
    fs->createDirectory("Videos", 0);
    fs->createDirectory("Downloads", 0);
    
    std::string welcome = "Welcome to Best Fit File System!\n\n"
                         "Features:\n"
                         "• Best-fit block allocation\n"
                         "• Dynamic defragmentation\n"
                         "• Modern GUI interface\n"
                         "• File and directory management\n"
                         "• Real-time space usage monitoring\n\n"
                         "Try creating, editing, and deleting files!\n"
                         "Watch how the best-fit allocator manages space.";
    
    fs->createFile("README.txt", 0);
    fs->writeFile(1, welcome.c_str(), welcome.size());
    
    updateFileList();
    updateStatusBar();
    
    setWindowTitle("Best Fit File System Explorer");
    resize(1200, 800);
}

MainWindow::~MainWindow()
{
    delete fs;
}

void MainWindow::setupUI()
{
    QWidget* centralWidget = new QWidget(this);
    setCentralWidget(centralWidget);
    
    QVBoxLayout* mainLayout = new QVBoxLayout(centralWidget);
    
    pathBar = new QLineEdit(this);
    pathBar->setReadOnly(true);
    pathBar->setStyleSheet("QLineEdit { background-color: #f0f0f0; padding: 5px; }");
    
    QHBoxLayout* navLayout = new QHBoxLayout();
    QPushButton* upBtn = new QPushButton("↑ Up", this);
    QPushButton* homeBtn = new QPushButton("🏠 Home", this);
    QPushButton* refreshBtn = new QPushButton("⟳ Refresh", this);
    
    connect(upBtn, &QPushButton::clicked, this, &MainWindow::onNavigateUp);
    connect(homeBtn, &QPushButton::clicked, this, &MainWindow::onGoHome);
    connect(refreshBtn, &QPushButton::clicked, this, &MainWindow::onRefresh);
    
    navLayout->addWidget(upBtn);
    navLayout->addWidget(homeBtn);
    navLayout->addWidget(refreshBtn);
    navLayout->addStretch();
    
    mainLayout->addWidget(pathBar);
    mainLayout->addLayout(navLayout);
    
    mainSplitter = new QSplitter(Qt::Horizontal, this);
    
    fileTable = new QTableWidget(this);
    fileTable->setColumnCount(4);
    fileTable->setHorizontalHeaderLabels({"Name", "Type", "Size", "Modified"});
    fileTable->horizontalHeader()->setStretchLastSection(true);
    fileTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    fileTable->setAlternatingRowColors(true);
    connect(fileTable, &QTableWidget::itemDoubleClicked, this, &MainWindow::onItemDoubleClicked);
    
    fileContentEditor = new QTextEdit(this);
    fileContentEditor->setPlaceholderText("Double-click a file to open it for editing...");
    fileContentEditor->setFont(QFont("Courier New", 10));
    fileContentEditor->setReadOnly(true);
    
    mainSplitter->addWidget(fileTable);
    mainSplitter->addWidget(fileContentEditor);
    mainSplitter->setSizes({500, 600});
    
    mainLayout->addWidget(mainSplitter);
    
    statusBar = new QStatusBar(this);
    setStatusBar(statusBar);
    
    spaceProgress = new QProgressBar(this);
    spaceProgress->setMaximumWidth(200);
    spaceProgress->setTextVisible(true);
    
    spaceLabel = new QLabel("Space Usage: ", this);
    
    statusBar->addWidget(spaceLabel);
    statusBar->addWidget(spaceProgress);
    statusBar->addPermanentWidget(new QLabel("Ready", this));
}

void MainWindow::createMenuBar()
{
    QMenuBar* menuBar = new QMenuBar(this);
    
    QMenu* fileMenu = menuBar->addMenu("&File");
    QAction* newFileAction = fileMenu->addAction("&New File");
    QAction* newDirAction = fileMenu->addAction("New &Directory");
    fileMenu->addSeparator();
    QAction* saveImageAction = fileMenu->addAction("&Save File System");
    QAction* loadImageAction = fileMenu->addAction("&Load File System");
    fileMenu->addSeparator();
    QAction* exitAction = fileMenu->addAction("E&xit");
    
    connect(newFileAction, &QAction::triggered, this, &MainWindow::onCreateFile);
    connect(newDirAction, &QAction::triggered, this, &MainWindow::onCreateDirectory);
    connect(saveImageAction, &QAction::triggered, this, &MainWindow::onSaveImage);
    connect(loadImageAction, &QAction::triggered, this, &MainWindow::onLoadImage);
    connect(exitAction, &QAction::triggered, this, &QWidget::close);
    
    QMenu* editMenu = menuBar->addMenu("&Edit");
    QAction* deleteAction = editMenu->addAction("&Delete");
    QAction* renameAction = editMenu->addAction("&Rename");
    QAction* propertiesAction = editMenu->addAction("&Properties");
    editMenu->addSeparator();
    QAction* defragAction = editMenu->addAction("&Defragment");
    
    connect(deleteAction, &QAction::triggered, this, &MainWindow::onDeleteItem);
    connect(renameAction, &QAction::triggered, this, &MainWindow::onRenameItem);
    connect(propertiesAction, &QAction::triggered, this, &MainWindow::onViewProperties);
    connect(defragAction, &QAction::triggered, this, &MainWindow::onDefragment);
    
    QMenu* viewMenu = menuBar->addMenu("&View");
    QAction* statsAction = viewMenu->addAction("Show &Statistics");
    QAction* refreshAction = viewMenu->addAction("&Refresh");
    
    connect(statsAction, &QAction::triggered, this, &MainWindow::onShowStatistics);
    connect(refreshAction, &QAction::triggered, this, &MainWindow::onRefresh);
    
    QMenu* helpMenu = menuBar->addMenu("&Help");
    QAction* aboutAction = helpMenu->addAction("&About");
    connect(aboutAction, &QAction::triggered, this, &MainWindow::onAbout);
    
    setMenuBar(menuBar);
}

void MainWindow::createToolBar()
{
    QToolBar* toolBar = addToolBar("Main");
    toolBar->setMovable(false);
    
    QAction* newFileAction = toolBar->addAction("📄 New File");
    QAction* newDirAction = toolBar->addAction("📁 New Folder");
    QAction* deleteAction = toolBar->addAction("🗑 Delete");
    QAction* defragAction = toolBar->addAction("🔧 Defragment");
    
    connect(newFileAction, &QAction::triggered, this, &MainWindow::onCreateFile);
    connect(newDirAction, &QAction::triggered, this, &MainWindow::onCreateDirectory);
    connect(deleteAction, &QAction::triggered, this, &MainWindow::onDeleteItem);
    connect(defragAction, &QAction::triggered, this, &MainWindow::onDefragment);
}

void MainWindow::updateFileList()
{
    updateFileTable();
    updatePathBar();
    updateSpaceUsage();
}

void MainWindow::updateFileTable()
{
    fileTable->setRowCount(0);
    
    std::map<uint32_t, FileSystem::FileMetadata> files;
    fs->getFilesInDirectory(currentDirectory, files);
    
    int row = 0;
    for (auto& [id, file] : files) {
        fileTable->insertRow(row);
        
        QTableWidgetItem* nameItem = new QTableWidgetItem(QString::fromStdString(file.name));
        nameItem->setData(Qt::UserRole, id);
        fileTable->setItem(row, 0, nameItem);
        
        QString type = (file.type == FileSystem::FileType::DIRECTORY) ? "Directory" : "File";
        fileTable->setItem(row, 1, new QTableWidgetItem(type));
        
        QString size = (file.type == FileSystem::FileType::DIRECTORY) ? 
                      "--" : formatFileSize(file.size);
        fileTable->setItem(row, 2, new QTableWidgetItem(size));
        
        fileTable->setItem(row, 3, new QTableWidgetItem(formatDateTime(file.modified_time)));
        
        row++;
    }
    
    fileTable->resizeColumnsToContents();
}

void MainWindow::updateStatusBar()
{
    updateSpaceUsage();
}

void MainWindow::updateSpaceUsage()
{
    uint32_t total = fs->getTotalBlocks();
    uint32_t used = fs->getUsedBlocks();
    uint32_t percent = (used * 100) / total;
    
    spaceProgress->setMaximum(100);
    spaceProgress->setValue(percent);
    spaceLabel->setText(QString("Space Usage: %1% (%2/%3 MB)")
                       .arg(percent)
                       .arg(used * 4 / 1024)
                       .arg(total * 4 / 1024));
}

void MainWindow::updatePathBar()
{
    pathBar->setText("/");
}

void MainWindow::onCreateFile()
{
    bool ok;
    QString name = QInputDialog::getText(this, "Create File", 
                                         "Enter file name:", 
                                         QLineEdit::Normal, 
                                         "newfile.txt", &ok);
    if (ok && !name.isEmpty()) {
        if (fs->createFile(name.toStdString(), currentDirectory)) {
            showSuccess("File created: " + name);
            updateFileList();
        } else {
            showError("Failed to create file");
        }
    }
}

void MainWindow::onCreateDirectory()
{
    bool ok;
    QString name = QInputDialog::getText(this, "Create Directory", 
                                         "Enter directory name:", 
                                         QLineEdit::Normal, 
                                         "New Folder", &ok);
    if (ok && !name.isEmpty()) {
        if (fs->createDirectory(name.toStdString(), currentDirectory)) {
            showSuccess("Directory created: " + name);
            updateFileList();
        } else {
            showError("Failed to create directory");
        }
    }
}

void MainWindow::onDeleteItem()
{
    int row = fileTable->currentRow();
    if (row < 0) return;
    
    QTableWidgetItem* item = fileTable->item(row, 0);
    uint32_t fileId = item->data(Qt::UserRole).toUInt();
    QString fileName = item->text();
    
    QMessageBox::StandardButton reply = QMessageBox::question(
        this, "Confirm Delete", 
        QString("Are you sure you want to delete '%1'?").arg(fileName),
        QMessageBox::Yes | QMessageBox::No);
    
    if (reply == QMessageBox::Yes) {
        if (fs->deleteFile(fileId)) {
            showSuccess("Item deleted: " + fileName);
            if (currentFileId == fileId) {
                fileContentEditor->clear();
                fileContentEditor->setReadOnly(true);
                isFileOpen = false;
            }
            updateFileList();
        } else {
            showError("Failed to delete item");
        }
    }
}

void MainWindow::onRenameItem()
{
    int row = fileTable->currentRow();
    if (row < 0) return;
    
    QTableWidgetItem* item = fileTable->item(row, 0);
    uint32_t fileId = item->data(Qt::UserRole).toUInt();
    QString oldName = item->text();
    
    bool ok;
    QString newName = QInputDialog::getText(this, "Rename", 
                                           "Enter new name:", 
                                           QLineEdit::Normal, 
                                           oldName, &ok);
    if (ok && !newName.isEmpty()) {
        showWarning("Rename feature requires additional implementation");
    }
}

void MainWindow::onViewProperties()
{
    int row = fileTable->currentRow();
    if (row < 0) return;
    
    QTableWidgetItem* item = fileTable->item(row, 0);
    uint32_t fileId = item->data(Qt::UserRole).toUInt();
    FileSystem::FileMetadata* file = fs->getFileInfo(fileId);
    
    if (!file) return;
    
    QDialog dialog(this);
    dialog.setWindowTitle("Properties - " + QString::fromStdString(file->name));
    dialog.resize(400, 350);
    
    QVBoxLayout* layout = new QVBoxLayout(&dialog);
    
    QString info = QString(
        "<h3>%1</h3>"
        "<hr>"
        "<b>Type:</b> %2<br>"
        "<b>Location:</b> /<br