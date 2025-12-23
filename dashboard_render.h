#ifndef MJPC_DASHBOARD_RENDER_H
#define MJPC_DASHBOARD_RENDER_H

#include "dashboard_data.h"
#include <GLFW/glfw3.h>
#include <cmath>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

class DashboardRenderer {
public:
    DashboardRenderer(int window_width, int window_height);
    ~DashboardRenderer() = default;
    
    // 渲染仪表盘
    void render(const DashboardData& data);
    
private:
    int width_, height_;
    
    double smoothed_speed_;  // 平滑后的速度
    double smoothed_rpm_;    // 平滑后的转速
    
    // 绘制圆形仪表盘
    void drawSpeedometer(float cx, float cy, float radius, double speed,bool warning = false);
    
    // 绘制转速表
    void drawTachometer(float cx, float cy, float radius, double rpm,bool warning = false);
    
     void drawSimpleDigit(float x, float y, float size, int number);
    
    // 绘制数字显示
    void drawDigitalDisplay(float x, float y, const DashboardData& data);
    
    // 辅助函数：绘制圆
    void drawCircle(float cx, float cy, float r, int segments);
    
    // 辅助函数：绘制圆弧
    void drawArc(float cx, float cy, float r, float start_angle, 
                 float end_angle, int segments);
    
    // 简化的文字绘制
    void drawText(float x, float y, const char* text);
     // 新增辅助函数
    void drawSimpleNumber(float x, float y, float size, int number);
    void drawSimpleText(float x, float y, const char* text);
};

#endif  // MJPC_DASHBOARD_RENDER_H

