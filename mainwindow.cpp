#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QVBoxLayout>
#include <QToolBar>
#include <QDebug>

#include <vtkOBJReader.h>
#include <vtkPolyDataMapper.h>
#include <vtkGenericOpenGLRenderWindow.h>
#include <vtkRenderWindowInteractor.h>
#include <vtkCellPicker.h>
#include <vtkSphereSource.h>
#include <vtkPoints.h>
#include <vtkCellArray.h>
#include <vtkTriangle.h>
#include <vtkPolyData.h>
#include <vtkInteractorStyleTrackballCamera.h>
#include <vtkMapper.h>
#include <vtkProperty.h>

// =================================================================
// 自定义交互样式类
// =================================================================
class MouseInteractorStyle : public vtkInteractorStyleTrackballCamera {
public:
    static MouseInteractorStyle* New();
    vtkTypeMacro(MouseInteractorStyle, vtkInteractorStyleTrackballCamera);

    MouseInteractorStyle() {
        NewMeshPoints = vtkSmartPointer<vtkPoints>::New();
        NewMeshCells = vtkSmartPointer<vtkCellArray>::New();
        NewMeshPolyData = vtkSmartPointer<vtkPolyData>::New();
        NewMeshPolyData->SetPoints(NewMeshPoints);
        NewMeshPolyData->SetPolys(NewMeshCells);

        MeshActor = vtkSmartPointer<vtkActor>::New();
        vtkNew<vtkPolyDataMapper> mapper;
        mapper->SetInputData(NewMeshPolyData);

        // 设置相对偏移，使其永远在原始地形上方
        mapper->SetRelativeCoincidentTopologyPolygonOffsetParameters(-1.0, -1.0);
        MeshActor->SetMapper(mapper);

        auto prop = MeshActor->GetProperty();
        prop->SetColor(0.2, 0.9, 0.2);
        prop->SetOpacity(1.0);
        prop->SetLineWidth(3.0);
        prop->EdgeVisibilityOn();
        prop->SetEdgeColor(0, 1, 0);

        // --- 核心修复：解决顶点顺序造成的背面剔除问题 ---
        prop->BackfaceCullingOff();  // 关闭背面剔除，使正反面都可见
        prop->SetAmbient(0.3);       // 稍微增加环境光，确保反面也不至于全黑
    }

    virtual void OnChar() override {
        char key = this->GetInteractor()->GetKeyCode();
        if (key == 'w' || key == 'W') {
            if (TargetProp) {
                int mode = TargetProp->GetRepresentation();
                if (mode == VTK_WIREFRAME) {
                    TargetProp->SetRepresentationToSurface();
                    TargetProp->EdgeVisibilityOff();
                } else {
                    TargetProp->SetRepresentationToWireframe();
                }
                this->GetInteractor()->GetRenderWindow()->Render();
            }
            return;
        }
        vtkInteractorStyleTrackballCamera::OnChar();
    }

    virtual void OnLeftButtonDown() override {
        if (!IsDrawingMode || !*IsDrawingMode) {
            vtkInteractorStyleTrackballCamera::OnLeftButtonDown();
            return;
        }
        int* clickPos = this->GetInteractor()->GetEventPosition();
        vtkNew<vtkCellPicker> picker;
        picker->SetTolerance(0.005);
        MeshActor->PickableOff();
        if (picker->Pick(clickPos[0], clickPos[1], 0, this->GetCurrentRenderer())) {
            double* pos = picker->GetPickPosition();
            vtkIdType pId = NewMeshPoints->InsertNextPoint(pos);
            CurrentFaceIds.push_back(pId);

            // 添加标记点
            AddMarker(pos);

            if (CurrentFaceIds.size() == 3) {
                vtkNew<vtkTriangle> tri;
                for(int i=0; i<3; ++i) tri->GetPointIds()->SetId(i, CurrentFaceIds[i]);
                NewMeshCells->InsertNextCell(tri);

                NewMeshPoints->Modified();
                NewMeshCells->Modified();
                NewMeshPolyData->Modified();

                // --- 核心修复：成面后清除红点 ---
                ClearMarkers();
                CurrentFaceIds.clear();
            }
            this->GetInteractor()->GetRenderWindow()->Render();
        }
        MeshActor->PickableOn();
    }

