#include <iostream>
#include <vector>
#include <string>
#include <cmath>
#include <algorithm>
#include "Math.h"
#include "Rasterizer.h"

// 计算面法线（对于立方体，直接取顶点法线的平均或者手动指定，这里为了简单，按面计算）
Vector3 calculateNormal(Vector3 p0, Vector3 p1, Vector3 p2) {
    Vector3 edge1 = p1 - p0;
    Vector3 edge2 = p2 - p0;
    return edge1.cross(edge2).normalize();
}

int main() {
    std::cout << "Rendering a Rotating 3D Cube...\n";

    // 1. 定义立方体的 8 个顶点
    std::vector<Vector3> vertices = {
        {-1, -1, -1}, { 1, -1, -1}, { 1,  1, -1}, {-1,  1, -1}, // 后面 4 个点
        {-1, -1,  1}, { 1, -1,  1}, { 1,  1,  1}, {-1,  1,  1}  // 前面 4 个点
    };

    // 2. 定义 12 个三角形（由 8 个顶点的索引组成）
    // 比如 0, 1, 2 代表用第 0、1、2 个顶点画一个三角形
    std::vector<int> indices = {
        0, 1, 2,  0, 2, 3, // 背面
        4, 6, 5,  4, 7, 6, // 正面
        0, 4, 5,  0, 5, 1, // 底面
        3, 2, 6,  3, 6, 7, // 顶面
        0, 3, 7,  0, 7, 4, // 左面
        1, 5, 6,  1, 6, 2  // 右面
    };

    Matrix4x4 proj = Matrix4x4::Perspective(90.0f, (float)WIDTH / HEIGHT, 0.1f, 100.0f);
    Matrix4x4 view = Matrix4x4::LookAt(0, 0, 0);
    Vector3 lightDir = Vector3(-1.0f, -1.0f, 1.0f).normalize();

    int totalFrames = 36;
    for (int frame = 0; frame < totalFrames; ++frame) {
        std::fill(framebuffer.begin(), framebuffer.end(), 0x000000);
        std::fill(depthBuffer.begin(), depthBuffer.end(), 0.0f);

        float angle = frame * 10.0f;
        // 这次不仅绕 Z 轴转，我们让它绕 Y 轴和 X 轴一起转，看起来更 3D！
        // 绕 Y 轴和 X 轴同时旋转（注意：先绕Y转，再绕X转，再平移）
        Matrix4x4 model = Matrix4x4::Translate(0, 0, -5) * Matrix4x4::RotateX(angle) * Matrix4x4::RotateY(angle * 0.7f);
        Matrix4x4 mvp = proj * view * model;

        // 3. 遍历索引数组，每次取 3 个索引画一个三角形
        for (size_t i = 0; i < indices.size(); i += 3) {
            Vector3 p0 = vertices[indices[i]];
            Vector3 p1 = vertices[indices[i + 1]];
            Vector3 p2 = vertices[indices[i + 2]];

            // 简单光照：利用模型的旋转算出每个面的法线
            // 注意：这里为了简单，直接在世界空间算
            Vector4 wp0 = model * Vector4(p0.x, p0.y, p0.z, 1.0f);
            Vector4 wp1 = model * Vector4(p1.x, p1.y, p1.z, 1.0f);
            Vector4 wp2 = model * Vector4(p2.x, p2.y, p2.z, 1.0f);
            Vector3 n = calculateNormal({wp0.x, wp0.y, wp0.z}, {wp1.x, wp1.y, wp1.z}, {wp2.x, wp2.y, wp2.z});
            
            // 去掉 abs，让背面真的暗下来
            float intensity = std::max(n.dot(lightDir), 0.2f);
            
            // 给不同的面不同的颜色，方便你观察
            Vector3 baseColor(0.2f, 0.6f, 1.0f); // 亮蓝色
            Vector3 finalColor = baseColor * intensity;

            ScreenVertex s0 = projectToScreen(p0, mvp, finalColor);
            ScreenVertex s1 = projectToScreen(p1, mvp, finalColor);
            ScreenVertex s2 = projectToScreen(p2, mvp, finalColor);

            drawTriangle(s0, s1, s2);
        }

        std::string filename = "cube_frame_" + std::to_string(frame) + ".ppm";
        saveImage(filename);
        if (frame % 10 == 0) std::cout << "Rendered frame " << frame << "\n";
    }

    std::cout << "Cube Animation complete!\n";
    return 0;
}