#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QList>
#include <QMap>
#include <QStringList>

class QTableWidget;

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
    void loadPlaceholderData();

    // Keeping the screens in step
    QString currentLotId() const;
    QString currentFloorKey() const;
    QStringList allSlotIds() const;
    bool hasActiveBooking(const QStringList &slotIds) const;
    void showFloors();
    void showSlots();
    void saveFloors();
    void saveSlots();
    void refreshLotCombo();
    void refreshBookings();
    void updateReport();
    int bookingIndex(QTableWidget *table);
    int searchSlots();
    void updatePrice();

    // Pop-up forms. isNew: true for Add, false for Edit of the selected row.
    void showRegisterForm();
    void showLotForm(bool isNew);
    void showFloorForm(bool isNew);
    void showSlotForm(bool isNew);
    void showUserForm();
    void showPasswordForm();
    void showExtendForm(QTableWidget *table);
    void showPlateForm(QTableWidget *table);

    // Cancel and remove (ask for confirmation first)
    void cancelSelectedBooking(QTableWidget *table);
    void removeLot();
    void removeFloor();
    void removeSlot();
    void removeUser();

    // Sample data while the backend is not connected
    QMap<QString, QList<QStringList>> floorsByLot;    // lot ID -> floor rows
    QMap<QString, QList<QStringList>> slotsByFloor;   // "lotId/floorId" -> slot rows
    QList<QStringList> allBookings;                   // every booking, oldest first (see BookingField)
    QString loggedInUser;

    Ui::MainWindow *ui;
};
#endif // MAINWINDOW_H
