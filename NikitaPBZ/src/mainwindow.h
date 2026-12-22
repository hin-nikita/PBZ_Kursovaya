#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include "dboperations.h"
#include <QMessageBox>
#include <vector>
#include <QDialog>
#include <QVBoxLayout>
#include <QListWidget>
#include <QListWidgetItem>
#include <QPointer>
#include "guestwindow.h"

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private slots:
    void on_findBag_clicked();

    void on_showAll_clicked();

    void on_addBag_clicked();

    void on_delete_2_clicked();

    void on_update_clicked();

    void on_guestMode_clicked();

private:
    Ui::MainWindow *ui;
    DBOperations db;
    DBData usersData;
    QPointer<GuestWindow> guestWindow;
};
#endif // MAINWINDOW_H
