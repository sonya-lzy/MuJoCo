#include "dashboard_render.h"
#include <cmath>
#include <cstring>
#include <cstdio>

DashboardRenderer::DashboardRenderer(int window_width, int window_height)
    : width_(window_width), height_(window_height),
    smoothed_speed_(0.0), smoothed_rpm_(0.0) {}

// 渲染仪表盘
void DashboardRenderer::render(const DashboardData& data) {
     static int frame_count = 0;
    if (++frame_count % 100 == 0) {
        printf("\n=== 车辆状态数据===\n");
        printf("速度: %.3f m/s (%.1f km/h)\n", data.speed_ms, data.speed_kmh);
        printf("位置: (%.3f, %.3f, %.3f)\n", 
               data.position_x, data.position_y, data.position_z);
        printf("加速度: X=%.3f m/s², Y=%.3f m/s², 总加速度=%.3f m/s²\n",
               data.acceleration_x, data.acceleration_y, data.acceleration_total);
        printf("模拟转速: %.0f RPM\n", data.rpm);
        printf("模拟油量: %.1f%%\n", data.fuel);
        printf("模拟温度: %.1f°C\n", data.temperature);
        printf("================================\n");
    }
    double alpha = 0.15;  // 平滑系数：0.15表示每次更新移动15%的距离
    
    // 平滑速度
    smoothed_speed_ = smoothed_speed_ + alpha * (data.speed_kmh - smoothed_speed_);
    
    // 平滑转速
    smoothed_rpm_ = smoothed_rpm_ + alpha * (data.rpm - smoothed_rpm_);

    // 保存当前状态
    glPushAttrib(GL_ALL_ATTRIB_BITS);
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    
    // 设置2D正交投影
    glOrtho(0, width_, 0, height_, -1, 1);
    
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    
    // 禁用深度测试和光照
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING);
    
    // 启用混合（透明效果）
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    
    int bottom_y = 150;
    
    // 计算中心点，但让两个表靠近
    int center_x = width_ / 2;
    
    // 速度表（中心偏左100像素）
    drawSpeedometer(center_x - 100, bottom_y, 100, smoothed_speed_,data.speed_warning);
    
    // 转速表（中心偏右100像素）
    drawTachometer(center_x + 100, bottom_y, 100, smoothed_rpm_,data.temp_warning);
    
    // 绘制数字显示（右下角）
    drawDigitalDisplay(width_ - 250, 50, data);
    
    // 去掉数字显示框，只显示简单的速度信息在顶部
    char speed_info[50];
    snprintf(speed_info, sizeof(speed_info), "Speed: %.1f km/h", data.speed_kmh);
    
    // 恢复状态
    glDisable(GL_BLEND);
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glPopAttrib();
}

