#include "VtkRendererImpl.h"
#include <QVTKOpenGLNativeWidget.h>
#include <vtkOBJReader.h>
#include <vtkPolyDataMapper.h>
#include <vtkActor.h>
#include <vtkAxesActor.h>
#include <vtkProperty.h>

// 内部物体包装类实现
class VtkRenderable : public IRenderable {
public:
    vtkSmartPointer<vtkActor> actor;
    void SetVisible(bool v) override { if(actor) actor->SetVisibility(v); }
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
    vtkNew<vtkOBJReader> reader;
    reader->SetFileName(path.c_str());
    reader->Update();

    auto res = std::make_shared<VtkRenderable>();
    vtkNew<vtkPolyDataMapper> mapper;
    mapper->SetInputConnection(reader->GetOutputPort());
    res->actor = vtkSmartPointer<vtkActor>::New();
    res->actor->SetMapper(mapper);
    return res;
}

void VtkRendererImpl::AddRenderable(std::shared_ptr<IRenderable> object) {
    auto vtkObj = std::static_pointer_cast<VtkRenderable>(object);
    if(vtkObj) m_Renderer->AddActor(vtkObj->actor);
}

void VtkRendererImpl::ResetCamera() { m_Renderer->ResetCamera(); }
void VtkRendererImpl::Refresh() { m_RenderWindow->Render(); }
