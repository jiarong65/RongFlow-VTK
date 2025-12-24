cmake_minimum_required(VERSION 3.10)

project(vtkDemo1 LANGUAGES CXX)

# 指向你的 VTK 安装目录
set(VTK_DIR "D:/env/VTK_Install/lib/cmake/vtk-9.5")

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(MSVC)
    add_compile_options(/utf-8)
endif()

# 1. 查找 Qt5
find_package(Qt5 COMPONENTS Widgets OpenGL REQUIRED)

# 2. 查找 VTK：补充了缺失的模块
find_package(VTK REQUIRED COMPONENTS
    CommonCore
    CommonColor
    GUISupportQt
    FiltersModeling
    RenderingCore
    RenderingOpenGL2
    RenderingFreeType   # <--- 修复 LNK2019 的关键：添加字体渲染模块
    RenderingUI         # <--- 建议添加：处理窗口系统集成
    InteractionStyle
    InteractionWidgets  # <--- 建议添加：提供交互小部件支持
    IOGeometry
    FiltersSources
)

# 3. 添加源文件
add_executable(vtkDemo1
    main.cpp
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui
)

# 4. 链接库
target_link_libraries(vtkDemo1 PRIVATE
    Qt5::Widgets
    Qt5::OpenGL
    ${VTK_LIBRARIES}
)

# 5. 自动初始化 (VTK 9.x 的核心命令)
# 这个宏会自动根据你链接的模块生成初始化代码，解决渲染器后端加载问题
vtk_module_autoinit(
    TARGETS vtkDemo1
    MODULES ${VTK_LIBRARIES}
)