// 绘制圆形仪表盘
void DashboardRenderer::drawTachometer(float cx, float cy, float radius, double rpm,bool warning) {
    // 绘制背景圆
    glColor4f(0.1f, 0.1f, 0.15f, 0.8f);
    drawCircle(cx, cy, radius, 50);
    
    if (warning) {
        // 绘制红色警示弧（8-10 km/h区域）
        float warning_start = M_PI * 0.75 - (8.0 / 10.0) * M_PI * 1.5;
        float warning_end = M_PI * 0.75 - (10.0 / 10.0) * M_PI * 1.5;
        
        glColor4f(1.0f, 0.0f, 0.0f, 0.3f);  // 半透明红色
        drawArc(cx, cy, radius * 0.9f, warning_start, warning_end, 30);
    }
    
    // 绘制刻度线
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
    for (int i = 0; i <= 5; i++) {  // 6个刻度：0, 1, 2, 3, 4, 5
        float angle = M_PI * 0.75 - (i / 5.0) * M_PI * 1.5;
        float r1 = radius * 0.85f;
        float r2 = radius * 0.95f;
        
        float x1 = cx + r1 * cos(angle);
        float y1 = cy + r1 * sin(angle);
        float x2 = cx + r2 * cos(angle);
        float y2 = cy + r2 * sin(angle);
        
        glBegin(GL_LINES);
        glVertex2f(x1, y1);
        glVertex2f(x2, y2);
        glEnd();
    }
    
    // 绘制指针
    float rpm_clamped = fmin(rpm, 1000.0);
    float angle = M_PI * 0.75 - (rpm_clamped / 1000.0) * M_PI * 1.5;
    float pointer_len = radius * 0.8f;
    
    if (warning) {
        glColor4f(1.0f, 0.0f, 0.0f, 1.0f);  // 红色警告
    } else {
        glColor4f(0.2f, 1.0f, 0.2f, 1.0f);  // 正常绿色
    }
    glLineWidth(3.0f);
    glBegin(GL_LINES);
    glVertex2f(cx, cy);
    glVertex2f(cx + pointer_len * cos(angle), 
               cy + pointer_len * sin(angle));
    glEnd();
    glLineWidth(1.0f);
    
    // 中心圆点
    glColor4f(0.3f, 0.3f, 0.3f, 1.0f);
    drawCircle(cx, cy, 8, 20);
    
    // ============ 添加数字标签 ============
    // 显示 0, 200, 400, 600, 800, 1000
    int rpms[] = {0, 200, 400, 600, 800, 1000};
    
    for (int i = 0; i < 6; i++) {
        float num_angle = M_PI * 0.75 - (i / 5.0) * M_PI * 1.5;
        float label_r = radius * 1.15f;
        
        float label_x = cx + label_r * cos(num_angle);
        float label_y = cy + label_r * sin(num_angle);
        
        // 调整数字位置
        if (rpms[i] < 1000) {
            label_x -= 12.0f;  // 三位数调整
        } else {
            label_x -= 15.0f;  // 四位数调整
        }
        label_y -= 5.0f;
        
        // 绘制数字背景
        glColor4f(0.0f, 0.0f, 0.0f, 0.7f);
        glBegin(GL_QUADS);
        if (rpms[i] < 1000) {
            glVertex2f(label_x - 15, label_y - 8);
            glVertex2f(label_x + 15, label_y - 8);
            glVertex2f(label_x + 15, label_y + 8);
            glVertex2f(label_x - 15, label_y + 8);
        } else {
            glVertex2f(label_x - 20, label_y - 8);
            glVertex2f(label_x + 20, label_y - 8);
            glVertex2f(label_x + 20, label_y + 8);
            glVertex2f(label_x - 20, label_y + 8);
        }
        glEnd();
        
        // 绘制数字
        glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
        glLineWidth(2.0f);
        drawSimpleDigit(label_x, label_y, 10.0f, rpms[i]);
    }
    
    // 添加单位标签
    glColor4f(0.8f, 0.8f, 0.8f, 1.0f);
    glLineWidth(1.5f);
    glBegin(GL_LINES);    
}

// 绘制转速表
void DashboardRenderer::drawSpeedometer(float cx, float cy, float radius, double speed,bool warning) {
    // 绘制背景圆
    glColor4f(0.1f, 0.1f, 0.1f, 0.8f);
    drawCircle(cx, cy, radius, 50);
    
    if (warning) {
        // 绘制红色警示弧（8-10 km/h区域）
        float warning_start = M_PI * 0.75 - (8.0 / 10.0) * M_PI * 1.5;
        float warning_end = M_PI * 0.75 - (10.0 / 10.0) * M_PI * 1.5;
        
        glColor4f(1.0f, 0.0f, 0.0f, 0.3f);  // 半透明红色
        drawArc(cx, cy, radius * 0.9f, warning_start, warning_end, 30);
    }
    
    // 绘制刻度线
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
    for (int i = 0; i <= 10; i += 2) {  // 0, 2, 4, 6, 8, 10
        float angle = M_PI * 0.75 - (i / 10.0) * M_PI * 1.5;
        float r1 = radius * 0.85f;
        float r2 = radius * 0.95f;
        
        float x1 = cx + r1 * cos(angle);
        float y1 = cy + r1 * sin(angle);
        float x2 = cx + r2 * cos(angle);
        float y2 = cy + r2 * sin(angle);
        
        glBegin(GL_LINES);
        glVertex2f(x1, y1);
        glVertex2f(x2, y2);
        glEnd();
    }
    
    // 绘制指针
    float speed_clamped = fmin(speed, 10.0);
    float angle = M_PI * 0.75 - (speed_clamped / 10.0) * M_PI * 1.5;
    float pointer_len = radius * 0.8f;
    
    if (warning) {
        glColor4f(1.0f, 0.0f, 0.0f, 1.0f);  // 红色警告
    } else {
        glColor4f(0.2f, 1.0f, 0.2f, 1.0f);  // 正常绿色
    }
    
    glLineWidth(3.0f);
    glBegin(GL_LINES);
    glVertex2f(cx, cy);
    glVertex2f(cx + pointer_len * cos(angle), 
               cy + pointer_len * sin(angle));
    glEnd();
    glLineWidth(1.0f);
    
    // 中心圆点
    glColor4f(0.3f, 0.3f, 0.3f, 1.0f);
    drawCircle(cx, cy, 8, 20);
    
    // ============ 添加数字标签 ============
    // 显示 0, 2, 4, 6, 8, 10
    int numbers[] = {0, 2, 4, 6, 8, 10};
    
    for (int i = 0; i < 6; i++) {
        float num_angle = M_PI * 0.75 - (numbers[i] / 10.0) * M_PI * 1.5;
        float label_r = radius * 1.15f;  // 数字在刻度线外侧
        
        float label_x = cx + label_r * cos(num_angle);
        float label_y = cy + label_r * sin(num_angle);
        
        // 调整数字位置，使其更居中
        label_x -= 8.0f;  // 根据数字宽度微调
        label_y -= 5.0f;
        
        // 绘制数字背景（提高可读性）
        glColor4f(0.0f, 0.0f, 0.0f, 0.7f);
        glBegin(GL_QUADS);
        glVertex2f(label_x - 10, label_y - 8);
        glVertex2f(label_x + 10, label_y - 8);
        glVertex2f(label_x + 10, label_y + 8);
        glVertex2f(label_x - 10, label_y + 8);
        glEnd();
        
        // 绘制数字
        glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
        glLineWidth(2.0f);
        
        // 绘制数字（用简单的线段表示）
        drawSimpleDigit(label_x, label_y, 10.0f, numbers[i]);
    }
    
    // 添加单位标签
    glColor4f(0.8f, 0.8f, 0.8f, 1.0f);
    glLineWidth(1.5f);
    glBegin(GL_LINES);
}

