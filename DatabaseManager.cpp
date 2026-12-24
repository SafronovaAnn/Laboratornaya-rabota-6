#include "DatabaseManager.h"
#include <QSqlError>
#include <QVariant>
#include <QStringList>
#include <QFile>
#include <QCoreApplication>

DatabaseManager::DatabaseManager() {}

DatabaseManager::~DatabaseManager() {
    if (db.isOpen()) {
        db.close();
    }
}

bool DatabaseManager::Connect(const QString& host, int port, const QString& dbName,
                              const QString& user, const QString& password) {
    const QString adminConnName = "admin_setup_conn";

    {
        QSqlDatabase adminDb = QSqlDatabase::addDatabase("QPSQL", adminConnName);
        adminDb.setHostName(host);
        adminDb.setPort(port);
        adminDb.setDatabaseName("postgres");
        adminDb.setUserName(user);
        adminDb.setPassword(password);

        if (!adminDb.open()) {
            lastError = adminDb.lastError().text();
            adminDb.close();
            adminDb = QSqlDatabase();
            QSqlDatabase::removeDatabase(adminConnName);
            return false;
        }

        QSqlQuery checkQuery(adminDb);
        if (!checkQuery.prepare("SELECT 1 FROM pg_database WHERE datname = :dbname;")) {
            lastError = checkQuery.lastError().text();
            adminDb.close();
            adminDb = QSqlDatabase();
            QSqlDatabase::removeDatabase(adminConnName);
            return false;
        }
        checkQuery.bindValue(":dbname", dbName);
        if (!checkQuery.exec()) {
            lastError = checkQuery.lastError().text();
            adminDb.close();
            adminDb = QSqlDatabase();
            QSqlDatabase::removeDatabase(adminConnName);
            return false;
        }

        if (!checkQuery.next()) {
            QSqlQuery createDbQuery(adminDb);
            if (!createDbQuery.exec(QString("CREATE DATABASE \"%1\";").arg(dbName))) {
                lastError = createDbQuery.lastError().text();
                adminDb.close();
                adminDb = QSqlDatabase();
                QSqlDatabase::removeDatabase(adminConnName);
                return false;
            }
        }

        adminDb.close();
    }
    QSqlDatabase::removeDatabase(adminConnName);

    if (QSqlDatabase::contains("qt_sql_default_connection")) {
        db = QSqlDatabase::database("qt_sql_default_connection");
        if (db.isOpen()) {
            db.close();
        }
    } else {
        db = QSqlDatabase::addDatabase("QPSQL");
    }

    db.setHostName(host);
    db.setPort(port);
    db.setDatabaseName(dbName);
    db.setUserName(user);
    db.setPassword(password);

    if (!db.open()) {
        lastError = db.lastError().text();
        return false;
    }

    QFile sqlFile(QCoreApplication::applicationDirPath() + "/database.sql");
    if (!sqlFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        lastError = QString("Не удалось открыть database.sql: %1").arg(sqlFile.errorString());
        return false;
    }
    const QString ddl = QString::fromUtf8(sqlFile.readAll());
    sqlFile.close();

    QSqlQuery initQuery(db);
    if (!initQuery.exec(ddl)) {
        lastError = initQuery.lastError().text();
        return false;
    }

    lastError.clear();
    return true;
}

QString DatabaseManager::GetLastError() const {
    return lastError;
}

bool DatabaseManager::AddCustomer(const QString& fullName, const QString& phone,
                                  const QString& address) {
    QSqlQuery query(db);
    if (!query.prepare("INSERT INTO customers (full_name, phone, address) "
                       "VALUES (:name, :phone, :address);")) {
        lastError = query.lastError().text();
        return false;
    }
    query.bindValue(":name", fullName);
    query.bindValue(":phone", phone);
    query.bindValue(":address", address);
    if (!query.exec()) {
        lastError = query.lastError().text();
        return false;
    }
    lastError.clear();
    return true;
}

bool DatabaseManager::AddCourier(const QString& fullName, const QString& transport) {
    QSqlQuery query(db);
    if (!query.prepare("INSERT INTO couriers (full_name, transport) "
                       "VALUES (:name, :transport);")) {
        lastError = query.lastError().text();
        return false;
    }
    query.bindValue(":name", fullName);
    query.bindValue(":transport", transport);
    if (!query.exec()) {
        lastError = query.lastError().text();
        return false;
    }
    lastError.clear();
    return true;
}

