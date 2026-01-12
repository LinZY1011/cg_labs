# 计算机图形学实验说明

本仓库包含三个实验，使用 CMake 构建。

## 实验一：模型浏览器（OpenGL）
- 目标：加载并渲染 >500 面的三维模型，支持平移/旋转/缩放与自然交互。
- 实现要点：
  - Assimp 模型加载；Phong + rim light；动态光源；条纹纹理方便观察旋转。
  - 轨迹球交互：旋转/平移/缩放，重置姿态。
- 运行：编译 `cmake --build build -j8`，执行 `./build/lab1_model_viewer`。
- 操作：左键拖动旋转，中键拖动平移，滚轮缩放，R 重置。

## 实验二：四元数平滑动画
- 目标：用四元数实现从起始到终止位姿的平滑平移与旋转。
- 实现要点：
  - 自定义 `Quaternion`（含 slerp）；`Animation` 关键帧插值：位置 lerp + 旋转 slerp。
  - 显示模式：动画/起始/终止/三者叠加（起终姿态线框 + 动画实体）。
  - 支持变速与时间微调。
- 运行：编译 `cmake --build build -j8`，执行 `./build/lab2_quat_animation`。
- 操作：SPACE 播放/暂停，R 重置，1/2/3/4 切换模式，Q/E 减/加速，方向键左右微调时间。

## 实验三：CPU Ray Tracing（GLUT，仅用 glDrawPixels 显示）
- 目标：在房间角落渲染两球（红/蓝）、白墙、棕色地面；不用 OpenGL 管线，只用 CPU 光线追踪，OpenGL 仅负责显示像素。
- 光线追踪逻辑：
  - 场景：球体 + 平面（墙/地），在 `buildScene()` 构建。
  - 着色：环境光 + 漫反射（Lambert）+ Blinn 高光；影子通过阴影光线判断遮挡。
  - 相机：针孔模型，每像素一条主光线；行翻转以适配 OpenGL 左下角原点；用 `glDrawPixels` 显示 CPU 生成的 RGB 缓冲。
- 运行：编译 `cmake --build build -j8`，执行 `./build/lab3_raytracer_glut`。
- 摄像机：W/S 前后，A/D 平移，Space 上，C 下；方向键转向（偏航/俯仰）。
- 光源：J/L 左右，I/K 前后，U/O 上下。
- 退出：ESC。

## 工程结构
- 公共组件：着色器/纹理/模型加载/输入/轨迹球/四元数/动画位于 `common/`。
- 资源：`assets/`。
- 各实验主程序：
  - [lab1_model_viewer/main.cpp](lab1_model_viewer/main.cpp)
  - [lab2_quat_animation/main.cpp](lab2_quat_animation/main.cpp)
  - [lab3_raytracer_glut/main.cpp](lab3_raytracer_glut/main.cpp)

## 构建
```bash
mkdir -p build
cd build
cmake ..
cmake --build . -j8
```

## 依赖
- CMake >= 3.10
- OpenGL 3.3、GLFW、GLAD、Assimp、GLM、stb（均在 `third_party/`），GLUT 用于实验三窗口管理/显示。
