#ifndef RONGINEMESHEDITOR_H
#define RONGINEMESHEDITOR_H

#include <memory>
#include <string>
#include "IRenderer/IRenderer.h"

class RongineMeshEditor {
public:
    explicit RongineMeshEditor(std::shared_ptr<IRenderer> renderer);
    void OpenModel(const std::string& path);

private:
    std::shared_ptr<IRenderer> m_Renderer;
    std::shared_ptr<IRenderable> m_BaseMesh;
};
#endif