bool DatabaseManager::AddDish(const QString& title, const QString& category, double price) {
    QSqlQuery query(db);
    if (!query.prepare("INSERT INTO dishes (title, category, price) "
                       "VALUES (:title, :category, :price);")) {
        lastError = query.lastError().text();
        return false;
    }
    query.bindValue(":title", title);
    query.bindValue(":category", category);
    query.bindValue(":price", price);
    if (!query.exec()) {
        lastError = query.lastError().text();
        return false;
    }
    lastError.clear();
    return true;
}

bool DatabaseManager::AddOrder(unsigned customerId, const QVariant& courierId,
                               const QString& date, const QString& status) {
    QSqlQuery query(db);
    if (!query.prepare("INSERT INTO orders (customer_id, courier_id, order_date, status) "
                       "VALUES (:custId, :courId, :date, :status);")) {
        lastError = query.lastError().text();
        return false;
    }
    query.bindValue(":custId", customerId);
    query.bindValue(":courId", courierId);
    query.bindValue(":date", date);
    query.bindValue(":status", status);
    if (!query.exec()) {
        lastError = query.lastError().text();
        return false;
    }
    lastError.clear();
    return true;
}

bool DatabaseManager::AddOrderItem(unsigned orderId, unsigned dishId, unsigned quantity) {
    QSqlQuery query(db);
    if (!query.prepare("INSERT INTO order_items (order_id, dish_id, quantity) "
                       "VALUES (:orderId, :dishId, :qty) "
                       "ON CONFLICT (order_id, dish_id) "
                       "DO UPDATE SET quantity = order_items.quantity + EXCLUDED.quantity;")) {
        lastError = query.lastError().text();
        return false;
    }
    query.bindValue(":orderId", orderId);
    query.bindValue(":dishId", dishId);
    query.bindValue(":qty", quantity);
    if (!query.exec()) {
        lastError = query.lastError().text();
        return false;
    }
    lastError.clear();
    return true;
}


bool DatabaseManager::UpdateOrderStatus(unsigned orderId, const QString& newStatus) {
    QSqlQuery query(db);
    if (!query.prepare("UPDATE orders SET status = :status WHERE order_id = :id;")) {
        lastError = query.lastError().text();
        return false;
    }
    query.bindValue(":status", newStatus);
    query.bindValue(":id", orderId);
    if (!query.exec()) {
        lastError = query.lastError().text();
        return false;
    }
    if (query.numRowsAffected() == 0) {
        lastError = QString("Заказ с ID %1 не найден.").arg(orderId);
        return false;
    }
    lastError.clear();
    return true;
}

bool DatabaseManager::DeleteDish(unsigned dishId) {
    QSqlQuery query(db);
    if (!query.prepare("DELETE FROM dishes WHERE dish_id = :id;")) {
        lastError = query.lastError().text();
        return false;
    }
    query.bindValue(":id", dishId);
    if (!query.exec()) {
        lastError = query.lastError().text();
        return false;
    }
    if (query.numRowsAffected() == 0) {
        lastError = QString("Блюдо с ID %1 не найдено.").arg(dishId);
        return false;
    }
    lastError.clear();
    return true;
}

bool DatabaseManager::FillQueryModel(QSqlQueryModel* model, const QString& queryText) {
    model->setQuery(queryText, db);
    if (model->lastError().isValid()) {
        lastError = model->lastError().text();
        return false;
    }
    lastError.clear();
    return true;
}

bool DatabaseManager::FillDishesAbovePrice(QSqlQueryModel* model, double minPrice) {
    QSqlQuery query(db);
    if (!query.prepare(R"(SELECT title AS "Название", category AS "Категория", price AS "Цена"
                          FROM dishes WHERE price >= :minPrice;)")) {
        lastError = query.lastError().text();
        return false;
    }
    query.bindValue(":minPrice", minPrice);
    if (!query.exec()) {
        lastError = query.lastError().text();
        return false;
    }
    model->setQuery(query);
    if (model->lastError().isValid()) {
        lastError = model->lastError().text();
        return false;
    }
    lastError.clear();
    return true;
}