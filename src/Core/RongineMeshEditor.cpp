#include "RongineMeshEditor.h"

RongineMeshEditor::RongineMeshEditor(std::shared_ptr<IRenderer> renderer)
    : m_Renderer(renderer) {
    m_Renderer->SetBackground(0.15, 0.15, 0.15);
    m_Renderer->ShowAxes(true);
}

void RongineMeshEditor::OpenModel(const std::string& path) {
    m_BaseMesh = m_Renderer->LoadModel(path);
    m_Renderer->AddRenderable(m_BaseMesh);
    m_Renderer->ResetCamera();
    m_Renderer->Refresh();
}
