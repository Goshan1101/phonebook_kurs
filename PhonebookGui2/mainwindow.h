#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTableWidget>
#include <QLineEdit>
#include <QComboBox>
#include <QLabel>
#include <memory>
#include "IContactStorage.h"

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void onAddClicked();
    void onEditClicked();
    void onDeleteClicked();
    void onSearchTextChanged(const QString &text);
    void onSortChanged();
    void onStorageModeChanged(int index);

private:
    std::unique_ptr<IContactStorage> m_storage;

    QTableWidget *tableContacts;
    QLineEdit *editSearch;
    QComboBox *comboSortField;
    QComboBox *comboSortOrder;
    QComboBox *comboStorageMode;
    QLabel *lblStatus;

    void setupUi();
    void initStorage(const QString& mode);
    void refreshTable(const std::vector<Contact>& contacts);
};

#endif // MAINWINDOW_H
