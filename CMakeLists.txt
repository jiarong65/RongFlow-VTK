cmake_minimum_required(VERSION 3.16)
project(vtkDemo1 LANGUAGES CXX)

# --- 1. 基础配置 ---
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_CXX_STANDARD 17)

# 修复 AutoUic 在自定义目录结构下找不到 .ui 的问题
set(CMAKE_AUTOUIC_SEARCH_PATHS "${CMAKE_CURRENT_SOURCE_DIR}/ui")

# --- 2. 依赖查找 ---
set(VTK_DIR "D:/env/VTK-Qt6/release/lib/cmake/vtk-9.5")
find_package(Qt6 COMPONENTS Widgets OpenGL REQUIRED)
find_package(VTK REQUIRED)

# --- 3. 包含路径 (让代码中可以用 #include "IRenderer/IRenderer.h") ---
include_directories(src)
include_directories(${CMAKE_CURRENT_BINARY_DIR})

# --- 4. 源文件列表 (严格对应你的文件树) ---
set(SOURCES
    # Core
    src/Core/main.cpp
    src/Core/mainwindow.cpp
    src/Core/mainwindow.h
    src/Core/RongineMeshEditor.cpp
    src/Core/RongineMeshEditor.h

    # Interface & Factory
    src/IRenderer/IRenderer.h
    src/IRenderer/RendererFactory.cpp
    src/IRenderer/RendererFactory.h

    # Platform Implementation
    src/Platform/Vtk/VtkRendererImpl.cpp
    src/Platform/Vtk/VtkRendererImpl.h

    # UI
    ui/mainwindow.ui
)

# --- 5. 构建可执行程序 ---
add_executable(vtkDemo1 ${SOURCES})

target_link_libraries(vtkDemo1 PRIVATE
    Qt6::Widgets
    Qt6::OpenGL
    ${VTK_LIBRARIES}
)

# 必须调用此宏以初始化 VTK 渲染后端
vtk_module_autoinit(TARGETS vtkDemo1 MODULES ${VTK_LIBRARIES})
