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
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void onLoginClicked();
    void showClientInterface();
    void showPersonnelInterface();
    void showLocauxInterface();
    void showFournisseurInterface();
    void showProduitsInterface();

private:
    Ui::MainWindow *ui;
    bool checkCredentials(const QString &username, const QString &password);
};
#endif // MAINWINDOW_H
