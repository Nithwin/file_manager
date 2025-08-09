#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QSplitter>
#include <QTreeView>
#include <QListView>
#include <QFileSystemModel>
#include <QDesktopServices>
#include <QStack>

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void showContentMenu(const QPoint &pos);
private:
    QSplitter *splitter;
    QTreeView *tree;
    QListView *view;
    QFileSystemModel *model;
    QString currentPath;
    QStack<QString> history;
    QStringList clipboardPaths;
    bool isCutMode = false;

};
#endif // MAINWINDOW_H
