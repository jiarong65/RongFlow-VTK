#ifndef RENDERERFACTORY_H
#define RENDERERFACTORY_H

#include "IRenderer.h"
#include <memory>

class RendererFactory {
public:
    static std::unique_ptr<IRenderer> Create(RendererAPI api);
};
#endif
