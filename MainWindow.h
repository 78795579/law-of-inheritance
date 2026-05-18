#pragma once

#include <QMainWindow>
#include <QStackedWidget>

class SandboxWidget;
class MendelWidget;

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);

public slots:
    void showModeSelector();
    void showSandbox();
    void showMendel();

private:
    QStackedWidget *m_stack;
    SandboxWidget  *m_sandbox;
    MendelWidget   *m_mendel;
};