// 简单绘制数字（支持0-1000）
void DashboardRenderer::drawSimpleDigit(float x, float y, float size, int number) {
    // 将数字转换为字符串
    char buffer[10];
    snprintf(buffer, sizeof(buffer), "%d", number);
    
    glLineWidth(1.5f);
    
    // 遍历每个字符
    for (int i = 0; buffer[i] != '\0'; i++) {
        char c = buffer[i];
        float char_x = x + i * (size * 0.6f);  // 字符间距
        
        // 绘制数字（用简单的线段表示）
        switch (c) {
            case '0':
                // 画一个方框
                glBegin(GL_LINE_LOOP);
                glVertex2f(char_x, y - size/3);
                glVertex2f(char_x + size*0.5f, y - size/3);
                glVertex2f(char_x + size*0.5f, y + size/3);
                glVertex2f(char_x, y + size/3);
                glEnd();
                break;
            case '1':
                // 画一条竖线
                glBegin(GL_LINES);
                glVertex2f(char_x + size*0.25f, y - size/3);
                glVertex2f(char_x + size*0.25f, y + size/3);
                glEnd();
                break;
            case '2':
                // 画一个Z形
                glBegin(GL_LINE_STRIP);
                glVertex2f(char_x, y + size/3);
                glVertex2f(char_x + size*0.5f, y + size/3);
                glVertex2f(char_x, y - size/3);
                glVertex2f(char_x + size*0.5f, y - size/3);
                glEnd();
                break;
            case '3':
                // 画一个3形
                glBegin(GL_LINE_STRIP);
                glVertex2f(char_x, y + size/3);
                glVertex2f(char_x + size*0.5f, y + size/3);
                glVertex2f(char_x, y);
                glVertex2f(char_x + size*0.5f, y);
                glVertex2f(char_x, y - size/3);
                glVertex2f(char_x + size*0.5f, y - size/3);
                glEnd();
                break;
            case '4':
                // 画一个4形
                glBegin(GL_LINE_STRIP);
                glVertex2f(char_x, y + size/3);
                glVertex2f(char_x, y);
                glVertex2f(char_x + size*0.5f, y);
                glVertex2f(char_x + size*0.5f, y + size/3);
                glVertex2f(char_x + size*0.5f, y - size/3);
                glEnd();
                break;
            case '5':
                // 画一个5形
                glBegin(GL_LINE_STRIP);
                glVertex2f(char_x + size*0.5f, y + size/3);
                glVertex2f(char_x, y + size/3);
                glVertex2f(char_x, y);
                glVertex2f(char_x + size*0.5f, y);
                glVertex2f(char_x + size*0.5f, y - size/3);
                glVertex2f(char_x, y - size/3);
                glEnd();
                break;
            case '6':
                // 画一个6形
                glBegin(GL_LINE_STRIP);
                glVertex2f(char_x + size*0.5f, y + size/3);
                glVertex2f(char_x, y + size/3);
                glVertex2f(char_x, y - size/3);
                glVertex2f(char_x + size*0.5f, y - size/3);
                glVertex2f(char_x + size*0.5f, y);
                glVertex2f(char_x, y);
                glEnd();
                break;
            case '7':
                // 画一个7形
                glBegin(GL_LINE_STRIP);
                glVertex2f(char_x, y + size/3);
                glVertex2f(char_x + size*0.5f, y + size/3);
                glVertex2f(char_x, y - size/3);
                glEnd();
                break;
            case '8':
                // 画一个8形
                glBegin(GL_LINE_LOOP);
                glVertex2f(char_x, y - size/3);
                glVertex2f(char_x + size*0.5f, y - size/3);
                glVertex2f(char_x + size*0.5f, y + size/3);
                glVertex2f(char_x, y + size/3);
                glEnd();
                // 中间横线
                glBegin(GL_LINES);
                glVertex2f(char_x, y);
                glVertex2f(char_x + size*0.5f, y);
                glEnd();
                break;
            case '9':
                // 画一个9形
                glBegin(GL_LINE_STRIP);
                glVertex2f(char_x, y - size/3);
                glVertex2f(char_x + size*0.5f, y - size/3);
                glVertex2f(char_x + size*0.5f, y + size/3);
                glVertex2f(char_x, y + size/3);
                glVertex2f(char_x, y);
                glVertex2f(char_x + size*0.5f, y);
                glEnd();
                break;
        }
    }
    
    glLineWidth(1.0f);
}

