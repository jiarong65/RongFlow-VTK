#ifndef VTKRENDERERIMPL_H
#define VTKRENDERERIMPL_H

#include "IRenderer/IRenderer.h"
#include <vtkSmartPointer.h>
#include <vtkRenderer.h>
#include <vtkGenericOpenGLRenderWindow.h>
#include <vtkOrientationMarkerWidget.h>

class VtkRendererImpl : public IRenderer {
public:
    VtkRendererImpl();
    ~VtkRendererImpl() override;

    void Init(void* windowHandle) override;
    void SetBackground(double r, double g, double b) override;
    void ShowAxes(bool visible) override;
    void ResetCamera() override;
    void Refresh() override;
    std::shared_ptr<IRenderable> LoadModel(const std::string& path) override;
    void AddRenderable(std::shared_ptr<IRenderable> object) override;

private:
    vtkSmartPointer<vtkRenderer> m_Renderer;
    vtkSmartPointer<vtkGenericOpenGLRenderWindow> m_RenderWindow;
    vtkSmartPointer<vtkOrientationMarkerWidget> m_AxesWidget;
};
#endif
