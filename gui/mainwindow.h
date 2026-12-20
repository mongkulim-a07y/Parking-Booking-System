#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QList>
#include <QStringList>

#include <memory>

class QTableWidget;
class ParkingSystem;   // the backend; included in mainwindow.cpp only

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

private:
    void logIn();
    void logOut();

    // Keeping the screens in step with the backend
    QString currentLotId() const;
    QString currentFloorId() const;
    void refreshAll();
    void refreshLots();
    void refreshUsers();
    void showFloors();
    void showSlots();
    void refreshLotCombo();
    void refreshBookings();
    void updateReport();
    QString selectedBookingId(QTableWidget *table);
    int searchSlots();
    void updatePrice();
    int totalHours() const;     // number in hoursSpin converted to hours (daily x 24, weekly x 168)
    void unitChanged();         // Hourly/Daily/Weekly changed: set the limit of hoursSpin

    // Pop-up forms. isNew: true for Add, false for Edit of the selected row.
    void showRegisterForm();
    void showLotForm(bool isNew);
    void showFloorForm(bool isNew);
    void showSlotForm(bool isNew);
    void showUserForm();
    void showPasswordForm();
    void showExtendForm(QTableWidget *table);
    void showPlateForm(QTableWidget *table);

    // Actions on the selected booking
    void bookSelectedSlot();
    void checkInSelected(QTableWidget *table);
    void checkOutSelected(QTableWidget *table);
    void cancelSelectedBooking(QTableWidget *table);
    void purgeBookings();

    // Remove (asks for confirmation first)
    void removeLot();
    void removeFloor();
    void removeSlot();
    void removeUser();

    std::unique_ptr<ParkingSystem> system;   // all data lives here; the tables only show it
    Ui::MainWindow *ui;
};
#endif // MAINWINDOW_H
