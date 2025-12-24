#include "mainwindow.h"
#include "ui_mainwindow.h"

// VTK 基础与几何头文件
#include <vtkOBJReader.h>
#include <vtkPolyDataMapper.h>
#include <vtkActor.h>
#include <vtkProperty.h>
#include <vtkNamedColors.h>
#include <vtkCamera.h>
#include <vtkPoints.h>
#include <vtkCellArray.h>
#include <vtkTriangle.h>
#include <vtkPolyData.h>

// 交互与显示头文件
#include <QDebug>
#include <vtkInteractorStyleTrackballCamera.h>
#include <vtkRenderWindowInteractor.h>
#include <vtkCellPicker.h>
#include <vtkSphereSource.h>

// --- 1. 自定义交互样式：实现手动选点并划分网格 ---
class MouseInteractorStyle : public vtkInteractorStyleTrackballCamera {
public:
    static MouseInteractorStyle* New();
    vtkTypeMacro(MouseInteractorStyle, vtkInteractorStyleTrackballCamera);

    MouseInteractorStyle() {
        // 初始化存储新网格的数据
        NewMeshPoints = vtkSmartPointer<vtkPoints>::New();
        NewMeshCells = vtkSmartPointer<vtkCellArray>::New();
        NewMeshPolyData = vtkSmartPointer<vtkPolyData>::New();

        NewMeshPolyData->SetPoints(NewMeshPoints);
        NewMeshPolyData->SetPolys(NewMeshCells);

        // 初始化渲染新网格的 Actor
        vtkNew<vtkPolyDataMapper> mapper;
        mapper->SetInputData(NewMeshPolyData);

        MeshActor->SetMapper(mapper);
        MeshActor->GetProperty()->SetColor(0.2, 0.9, 0.2); // 绿色面
        MeshActor->GetProperty()->SetOpacity(0.7);        // 半透明
        MeshActor->GetProperty()->EdgeVisibilityOn();     // 显示边线
        MeshActor->GetProperty()->SetEdgeColor(0, 0, 0);  // 黑色边线
        MeshActor->GetProperty()->SetLineWidth(2.0);
    }

    virtual void OnLeftButtonDown() override {
        // 【关键修复 1】: 在拾取前关闭新面片的拾取功能，防止射线被自己生成的面阻挡
        MeshActor->PickableOff();

        int* clickPos = this->GetInteractor()->GetEventPosition();
        vtkNew<vtkCellPicker> picker;
        picker->SetTolerance(0.0005);

        // 在当前渲染器中进行拾取
        if (picker->Pick(clickPos[0], clickPos[1], 0, this->GetCurrentRenderer())) {
            double* pos = picker->GetPickPosition();

            // A. 添加红色标记小点
            AddMarker(pos);

            // B. 记录坐标点
            vtkIdType pId = NewMeshPoints->InsertNextPoint(pos);
            CurrentFacePoints.push_back(pId);

            // C. 核心逻辑：每满 3 个点，生成一个面
            if (CurrentFacePoints.size() == 3) {
                vtkNew<vtkTriangle> triangle;
                triangle->GetPointIds()->SetId(0, CurrentFacePoints[0]);
                triangle->GetPointIds()->SetId(1, CurrentFacePoints[1]);
                triangle->GetPointIds()->SetId(2, CurrentFacePoints[2]);

                NewMeshCells->InsertNextCell(triangle);

                // 【关键修复 2】: 强制更新数据连接并通知渲染管线
                NewMeshPolyData->SetPolys(NewMeshCells);
                NewMeshPolyData->Modified();

                // 清空计数，开始下一个三角形
                CurrentFacePoints.clear();
                qDebug() << "Successfully created a triangle face!";
            }

            // 刷新窗口
            this->GetInteractor()->GetRenderWindow()->Render();
        }

        // 恢复新面片的拾取功能并转发事件给父类（维持旋转功能）
        MeshActor->PickableOn();
        vtkInteractorStyleTrackballCamera::OnLeftButtonDown();
    }

    // 绘制小红点标记
    void AddMarker(double p[3]) {
        vtkNew<vtkSphereSource> sphere;
        sphere->SetCenter(p);
        sphere->SetRadius(0.02); // 保持你之前调整好的大小
        sphere->SetThetaResolution(16);
        sphere->SetPhiResolution(16);

        vtkNew<vtkPolyDataMapper> mapper;
        mapper->SetInputConnection(sphere->GetOutputPort());

        vtkNew<vtkActor> actor;
        actor->SetMapper(mapper);
        actor->GetProperty()->SetColor(1.0, 0.0, 0.0);
        actor->PickableOff(); // 标记点也不应遮挡射线

        this->GetCurrentRenderer()->AddActor(actor);
    }

    // 将绿色网格 Actor 加入场景
    void SetMeshActorToRenderer(vtkRenderer* ren) {
        ren->AddActor(MeshActor);
    }

private:
    vtkSmartPointer<vtkPoints> NewMeshPoints;
    vtkSmartPointer<vtkCellArray> NewMeshCells;
    vtkSmartPointer<vtkPolyData> NewMeshPolyData;
    vtkNew<vtkActor> MeshActor;
    std::vector<vtkIdType> CurrentFacePoints;
};
vtkStandardNewMacro(MouseInteractorStyle);

// --- 2. MainWindow 构造与初始化 ---

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent), ui(new Ui::MainWindow) {
    ui->setupUi(this);

    // 1. 界面集成
    vtkWidget = new QVTKOpenGLNativeWidget(this);
    if (!ui->centralwidget->layout()) {
        QVBoxLayout* layout = new QVBoxLayout(ui->centralwidget);
        layout->addWidget(vtkWidget);
    } else {
        ui->centralwidget->layout()->addWidget(vtkWidget);
    }

    // 2. 初始化渲染环境
    vtkNew<vtkGenericOpenGLRenderWindow> renderWindow;
    vtkWidget->setRenderWindow(renderWindow);
    vtkWidget->renderWindow()->AddRenderer(renderer);

    // 3. 读取原始模型
    vtkNew<vtkOBJReader> reader;
    reader->SetFileName("D:/download/obj/dixing-2/dixing-final.obj"); // 确保路径正确
    reader->Update();

    // 4. 原始模型 Actor 设置
    vtkNew<vtkPolyDataMapper> mapper;
    mapper->SetInputConnection(reader->GetOutputPort());
    vtkNew<vtkActor> actor;
    actor->SetMapper(mapper);
    actor->GetProperty()->SetRepresentationToWireframe(); // 开启线框模式方便观察
    actor->GetProperty()->SetDiffuseColor(0.7, 0.7, 0.7);

    renderer->AddActor(actor);
    renderer->SetBackground(0.1, 0.2, 0.3); // 背景深蓝色
    renderer->ResetCamera();

    // 5. 设置自定义交互样式
    vtkRenderWindowInteractor* interactor = vtkWidget->renderWindow()->GetInteractor();
    vtkNew<MouseInteractorStyle> myStyle;

    // 关键：将用于实时显示新网格的 Actor 提前加入渲染器
    myStyle->SetMeshActorToRenderer(renderer);

    interactor->SetInteractorStyle(myStyle);
    interactor->Initialize();

    vtkWidget->renderWindow()->Render();
}

MainWindow::~MainWindow() {
    delete ui;
}
