#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTableWidget>
#include <QTextEdit>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QSplitter>
#include <QStatusBar>
#include <QProgressBar>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QMenuBar>
#include <QToolBar>
#include <QAction>
#include <QMessageBox>
#include <QFileDialog>
#include <QInputDialog>
#include <QDateTime>
#include <QHeaderView>
#include <QDialog>
#include <QDialogButtonBox>

#include "filesystem.h"

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void onCreateFile();
    void onCreateDirectory();
    void onDeleteItem();
    void onRenameItem();
    void onViewProperties();
    void onOpenFile();
    void onSaveFile();
    void onSaveImage();
    void onLoadImage();
    void onDefragment();
    void onRefresh();
    void onNavigateUp();
    void onGoHome();
    void onShowStatistics();
    void onAbout();
    void onItemDoubleClicked(QTableWidgetItem* item);

private:
    FileSystem::FileSystem* fs;
    
    QTableWidget* fileTable;
    QTextEdit* fileContentEditor;
    QLineEdit* pathBar;
    QStatusBar* statusBar;
    QProgressBar* spaceProgress;
    QLabel* spaceLabel;
    QSplitter* mainSplitter;
    
    uint32_t currentDirectory;
    uint32_t currentFileId;
    bool isFileOpen;
    
    void setupUI();
    void createMenuBar();
    void createToolBar();
    void updateFileList();
    void updateFileTable();
    void updateStatusBar();
    void updatePathBar();
    void updateSpaceUsage();
    
    QString formatFileSize(uint32_t size);
    QString formatDateTime(time_t time);
    void showError(const QString& message);
    void showSuccess(const QString& message);
    void showWarning(const QString& message);
    
    class StatisticsDialog : public QDialog {
    public:
        StatisticsDialog(FileSystem::FileSystem* fs, QWidget* parent = nullptr);
    private:
        FileSystem::FileSystem* fs;
    };
};

#endif // MAINWINDOW_H