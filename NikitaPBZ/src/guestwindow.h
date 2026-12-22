#ifndef GUESTWINDOW_H
#define GUESTWINDOW_H

#include <QWidget>
#include <QMessageBox>
#include "dboperations.h"

QT_BEGIN_NAMESPACE
namespace Ui {
class GuestWindow;
}
QT_END_NAMESPACE

class GuestWindow : public QWidget
{
    Q_OBJECT

public:
    explicit GuestWindow(DBOperations &db, QWidget *parent = nullptr);
    ~GuestWindow() override;

private slots:
    void on_findBag_clicked();

    void on_addBag_clicked();

private:
    void clearFound();
    void clearAddFields();

    Ui::GuestWindow *ui;
    DBOperations &db;
};
#endif // GUESTWINDOW_H
