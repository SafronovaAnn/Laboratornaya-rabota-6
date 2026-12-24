#ifndef DATABASE_MANAGER_H
#define DATABASE_MANAGER_H

#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlQueryModel>
#include <QString>
#include <QVariant>

class DatabaseManager {
private:
    QSqlDatabase db;
    QString lastError;

public:
    DatabaseManager();
    ~DatabaseManager();

    bool Connect(const QString& host, int port, const QString& dbName,
                 const QString& user, const QString& password);
    QString GetLastError() const;
    QSqlDatabase GetDatabase() const { return db; }

    bool AddCustomer(const QString& fullName, const QString& phone, const QString& address);
    bool AddCourier(const QString& fullName, const QString& transport);
    bool AddDish(const QString& title, const QString& category, double price);
    bool AddOrder(unsigned customerId, const QVariant& courierId,
                  const QString& date, const QString& status);
    bool AddOrderItem(unsigned orderId, unsigned dishId, unsigned quantity);

    bool UpdateOrderStatus(unsigned orderId, const QString& newStatus);
    bool DeleteDish(unsigned dishId);

    bool FillQueryModel(QSqlQueryModel* model, const QString& queryText);
    bool FillDishesAbovePrice(QSqlQueryModel* model, double minPrice);
};

#endif