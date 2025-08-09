#include "mainwindow.h"
#include <QDir>
#include <QUrl>
#include <QToolBar>
#include <QAction>
#include <QMenu>
#include <QAbstractItemView>
#include <QDesktopServices>
#include <QInputDialog>
#include <QMessageBox>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    // Create view
    view = new QListView(this);

    // Create model first (before using it)
    model = new QFileSystemModel(this);
    model->setFilter(QDir::NoDotAndDotDot | QDir::AllEntries);
    model->setRootPath(QDir::rootPath());
    model->setReadOnly(false); // allow renaming

    // Enable edit triggers (for inline rename if needed)
    view->setEditTriggers(
        QAbstractItemView::EditKeyPressed |
        QAbstractItemView::SelectedClicked |
        QAbstractItemView::DoubleClicked
    );

    // Attach model
    view->setModel(model);
    view->setRootIndex(model->index(QDir::rootPath()));
    currentPath = QDir::rootPath();

    // Toolbar
    QToolBar *toolbar = addToolBar("Navigation");
    QAction *backAction = new QAction("Back", this);
    toolbar->addAction(backAction);

    connect(backAction, &QAction::triggered, this, [=]() {
        if (!history.isEmpty()) {
            currentPath = history.pop();
            view->setRootIndex(model->index(currentPath));
        }
    });

    // Double click: navigate or open
    connect(view, &QListView::doubleClicked, this, [=](const QModelIndex &idx) {
        QString path = model->fileInfo(idx).absoluteFilePath();
        if (model->fileInfo(idx).isDir()) {
            history.push(currentPath);
            currentPath = path;
            view->setRootIndex(model->index(path));
        } else {
            QDesktopServices::openUrl(QUrl::fromLocalFile(path));
        }
    });

    // Context menu
    view->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(view, &QWidget::customContextMenuRequested, this, &MainWindow::showContentMenu);

    // Window setup
    setCentralWidget(view);
    setWindowTitle("File Manager");
    resize(800, 600);
}

MainWindow::~MainWindow()
{
}

void MainWindow::showContentMenu(const QPoint &pos)
{
    QModelIndex index = view->indexAt(pos);
    QMenu menu(this);

    QAction *refreshAction = menu.addAction("Refresh");
    QAction *cutAction = menu.addAction("Cut");
    QAction *copyAction = menu.addAction("Copy");
    QAction *pasteAction = menu.addAction("Paste");
    menu.addSeparator();
    QAction *renameAction = menu.addAction("Rename");

    QAction *selectedAction = menu.exec(view->viewport()->mapToGlobal(pos));

    if (selectedAction == refreshAction) {
        view->setRootIndex(model->index(currentPath));
    }
    else if (selectedAction == renameAction && index.isValid()) {
        QString oldPath = model->filePath(index);
        QFileInfo fi(oldPath);
        QString oldName = fi.fileName();

        QString newName = QInputDialog::getText(this, "Rename", "New name:",
                                                QLineEdit::Normal, oldName);
        if (newName.isEmpty() || newName == oldName) return;

        QDir parentDir = fi.absoluteDir();
        bool ok = parentDir.rename(oldName, newName);
        if (!ok) {
            QMessageBox::warning(this, "Rename failed",
                                 "Could not rename. The file may be open or you may not have permission.");
        } else {
            view->setRootIndex(model->index(currentPath));
        }
    }
    else if(selectedAction == copyAction && index.isValid()){
        clipboardPaths.clear();
        clipboardPaths << model->filePath(index);
        isCutMode = false;
    } else if(selectedAction == pasteAction){
        if(!clipboardPaths.isEmpty()){
            QDir targetDir(currentPath);
            for(const QString &srcPath: clipboardPaths){
                QFileInfo srcInfo(srcPath);
                QString desPath = targetDir.filePath(srcInfo.fileName());
                if(isCutMode){
                    QFile::rename(srcPath, desPath);
                } else{
                    QFile::copy(srcPath, desPath);
                }
            }
        }
        if(isCutMode) clipboardPaths.clear();
        view->setRootIndex(model->index(currentPath));
    }
}
