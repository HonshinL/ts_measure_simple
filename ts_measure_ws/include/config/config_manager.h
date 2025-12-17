#ifndef __TS_GRAB_INFER_CONFIG_MANAGER_H__
#define __TS_GRAB_INFER_CONFIG_MANAGER_H__

#include <iostream>
#include <fstream>
#include <yaml-cpp/yaml.h>
#include <string>
#include <vector>
#include <locale>
#include <codecvt>
#include "cmn/utils.h"

// simple 预处理配置
struct SystemConfig {
    int32_t log_level {3};
};
void operator>>(const YAML::Node& node, SystemConfig& config);

enum class Preprocessing_types {
    Simple,
    Parted,
    Dual,
};


// simple 预处理配置
struct PreprocessingSimpleConfig {
    int32_t downsample_step;
};

// 从YAML节点加载PreprocessingSimpleConfig
void operator>>(const YAML::Node& node, PreprocessingSimpleConfig& config);


// measurement
struct MeasurementConfig {
    bool    enabled  {false};
    bool    reported {false};
    float   local_oscillator_center_freq {40000000.0}; // 本振频率
    float   measure_bandwidth {10500.0};   // 检测带宽
};
void operator>>(const YAML::Node& node, MeasurementConfig& config);


// parted 预处理配置
struct PreprocessingPartedConfig {
    int32_t downsample_step_0 {1};
    int32_t start_channel_0 {0};
    int32_t channel_count_0 {3};
    int32_t downsample_step_1 {1};
    int32_t start_channel_1 {0};
    int32_t channel_count_1 {3};
    MeasurementConfig measurement_config;
};

// 从YAML节点加载PreprocessingPartedConfig
void operator>>(const YAML::Node& node, PreprocessingPartedConfig& config);

// dual 预处理配置
struct PreprocessingDualConfig {
    int32_t channel_count;
    int32_t downsample_step;
    int32_t report_data_downsample_step;
};

// 从YAML节点加载PreprocessingDualConfig
void operator>>(const YAML::Node& node, PreprocessingDualConfig& config);

// 触发配置
struct TriggerConfig {
    bool           enabled {false};
    int32_t        start_type {0};
    int32_t        stop_type {0};
};
void operator>>(const YAML::Node& node, TriggerConfig& config);

// 采集配置
struct AcquireConfig {
    std::wstring        device_description;
    int32_t             channel_count {4};
    int32_t             effective_channel_count {-1}; // 来自采集卡初始化完成后
    double              config_clock_rate {1000000.0f};
    double              effective_clock_rate {10000.0f}; // 来自采集卡初始化完成后
    int32_t             section_length {100};
    int32_t             max_frames_num {6000}; // 每次采集的最大帧数， >0时候生效，<=0表示一直采集，不设定最大帧数，知道触发停止采集
    int32_t             acquire_times {0}; // 采集次数，<=0表示持续采集，>0表示采集次数
    int32_t             section_count {0};
    std::array<int32_t, 4>  channels_value_range {13,13,13,13};
    Preprocessing_types preoprocessing_type {Preprocessing_types::Simple};

    TriggerConfig       trigger_config;
};

// 从YAML节点加载AcquireConfig
void operator>>(const YAML::Node& node, AcquireConfig& config);

// persistence配置
struct PersistenceConfig {
    bool        enabled {false};
    bool        using_cache {true};
    int32_t     channel_file_max_size {10240}; // Mbytes, 每个file的最大大小，默认10G
    std::string data_cache_root; // 缓存采集文件的目录，该目录为内存目录，保证速度
    std::string data_root; // 采集文件落盘目录,此目录在硬盘上
};

// 从YAML节点加载AcquireConfig
void operator>>(const YAML::Node& node, PersistenceConfig& config);

// 上位机LWRmonitor配置
struct LWRmonitorConfig {
    std::string         ip;
    int                 port;
};

// 从YAML节点加载LWRmonitorConfig
void operator>>(const YAML::Node& node, LWRmonitorConfig& config);

class CConfigManager {
private:
    // 私有构造函数，防止外部实例化
    CConfigManager() {
        std::cout << "Singleton 实例创建" << std::endl;
    }

    // 禁用拷贝构造和赋值运算
    CConfigManager(const CConfigManager&) = delete;
    CConfigManager& operator=(const CConfigManager&) = delete;

    // 静态实例，程序启动时初始化
    static CConfigManager instance;

public:
    // 提供全局访问点
    static CConfigManager& getInstance() {
        return instance;
    }

    bool parseConfig(std::string& config_file_name);

public:
    // 系统配置
    SystemConfig        system_config;

    // 采集配置
    AcquireConfig       acquire_config;

    // 预处理
    PreprocessingSimpleConfig preprocessing_simple_config;
    PreprocessingDualConfig preprocessing_dual_config;
    PreprocessingPartedConfig preprocessing_parted_config;
    
    // 持久化
    PersistenceConfig   persistence_config;

    // 上位机
    LWRmonitorConfig    LWRmonitor_config;

    // 推理
    bool                inference_enabled {true};
    std::string         model_path; // 模型文件落盘目录,此目录在硬盘上
    int                 model_input_num_chennels;
    int                 model_input_length;

    int                 ringbuffer_capacity {100};
    bool                measure_enabled {false};

    bool                report_measure_enabled {false};

};



// 类外初始化静态成员
// CConfigManager CConfigManager::instance;


#endif //__TS_GRAB_INFER_CONFIG_MANAGER_H__