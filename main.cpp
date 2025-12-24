#include "mainwindow.h"
#include <QApplication>
#include <QSurfaceFormat>
#include <QVTKOpenGLNativeWidget.h>

#include <vtkAutoInit.h>
VTK_MODULE_INIT(vtkRenderingOpenGL2);
VTK_MODULE_INIT(vtkInteractionStyle);
VTK_MODULE_INIT(vtkRenderingFreeType); // 如果需要文字渲染

int main(int argc, char *argv[]) {
    // 1. 在创建 QApplication 之前设置 OpenGL 格式
    // 注意：不要直接调用 QVTKOpenGLNativeWidget::defaultFormat()，
    // 某些版本它会触发 QWidget 构造。手动设置更安全。
    QSurfaceFormat fmt;
    fmt.setRenderableType(QSurfaceFormat::OpenGL);
    fmt.setVersion(3, 2);
    fmt.setProfile(QSurfaceFormat::CoreProfile);
    fmt.setSwapBehavior(QSurfaceFormat::DoubleBuffer);
    fmt.setRedBufferSize(8);
    fmt.setGreenBufferSize(8);
    fmt.setBlueBufferSize(8);
    fmt.setDepthBufferSize(24);
    fmt.setStencilBufferSize(8);
    fmt.setAlphaBufferSize(8);
    fmt.setStereo(false);
    fmt.setSamples(0); // 如果需要抗锯齿可以改大
    QSurfaceFormat::setDefaultFormat(fmt);

    // 2. 确保 QApplication 在任何窗口之前构造
    QApplication a(argc, argv);

    MainWindow w;
    w.show();

    return a.exec();
}
