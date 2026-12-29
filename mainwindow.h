#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include "datalogger.h"
#include "serialmanager.h"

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

private slots:
    void refreshComPort();
    void connectPort();
    void sendCalculation();
    void clearInput();
    void updateUI(SerialManager::ConnectionState state);

private:
    Ui::MainWindow *ui;

    void appendToOutput(const QString &message);
    void logAndShow(const QString &message);

    QString pendingCalculation;
    QString selectedPortName() const;

    DataLogger *dataLogger = nullptr;
    SerialManager *serialManager = nullptr;

};
#endif // MAINWINDOW_H