    void AddMarker(double p[3]) {
        vtkNew<vtkSphereSource> ss;
        ss->SetCenter(p);
        ss->SetRadius(0.012); // 稍微加大一点
        vtkNew<vtkPolyDataMapper> m;
        m->SetInputConnection(ss->GetOutputPort());
        m->SetRelativeCoincidentTopologyPolygonOffsetParameters(-2.0, -2.0);

        vtkNew<vtkActor> a;
        a->SetMapper(m);
        a->GetProperty()->SetColor(1, 0, 0); // 红色
        a->PickableOff();

        this->GetCurrentRenderer()->AddActor(a);
        // 保存标记点引用
        MarkerActors.push_back(a);
    }

    // --- 核心修复：清除所有标记点 Actor ---
    void ClearMarkers() {
        for (auto& actor : MarkerActors) {
            this->GetCurrentRenderer()->RemoveActor(actor);
        }
        MarkerActors.clear();
    }

    void SetTargetProp(vtkProperty* p) { TargetProp = p; }
    void SetDrawModePtr(bool* ptr) { IsDrawingMode = ptr; }
    vtkActor* GetMeshActor() { return MeshActor; }

private:
    vtkSmartPointer<vtkPoints> NewMeshPoints;
    vtkSmartPointer<vtkCellArray> NewMeshCells;
    vtkSmartPointer<vtkPolyData> NewMeshPolyData;
    vtkSmartPointer<vtkActor> MeshActor;
    vtkProperty* TargetProp = nullptr;
    std::vector<vtkIdType> CurrentFaceIds;

    // 记录当前未成面时的标记点
    std::vector<vtkSmartPointer<vtkActor>> MarkerActors;
    bool* IsDrawingMode = nullptr;
};
vtkStandardNewMacro(MouseInteractorStyle);

// =================================================================
// MainWindow 实现部分
// =================================================================
MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent), ui(new Ui::MainWindow) {
    ui->setupUi(this);

    vtkMapper::SetResolveCoincidentTopologyToPolygonOffset();

    vtkWidget = new QVTKOpenGLNativeWidget(this);
    setCentralWidget(vtkWidget);
    vtkNew<vtkGenericOpenGLRenderWindow> rw;
    vtkWidget->setRenderWindow(rw);
    renderer = vtkSmartPointer<vtkRenderer>::New();
    rw->AddRenderer(renderer);

    vtkNew<vtkOBJReader> reader;
    reader->SetFileName("D:/download/obj/dixing-2/dixing-final.obj");
    reader->Update();

    vtkNew<vtkPolyDataMapper> mapper;
    mapper->SetInputConnection(reader->GetOutputPort());
    mapper->SetRelativeCoincidentTopologyPolygonOffsetParameters(1.0, 1.0);

    vtkNew<vtkActor> actor;
    actor->SetMapper(mapper);
    actorProp = vtkSmartPointer<vtkProperty>::New();
    actorProp->SetRepresentationToSurface();
    actorProp->SetDiffuseColor(0.6, 0.6, 0.6);
    actor->SetProperty(actorProp);
    renderer->AddActor(actor);

    myInteractorStyle = MouseInteractorStyle::New();
    myInteractorStyle->SetTargetProp(actorProp);
    myInteractorStyle->SetDrawModePtr(&isDrawingMode);
    renderer->AddActor(myInteractorStyle->GetMeshActor());
    vtkWidget->renderWindow()->GetInteractor()->SetInteractorStyle(myInteractorStyle);

    QToolBar* tb = addToolBar("Tools");
    QAction* drawAct = tb->addAction("Draw Mode");
    drawAct->setCheckable(true);
    connect(drawAct, &QAction::toggled, this, &MainWindow::onDrawModeToggled);

    QAction* hiddenLineAct = tb->addAction("Hidden Line Mode");
    hiddenLineAct->setCheckable(true);
    connect(hiddenLineAct, &QAction::toggled, this, &MainWindow::onHiddenLineToggled);

    renderer->SetBackground(0.2, 0.2, 0.2);
    renderer->ResetCamera();
}

// 保持你原有的消隐逻辑不动
void MainWindow::onHiddenLineToggled(bool checked) {
    if (checked) {
        actorProp->SetRepresentationToSurface();
        actorProp->EdgeVisibilityOn();
        actorProp->SetEdgeColor(1, 1, 1);
        actorProp->SetAmbient(0.2);
    } else {
        actorProp->EdgeVisibilityOff();
        actorProp->SetRepresentationToSurface();
    }
    vtkWidget->renderWindow()->Render();
}

void MainWindow::onDrawModeToggled(bool checked) {
    isDrawingMode = checked;
}

MainWindow::~MainWindow() {
    if (myInteractorStyle) myInteractorStyle->Delete();
    delete ui;
}
