#include "VtkRendererImpl.h"
#include <QVTKOpenGLNativeWidget.h>
#include <vtkOBJReader.h>
#include <vtkPolyDataMapper.h>
#include <vtkActor.h>
#include <vtkAxesActor.h>
#include <vtkProperty.h>
#include <vtkJPEGReader.h> // 根据图片格式选择 PNGReader 或 JPEGReader
#include <vtkImageReader2Factory.h> // 或者使用工厂自动识别格式
#include <vtkTexture.h>
#include <vtkOBJImporter.h>
#include <vtkTIFFReader.h> // 必须包含，因为你的图片是 .tif 格式
#include <vtkTIFFReader.h>

// 内部物体包装类实现
class VtkRenderable : public IRenderable {
public:
    // 改用列表存储，因为 Importer 会生成很多个 Actor
    std::vector<vtkSmartPointer<vtkActor>> actors;

    void SetVisible(bool v) override {
        for(auto& actor : actors) {
            if(actor) actor->SetVisibility(v ? 1 : 0);
        }
    }
};

VtkRendererImpl::VtkRendererImpl() {
    m_Renderer = vtkSmartPointer<vtkRenderer>::New();
    m_RenderWindow = vtkSmartPointer<vtkGenericOpenGLRenderWindow>::New();
    m_RenderWindow->AddRenderer(m_Renderer);
}

VtkRendererImpl::~VtkRendererImpl() {}

void VtkRendererImpl::Init(void* windowHandle) {
    auto widget = static_cast<QVTKOpenGLNativeWidget*>(windowHandle);
    widget->setRenderWindow(m_RenderWindow);
}

void VtkRendererImpl::SetBackground(double r, double g, double b) {
    m_Renderer->SetBackground(r, g, b);
}

void VtkRendererImpl::ShowAxes(bool visible) {
    if (!m_AxesWidget) {
        vtkNew<vtkAxesActor> axes;
        m_AxesWidget = vtkSmartPointer<vtkOrientationMarkerWidget>::New();
        m_AxesWidget->SetOrientationMarker(axes);
        m_AxesWidget->SetInteractor(m_RenderWindow->GetInteractor());
        m_AxesWidget->SetViewport(0.0, 0.0, 0.15, 0.15);
    }
    m_AxesWidget->SetEnabled(visible ? 1 : 0);
}

std::shared_ptr<IRenderable> VtkRendererImpl::LoadModel(const std::string& path) {
    // 1. 路径处理
    std::string mtlPath = path.substr(0, path.find_last_of(".")) + ".mtl";
    std::string textureDir = path.substr(0, path.find_last_of("/\\"));

    // 2. 创建临时渲染环境（隔离环境）
    vtkNew<vtkRenderer> tempRenderer;
    vtkNew<vtkGenericOpenGLRenderWindow> tempWindow;
    tempWindow->AddRenderer(tempRenderer);

    // 3. 配置 Importer
    vtkNew<vtkOBJImporter> importer;
    importer->SetFileName(path.c_str());
    importer->SetFileNameMTL(mtlPath.c_str());
    importer->SetTexturePath(textureDir.c_str());
    importer->SetRenderWindow(tempWindow);
    importer->Update();

    auto res = std::make_shared<VtkRenderable>();

    // 4. 提取 Actor 并进行关键属性修正
    auto actorCollection = tempRenderer->GetActors();
    actorCollection->InitTraversal();

    for (vtkIdType i = 0; i < actorCollection->GetNumberOfItems(); ++i) {
        vtkActor* actor = actorCollection->GetNextActor();
        if (!actor) continue;

        // --- 1. 解决深度冲突 (Z-Fighting) 的核心代码 ---
        auto mapper = actor->GetMapper();
        if (mapper) {
            // 开启多边形偏移，这会微调深度值，防止共面的面互相穿插
            mapper->SetResolveCoincidentTopologyToPolygonOffset();
            // 设置偏移参数（这两个值可以微调：1.0, 1.0 是常用基准）
            mapper->SetResolveCoincidentTopologyPolygonOffsetParameters(1.0, 1.0);
        }

        // --- 2. 强化表面渲染 (防止出现点阵) ---
        actor->GetProperty()->SetRepresentationToSurface();
        actor->GetProperty()->BackfaceCullingOn(); // 剔除背面，减少重叠干扰

        // --- 3. 光照修正 (避免过白掩盖深度感) ---
        actor->GetProperty()->SetColor(1.0, 1.0, 1.0);
        actor->GetProperty()->SetAmbient(0.2);  // 降低环境光
        actor->GetProperty()->SetDiffuse(0.8);  // 保持漫反射
        actor->GetProperty()->SetSpecular(0.1); // 极小高光

        // --- 4. TIFF 纹理特殊检查 ---
        if (actor->GetTexture()) {
            actor->GetTexture()->InterpolateOn();
            // 如果 TIFF 是重复贴图（墙壁、地面），确保开启 Repeat
            actor->GetTexture()->RepeatOn();
            // 强制不透明处理，防止 Alpha 通道干扰
            actor->GetProperty()->SetOpacity(1.0);
        }

        res->actors.push_back(actor);
    }

    return res;
}

void VtkRendererImpl::AddRenderable(std::shared_ptr<IRenderable> object) {
    auto vtkObj = std::static_pointer_cast<VtkRenderable>(object);
    if (vtkObj) {
        for (auto& actor : vtkObj->actors) {
            if (actor) {
                // 确保只添加一次
                m_Renderer->AddActor(actor);
            }
        }
    }
}

void VtkRendererImpl::ResetCamera() { m_Renderer->ResetCamera(); }
void VtkRendererImpl::Refresh() { m_RenderWindow->Render(); }
