#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "cameracenter.h"
#include "log.h"

MainWindow::MainWindow(QWidget *parent): QMainWindow(parent), ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    glWidget = (OpenglMainWindow *)ui->openGLWidget;
}

MainWindow::~MainWindow()
{
    log_d("fastrvc---main window delete ui.\n");

    delete ui;
}


