#ifndef IRENDERER_H
#define IRENDERER_H

#include <string>
#include <memory>

class IRenderable {
public:
    virtual ~IRenderable() = default;
    virtual void SetVisible(bool visible) = 0;
};

enum class RendererAPI { VTK, RONGINE };

class IRenderer {
public:
    virtual ~IRenderer() = default;
    virtual void Init(void* windowHandle) = 0;
    virtual void SetBackground(double r, double g, double b) = 0;
    virtual void ShowAxes(bool visible) = 0;
    virtual void ResetCamera() = 0;
    virtual void Refresh() = 0;
    virtual std::shared_ptr<IRenderable> LoadModel(const std::string& path) = 0;
    virtual void AddRenderable(std::shared_ptr<IRenderable> object) = 0;
};
#endif
