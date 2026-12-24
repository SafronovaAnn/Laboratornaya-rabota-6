#include <QApplication>
#include <QMessageBox>
#include <QInputDialog>
#include <QLineEdit>
#include <QSqlDatabase>
#include "DatabaseManager.h"
#include "MainWindow.h"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);

    if (!QSqlDatabase::isDriverAvailable("QPSQL")) {
        QMessageBox::critical(nullptr, "Ошибка драйвера", "Драйвер QPSQL недоступен.");
        return 1;
    }

    bool ok = false;
    QString pass = QInputDialog::getText(nullptr, "Пароль", "Введите пароль PostgreSQL:",
                                         QLineEdit::Password, "", &ok);
    if (!ok) return 1;

    DatabaseManager dbManager;
    if (!dbManager.Connect("localhost", 5432, "food_delivery", "postgres", pass)) {
        QMessageBox::critical(nullptr, "Ошибка подключения",
                              "Не удалось подключиться к PostgreSQL:\n" + dbManager.GetLastError());
        return 1;
    }

    MainWindow window(dbManager);
    window.show();

    return app.exec();
}