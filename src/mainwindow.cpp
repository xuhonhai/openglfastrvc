#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "cameracenter.h"
#include "log.h"

MainWindow::MainWindow(QWidget *parent): QMainWindow(parent), ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    log_d("fastrvc---new opengl window start.\n");
    glWidget = new OpenglMainWindow(this);
    log_d("fastrvc---new opengl window end.\n");

    glWidget->setFixedSize(2560, 1440);

    log_d("fastrvc---setCentralWidget start.\n");
    setCentralWidget(glWidget);
    log_d("fastrvc---setCentralWidget end.\n");
}

MainWindow::~MainWindow()
{
    log_d("fastrvc---main window delete ui.\n");

    delete ui;
}


