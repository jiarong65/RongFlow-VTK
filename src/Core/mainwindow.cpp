#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "IRenderer/RendererFactory.h"
#include "Core/RongineMeshEditor.h"
#include <QVTKOpenGLNativeWidget.h>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), ui(new Ui::MainWindow) {
    ui->setupUi(this);

    m_vtkWidget = new QVTKOpenGLNativeWidget(this);
    setCentralWidget(m_vtkWidget);

    // 工厂创建渲染后端
    auto backend = RendererFactory::Create(RendererAPI::VTK);
    backend->Init(m_vtkWidget);

    m_Renderer = std::move(backend);
    m_MeshEditor = std::make_unique<RongineMeshEditor>(m_Renderer);

    //m_MeshEditor->OpenModel("D:/download/obj/AM_131_CITY_001_set_004/AM_131_CITY_001_set_004.obj");
    m_MeshEditor->OpenModel("D:/download/obj/tmp/dixing-final.obj");
}

MainWindow::~MainWindow() { delete ui; }
