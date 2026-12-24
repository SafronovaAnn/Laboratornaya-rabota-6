#ifndef MAIN_WINDOW_H
#define MAIN_WINDOW_H

#include <QMainWindow>
#include <QTableView>
#include <QSqlQueryModel>
#include <QLineEdit>
#include <QComboBox>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QDateEdit>
#include "DatabaseManager.h"

class MainWindow : public QMainWindow {
    Q_OBJECT

private:
    DatabaseManager& dbManager;
    QSqlQueryModel* tableModel = nullptr;
    QTableView* tableView = nullptr;
    QComboBox* querySelector = nullptr;
    QLineEdit* priceFilterEdit = nullptr;

    QLineEdit* custNameEdit = nullptr;
    QLineEdit* custPhoneEdit = nullptr;
    QLineEdit* custAddressEdit = nullptr;

    QLineEdit* courNameEdit = nullptr;
    QComboBox* courTransportCombo = nullptr;

    QLineEdit* dishTitleEdit = nullptr;
    QLineEdit* dishCategoryEdit = nullptr;
    QDoubleSpinBox* dishPriceSpin = nullptr;

    QComboBox* orderCustCombo = nullptr;
    QComboBox* orderCourCombo = nullptr;
    QDateEdit* orderDateEdit = nullptr;

    QComboBox* itemOrderCombo = nullptr;
    QComboBox* itemDishCombo = nullptr;
    QSpinBox* itemQtySpin = nullptr;

    QComboBox* updOrderCombo = nullptr;
    QComboBox* updStatusCombo = nullptr;
    QComboBox* delDishCombo = nullptr;

    void SetupUi();
    QWidget* CreateDataEntryTab();
    QWidget* CreateQueriesTab();

    void ReloadOrderCombos();
    void ReloadDishCombos();
    void ReloadCustomerCombo();
    void ReloadCourierCombo();

    static bool IsValidFullName(const QString& text, QString& errorMsg);
    static bool IsValidPhone(const QString& text, QString& errorMsg);

private slots:
    void OnAddCustomer();
    void OnAddCourier();
    void OnAddDish();
    void OnAddOrder();
    void OnAddOrderItem();
    void OnUpdateOrderStatus();
    void OnDeleteDish();
    void OnRunSelectedQuery();

public:
    MainWindow(DatabaseManager& manager, QWidget* parent = nullptr);
    ~MainWindow();
};

#endif