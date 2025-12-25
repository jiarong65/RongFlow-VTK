#include "RendererFactory.h"
#include "Platform/Vtk/VtkRendererImpl.h"

std::unique_ptr<IRenderer> RendererFactory::Create(RendererAPI api) {
    if (api == RendererAPI::VTK) {
        return std::make_unique<VtkRendererImpl>();
    }
    return nullptr; // Rongine 实现留空
}
