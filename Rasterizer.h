#pragma once
#include <iostream>
#include <vector>
#include <fstream>
#include <algorithm>
#include <limits>
#include "Math.h"

const int WIDTH = 800;
const int HEIGHT = 600;

std::vector<uint32_t> framebuffer(WIDTH * HEIGHT, 0x000000);
// 深度缓冲区，存储 1/w (距离相机越近，1/w 越大)
// 初始化为 0.0f，代表无穷远
std::vector<float> depthBuffer(WIDTH * HEIGHT, 0.0f); 

struct ScreenVertex {
    float x, y;      // 屏幕像素坐标
    float invW;      // 齐次坐标 w 的倒数 (1/w)，用于深度测试
    float z;         // NDC 空间的 z（备用，或者以后做阴影映射用）
    Vector3 color;
};

inline void drawPixel(int x, int y, uint32_t color) {
    if (x < 0 || x >= WIDTH || y < 0 || y >= HEIGHT) return;
    framebuffer[y * WIDTH + x] = color;
}

inline float edgeFunction(const ScreenVertex& a, const ScreenVertex& b, const ScreenVertex& p) {
    return (p.x - a.x) * (b.y - a.y) - (p.y - a.y) * (b.x - a.x);
}

inline void drawTriangle(ScreenVertex v0, ScreenVertex v1, ScreenVertex v2) {
    int minX = std::max(0, (int)std::min({v0.x, v1.x, v2.x}));
    int maxX = std::min(WIDTH - 1, (int)std::max({v0.x, v1.x, v2.x}));
    int minY = std::max(0, (int)std::min({v0.y, v1.y, v2.y}));
    int maxY = std::min(HEIGHT - 1, (int)std::max({v0.y, v1.y, v2.y}));

    float area = edgeFunction(v0, v1, v2);

    for (int y = minY; y <= maxY; ++y) {
        for (int x = minX; x <= maxX; ++x) {
            ScreenVertex p = { (float)x + 0.5f, (float)y + 0.5f, 0.0f, 0.0f };
            
            // 计算重心坐标 (w0, w1, w2)
            float w0 = edgeFunction(v1, v2, p) / area;
            float w1 = edgeFunction(v2, v0, p) / area;
            float w2 = edgeFunction(v0, v1, p) / area;

            if ((w0 >= 0 && w1 >= 0 && w2 >= 0) || (w0 <= 0 && w1 <= 0 && w2 <= 0)) {
                // 👇 核心：透视校正插值 1/w
                float currentInvW = w0 * v0.invW + w1 * v1.invW + w2 * v2.invW;
                
                int index = y * WIDTH + x;

                // 👇 Z-Buffer 测试：因为 1/w 越大代表离相机越近，所以比较条件是 >
                if (currentInvW > depthBuffer[index]) {
                    depthBuffer[index] = currentInvW; // 更新深度
                    // 👇 核心：颜色插值（为了简单，这里用线性插值，暂时不做透视校正）
                    Vector3 finalColor = v0.color * w0 + v1.color * w1 + v2.color * w2;
                    
                    // 把 Vector3 颜色转成 uint32_t (0xRRGGBB)
                    uint32_t r = (uint32_t)(std::clamp(finalColor.x, 0.0f, 1.0f) * 255);
                    uint32_t g = (uint32_t)(std::clamp(finalColor.y, 0.0f, 1.0f) * 255);
                    uint32_t b = (uint32_t)(std::clamp(finalColor.z, 0.0f, 1.0f) * 255);
                    uint32_t colorHex = (r << 16) | (g << 8) | b;
                    
                    drawPixel(x, y, colorHex);            // 覆盖颜色
                }
            }
        }
    }
}

// 2. 更新 projectToScreen，返回 ScreenVertex
inline ScreenVertex projectToScreen(const Vector3& p3d, const Matrix4x4& mvp, Vector3 color) {
    Vector4 clipPos = mvp * Vector4(p3d.x, p3d.y, p3d.z, 1.0f);
    float invW = 1.0f / clipPos.w;
    return { (clipPos.x * invW + 1.0f) * 0.5f * WIDTH, (1.0f - clipPos.y * invW) * 0.5f * HEIGHT, invW, clipPos.z * invW, color };
}

inline void saveImage(const std::string& filename) {
    std::ofstream file(filename);
    file << "P3\n" << WIDTH << " " << HEIGHT << "\n255\n";
    for (int y = 0; y < HEIGHT; ++y) {
        for (int x = 0; x < WIDTH; ++x) {
            uint32_t color = framebuffer[y * WIDTH + x];
            file << ((color >> 16) & 0xFF) << " " << ((color >> 8) & 0xFF) << " " << (color & 0xFF) << "\n";
        }
    }
    file.close();
}