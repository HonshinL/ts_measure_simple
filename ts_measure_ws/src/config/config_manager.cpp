#include <iostream>
#include <fstream>
#include <yaml-cpp/yaml.h>
#include <string>
#include <vector>
#include <locale>
#include <codecvt>
#include "cmn/utils.h"
#include "config_manager.h"

// 从YAML节点加载SystemConfig
void operator>>(const YAML::Node& node, SystemConfig& config) {
    config.log_level = node["log_level"].as<int>();
}

// 从YAML节点加载PreprocessingSimpleConfig
void operator>>(const YAML::Node& node, PreprocessingSimpleConfig& config) {
    config.downsample_step = node["downsample_step"].as<int>();
}

void operator>>(const YAML::Node& node, MeasurementConfig& config) {
    config.enabled = node["enabled"].as<bool>();
    config.reported = node["reported"].as<bool>();
    config.local_oscillator_center_freq = node["local_oscillator_center_freq"].as<float>();
    config.measure_bandwidth = node["measure_bandwidth"].as<float>();
}

// 从YAML节点加载PreprocessingPartedConfig
void operator>>(const YAML::Node& node, PreprocessingPartedConfig& config) {
    config.downsample_step_0 = node["downsample_step_0"].as<int>();
    config.start_channel_0 = node["start_channel_0"].as<int>();
    config.channel_count_0 = node["channel_count_0"].as<int>();
    config.downsample_step_1 = node["downsample_step_1"].as<int>();
    config.start_channel_1 = node["start_channel_1"].as<int>();
    config.channel_count_1 = node["channel_count_1"].as<int>();

    node["measurement"] >> config.measurement_config;
}

// 从YAML节点加载PreprocessingDualConfig
void operator>>(const YAML::Node& node, PreprocessingDualConfig& config) {
    config.downsample_step = node["downsample_step"].as<int>();
    config.channel_count = node["channel_count"].as<int>();
    config.report_data_downsample_step = node["report_data_downsample_step"].as<int>();
    if (config.report_data_downsample_step < 0) {
        std::cout << "Error: config.report_data_downsample_step = "
                  << config.report_data_downsample_step 
                  << " < 0" << std::endl;
        exit(0);
    }
}

void operator>>(const YAML::Node& node, TriggerConfig& config) {
    config.enabled = node["enabled"].as<bool>();
    config.start_type = node["start_type"].as<int>();
    config.stop_type = node["stop_type"].as<int>();
}

// 从YAML节点加载AcquireConfig
void operator>>(const YAML::Node& node, AcquireConfig& config) {
    std::string narrow = node["device_description"].as<std::string>();
    std::wstring_convert<std::codecvt_utf8<wchar_t>> converter;
    config.device_description = converter.from_bytes(narrow);

    config.channel_count = node["channel_count"].as<int>();
    config.config_clock_rate = node["config_clock_rate"].as<double>();
    config.section_length = node["section_length"].as<int>();
    config.section_count = node["section_count"].as<int>();
    config.max_frames_num = node["max_frames_num"].as<int>();
    config.acquire_times = node["acquire_times"].as<int>();

    if (node["channels_value_range"]) {
        int i = 0;
        for (const auto& value_range : node["channels_value_range"]) {
            config.channels_value_range[i] = value_range.as<int>();
            i++;
            if (i >= config.channels_value_range.size()) break;
        }
    }

    std::string preprocesing_type_string = \
                        node["preprocessing_type"].as<std::string>();
    if(preprocesing_type_string == "Simple") {
        config.preoprocessing_type = Preprocessing_types::Simple;
    }
    else if(preprocesing_type_string == "Parted") {
        config.preoprocessing_type = Preprocessing_types::Parted;
    }
    else if(preprocesing_type_string == "Dual") {
        config.preoprocessing_type = Preprocessing_types::Dual;
    }

    node["trigger"] >> config.trigger_config;
}

void operator>>(const YAML::Node& node, PersistenceConfig& config) {
    // 落地配置
    config.enabled = node["enabled"].as<bool>();
    config.using_cache = node["using_cache"].as<bool>();
    config.channel_file_max_size = node["channel_file_max_size"].as<int>();
    config.data_cache_root = node["data_cache_root"].as<std::string>();
    config.data_root = node["data_root"].as<std::string>();
}

// 从YAML节点加载LWRmonitorConfig
void operator>>(const YAML::Node& node, LWRmonitorConfig& config) {
    // 落地配置
    config.ip = node["ip"].as<std::string>();
    config.port = node["port"].as<int>();
}

bool CConfigManager::parseConfig(std::string& config_file_name) {
    
    std::string config_path = getExecutableDirectory() + "/" + config_file_name;
    try {
        YAML::Node configNode = YAML::LoadFile(config_path);

        // 系统配置
        configNode["system"] >> system_config;

        // 采集配置
        configNode["acquire"] >> acquire_config;
        configNode["preprocessing_simple"] >> preprocessing_simple_config;
        configNode["preprocessing_dual"] >> preprocessing_dual_config;
        configNode["preprocessing_parted"] >> preprocessing_parted_config;
        configNode["persistence"] >> persistence_config;

        // 上位机配置
        configNode["LWRmonitor"] >> LWRmonitor_config;
        
        // 解析基本应用信息
        if (configNode) {
            // 推理配置
            inference_enabled = configNode["inference_enabled"].as<bool>();
            model_input_num_chennels = configNode["model_input_num_chennels"].as<int>();
            model_input_length = configNode["model_input_length"].as<int>();
            model_path = configNode["model_path"].as<std::string>();


            ringbuffer_capacity = configNode["ringbuffer_capacity"].as<int>();
            
            if (configNode["demo"]) {
                bool demo_enabled = configNode["demo"]["demo_enabled"].as<bool>();
                if(demo_enabled) {
                    inference_enabled = configNode["demo"]["inference_enabled"].as<bool>();
                    acquire_config.config_clock_rate = configNode["demo"]["clock_rate"].as<float>();
                    acquire_config.section_length = configNode["demo"]["section_length"].as<int>();
                }
            }
            if (inference_enabled && model_input_num_chennels != acquire_config.channel_count) {
                std::cerr << "模型通道数必须与采集通道数保持相等" << std::endl;
                return false;
            }

            if (measure_enabled && inference_enabled) {
                std::cerr << "测量和推理不能同时工作" << std::endl;
                return false;
            }
        }
        return true;
    }
    catch (const YAML::BadFile& e) {
        std::cerr << "Error: Could not open file " << config_path << std::endl;
        return false;
    }
    catch (const YAML::ParserException& e) {
        std::cerr << "Error parsing YAML file: " << e.what() << std::endl;
        return false;
    }
    catch (const YAML::RepresentationException& e) {
        std::cerr << "Error accessing YAML data: " << e.what() << std::endl;
        return false;
    }
}