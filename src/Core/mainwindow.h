#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <memory>

// 前向声明，减少头文件依赖
class IRenderer;
class RongineMeshEditor;
class QVTKOpenGLNativeWidget;

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private:
    Ui::MainWindow *ui;

    // 引擎组件
    QVTKOpenGLNativeWidget* m_vtkWidget;           // 具体的 UI 渲染窗口
    std::shared_ptr<IRenderer> m_Renderer;         // 抽象渲染后端
    std::unique_ptr<RongineMeshEditor> m_MeshEditor; // 核心编辑器逻辑
};

#endif // MAINWINDOW_H
