#include "guestwindow.h"
#include "./ui_guestwindow.h"

GuestWindow::GuestWindow(DBOperations &db, QWidget *parent)
    : QWidget(parent, Qt::Window)
    , ui(new Ui::GuestWindow)
    , db(db)
{
    ui->setupUi(this);
    setAttribute(Qt::WA_DeleteOnClose);
}

GuestWindow::~GuestWindow()
{
    delete ui;
}

void GuestWindow::clearFound()
{
    ui->number->clear();
    ui->flight->clear();
    ui->passanger->clear();
    ui->weight->clear();
    ui->reason->clear();
}

void GuestWindow::clearAddFields()
{
    ui->number_2->clear();
    ui->flight_2->clear();
    ui->passanger_2->clear();
    ui->weight_2->clear();
    ui->reason_2->clear();
}

void GuestWindow::on_findBag_clicked()
{
    QString name = ui->bagNum->text().trimmed();

    if (name.isEmpty()) {
        QMessageBox::warning(this, "Invalid data", "Can't find from DB cause of empty field");
        return;
    }

    try {
        DBData found = db.ReadFormDB(name.toStdString());

        if (found.baggage.empty()) {
            clearFound();
            QMessageBox::information(this, "Поиск", "Багаж с такой биркой не найден");
            return;
        }

        ui->number->setText(QString::fromStdString(found.baggage));
        ui->flight->setText(QString::fromStdString(found.flight));
        ui->passanger->setText(QString::fromStdString(found.passenger));
        ui->weight->setText(QString::number(found.weight));
        ui->reason->setText(QString::fromStdString(found.reason));
    } catch (const std::string &err) {
        QMessageBox::warning(this, "Ошибка БД", QString::fromStdString(err));
    }
}

void GuestWindow::on_addBag_clicked()
{
    QString number = ui->number_2->text().trimmed();
    QString flight = ui->flight_2->text().trimmed();
    QString passanger = ui->passanger_2->text().trimmed();
    QString weightText = ui->weight_2->text().trimmed();
    QString reason = ui->reason_2->text().trimmed();

    if (number.isEmpty() || flight.isEmpty() || passanger.isEmpty() || reason.isEmpty()) {
        QMessageBox::warning(this, "Invalid data", "Can't add to DB cause of empty field");
        return;
    }

    int weight = 0;
    if (!weightText.isEmpty()) {
        bool ok = false;
        weight = weightText.toInt(&ok);
        if (!ok || weight < 0) {
            QMessageBox::warning(this, "Invalid data", "Вес должен быть целым неотрицательным числом");
            return;
        }
    }

    try {
        DBData existing = db.ReadFormDB(number.toStdString());
        if (!existing.baggage.empty()) {
            QMessageBox::warning(this, "Invalid data", "Can't add to DB same name");
            clearAddFields();
            return;
        }

        if (db.AddToDB(number.toStdString(), flight.toStdString(), passanger.toStdString(),
                       weight, reason.toStdString()) != 0) {
            QMessageBox::warning(this, "Ошибка БД", "Не удалось добавить запись");
            return;
        }

        clearAddFields();
        QMessageBox::information(this, "Добавление", "Багаж добавлен");
    } catch (const std::string &err) {
        QMessageBox::warning(this, "Ошибка БД", QString::fromStdString(err));
    }
}
