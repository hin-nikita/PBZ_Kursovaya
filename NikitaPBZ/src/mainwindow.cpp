#include "mainwindow.h"
#include "./ui_mainwindow.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::on_findBag_clicked()
{
    QString name = ui->bagNum->text();


    if(name.isEmpty()){
        QMessageBox::warning(this,"Invalid data","Can't find from DB cause of empty field");
    }
    else{
        this->usersData = (db.ReadFormDB(name.toStdString()));
        ui->number->setText(QString::fromStdString(usersData.baggage));
        ui->flight->setText(QString::fromStdString(usersData.flight));
        ui->passanger->setText(QString::fromStdString(usersData.passenger));
        ui->weight->setText(QString::number(usersData.weight));
        ui->reason->setText(QString::fromStdString(usersData.reason));
    }
}


void MainWindow::on_showAll_clicked()
{
    try {
        std::vector<DBData> allData = db.ReadAllFromDB();

        QDialog *dialog = new QDialog(this);
        dialog->setWindowTitle("Все записи из БД");
        dialog->resize(650, 400);
        dialog->setAttribute(Qt::WA_DeleteOnClose);

        QVBoxLayout *layout = new QVBoxLayout(dialog);
        QListWidget *listWidget = new QListWidget(dialog);
        layout->addWidget(listWidget);

        for (const auto &item : allData) {
            QString rowText = QString("Багаж: %1 | Рейс: %2 | Пассажир: %3 | Вес: %4 | Причина: %5")
                                  .arg(QString::fromStdString(item.baggage))
                                  .arg(QString::fromStdString(item.flight))
                                  .arg(QString::fromStdString(item.passenger))
                                  .arg(item.weight)
                                  .arg(QString::fromStdString(item.reason));

            QListWidgetItem *listItem = new QListWidgetItem(rowText);

            if (item.weight == 0) {
                listItem->setForeground(Qt::red);
            }

            listWidget->addItem(listItem);
        }

        dialog->exec();

    } catch (const std::string &err) {
        QMessageBox::warning(this, "Ошибка БД", QString::fromStdString(err));
    }

}


void MainWindow::on_addBag_clicked()
{
    DBData red;

    QString number = ui->number_2->text();

    QString flight = ui->flight_2->text();

    QString passanger = ui->passanger_2->text();

    QString weight = ui->weight_2->text();

    QString reason = ui->reason_2->text();

    if(number.isEmpty() || flight.isEmpty() || passanger.isEmpty() || reason.isEmpty()){
        QMessageBox::warning(this,"Invalid data","Can't add to DB cause of empty field");
    }
    else{
        red = db.ReadFormDB(number.toStdString());
        if(!red.baggage.empty()){
            QMessageBox::warning(this,"Invalid data","Can't add to DB same name");
            ui->number_2->clear();
            ui->flight_2->clear();
            ui->passanger_2->clear();
            ui->reason_2->clear();
            ui->weight_2->clear();
        }
        else{
            if(db.AddToDB(number.toStdString(),flight.toStdString(),passanger.toStdString(),weight.toInt(),reason.toStdString()) != 0){
                QMessageBox::warning(this,"Invalid data","Бирка должна состоять из 10 новых цифр, вес не может быть отрицательным");
                return;
            }
            ui->number_2->clear();
            ui->flight_2->clear();
            ui->passanger_2->clear();
            ui->reason_2->clear();
            ui->weight_2->clear();
        }
    }
}


void MainWindow::on_delete_2_clicked()
{
     QString name = ui->bagNum_2->text();


    if(name.isEmpty()){
        QMessageBox::warning(this,"Invalid data","Can't delete from DB cause of empty field");
    }
    else{
        if(db.DelFromDB(name.toStdString()) != 0){
            QMessageBox::warning(this,"Invalid data","Запись с такой биркой не найдена");
            return;
        }
        ui->bagNum_2->clear();
    }
}


void MainWindow::on_guestMode_clicked()
{
    if (guestWindow) {
        guestWindow->show();
        guestWindow->raise();
        guestWindow->activateWindow();
        return;
    }

    guestWindow = new GuestWindow(db, this);
    guestWindow->show();
}


void MainWindow::on_update_clicked()
{

    QString number = ui->number_3->text();

    QString flight = ui->flight_3->text();

    QString passanger = ui->passanger_3->text();

    QString weight = ui->weight_3->text();

    QString reason = ui->reason_3->text();

    if(number.isEmpty() || flight.isEmpty() || passanger.isEmpty() || reason.isEmpty()){
        QMessageBox::warning(this,"Invalid data","Can't add to DB cause of empty field");
    }
    else{

            if(db.UpdateInDB(number.toStdString(),flight.toStdString(),passanger.toStdString(),weight.toInt(),reason.toStdString()) != 0){
                QMessageBox::warning(this,"Invalid data","Запись не найдена или данные неверны");
                return;
            }
            ui->number_3->clear();
            ui->flight_3->clear();
            ui->passanger_3->clear();
            ui->reason_3->clear();
            ui->weight_3->clear();
    }
}

