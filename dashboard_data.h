#ifndef MJPC_DASHBOARD_DATA_H
#define MJPC_DASHBOARD_DATA_H

#include <mujoco/mujoco.h>
#include <cmath>

// 仪表盘数据结构
struct DashboardData {
    double speed_ms;      // 速度 (m/s)
    double speed_kmh;    // 速度 (km/h)
    double rpm;          // 转速 (转/分钟)
    double fuel;         // 油量 (%)
    double temperature;  // 温度 (°C)
    double position_x;   // X位置
    double position_y;   // Y位置
    double position_z;   // Z位置
    double acceleration_x; // X方向加速度 (m/s²)
    double acceleration_y; // Y方向加速度 (m/s²)
    double acceleration_total; // 总加速度 (m/s²)
    bool speed_warning;    // 速度过快警告
    bool temp_warning;     // 温度过高警告
    // 默认构造函数
    DashboardData() : 
        speed_ms(0.0), speed_kmh(0.0), rpm(0.0), 
        fuel(100.0), temperature(60.0),
        position_x(0.0), position_y(0.0), position_z(0.0),
        acceleration_x(0.0), acceleration_y(0.0), acceleration_total(0.0),
        speed_warning(false), temp_warning(false) {}
};

// 全局仪表盘数据实例（将在app.cc中定义）
extern DashboardData g_dashboard_data;

#endif  // MJPC_DASHBOARD_DATA_H

