#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QVTKOpenGLNativeWidget.h>
#include <vtkSmartPointer.h>
#include <vtkActor.h>
#include <vtkRenderer.h>
#include <vtkProperty.h>

// 前向声明
class MouseInteractorStyle;

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void onDrawModeToggled(bool checked); // 工具栏切换
    void onHiddenLineToggled(bool checked);//消隐模式切换

private:
    Ui::MainWindow *ui;
    QVTKOpenGLNativeWidget* vtkWidget;
    vtkSmartPointer<vtkRenderer> renderer;
    vtkSmartPointer<vtkProperty> actorProp;    // 原始模型属性
    MouseInteractorStyle* myInteractorStyle;   // 自定义交互
    bool isDrawingMode = false;                // 开关状态
};

#endif // MAINWINDOW_H