// 绘制数字显示
void DashboardRenderer::drawDigitalDisplay(float x, float y, const DashboardData& data) {
    // 固定大小：宽220，高150
    float width = 220.0f;
    float height = 150.0f;
    
    // 绘制黑色半透明背景
    glColor4f(0.0f, 0.0f, 0.0f, 0.7f);
    glBegin(GL_QUADS);
    glVertex2f(x, y);
    glVertex2f(x + width, y);
    glVertex2f(x + width, y + height);
    glVertex2f(x, y + height);
    glEnd();
    
    // 绘制白色边框
    glColor4f(0.8f, 0.8f, 0.8f, 1.0f);
    glLineWidth(2.0f);
    glBegin(GL_LINE_LOOP);
    glVertex2f(x, y);
    glVertex2f(x + width, y);
    glVertex2f(x + width, y + height);
    glVertex2f(x, y + height);
    glEnd();
    glLineWidth(1.0f);
}

// 辅助函数：绘制圆
void DashboardRenderer::drawCircle(float cx, float cy, float r, int segments) {
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(cx, cy);
    for (int i = 0; i <= segments; i++) {
        float angle = 2.0f * M_PI * i / segments;
        glVertex2f(cx + r * cos(angle), cy + r * sin(angle));
    }
    glEnd();
}

// 辅助函数：绘制圆弧
void DashboardRenderer::drawArc(float cx, float cy, float r, float start_angle, 
                               float end_angle, int segments) {
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(cx, cy);
    for (int i = 0; i <= segments; i++) {
        float t = (float)i / segments;
        float angle = start_angle + t * (end_angle - start_angle);
        glVertex2f(cx + r * cos(angle), cy + r * sin(angle));
    }
    glEnd();
}

// 简单绘制文本（用线段模拟）
void DashboardRenderer::drawSimpleText(float x, float y, const char* text) {
    // 为了简化，我们用下划线表示文字位置
    glLineWidth(1.0f);
    glBegin(GL_LINES);
    for (int i = 0; i < strlen(text); i++) {
        // 每个字符画一条短线
        glVertex2f(x + i * 8, y);
        glVertex2f(x + i * 8 + 6, y);
    }
    glEnd();
    
    // 为了区分，在文字下方画一条细线
    glBegin(GL_LINES);
    glVertex2f(x, y - 2);
    glVertex2f(x + strlen(text) * 8, y - 2);
    glEnd();
}

