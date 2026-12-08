#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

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

    // Pop-up forms. isNew: true for Add, false for Edit of the selected row.
    void showRegisterForm();
    void showLotForm(bool isNew);
    void showFloorForm(bool isNew);
    void showSlotForm(bool isNew);
    void showUserForm();
    void showExtendForm();

    Ui::MainWindow *ui;
};
#endif // MAINWINDOW_H
