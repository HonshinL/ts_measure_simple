#include "ts_measure.h"
#include <NvInfer.h>
#include <opencv2/opencv.hpp>
#include <opencv2/core/core.hpp>
#include <opencv2/imgproc/imgproc.hpp>
#include <chrono>
#include <thread>
#include <iostream>
#include <vector>
#include <charconv>
#include "terminal/terminal.h"
#include "cmn/plot.h"
#include "cmn/utils.h"
#include <signal.h>
#include <unistd.h>
#include <cstring>
#include "config/config_manager.h"
#include "pcie1840/CPreprocessing_simple.h"
#include "pcie1840/CPreprocessing_dual.h"
#include "pcie1840/CPreprocessing_parted.h"
#include "cmn/monitor.h"
#include "cmn/measure_functions.h"

using namespace std;

extern dual_data_queue_t g_dual_data_queue;

CConfigManager CConfigManager::instance;

// 静态成员初始化
TsMeasure* TsMeasure::s_instance = nullptr;

TsMeasure::TsMeasure()
    : m_state(enWaiting)
    , m_pPreprocessing(nullptr)
    , m_acquireTimes(0)
    , m_frameID(0)
{
    s_instance = this;
}

TsMeasure::~TsMeasure() {
    cleanup();
    s_instance = nullptr;
}

void TsMeasure::sigintHandler(int signum) {
    const char msg[] = "Caught SIGINT\n";
    write(STDERR_FILENO, msg, sizeof(msg) - 1);
    if (s_instance) {
        s_instance->requestExit();
    }
}

void TsMeasure::requestExit() {
    m_state = enExitStep_1;
}

void TsMeasure::reportDual() {
    while(m_state != enExit) {
        usleep(1000);
        if (m_pPreprocessing) {
            m_pPreprocessing->process_2();
        }
    }
}

void TsMeasure::reportMeasure() {
#if REPORT_MEASURE
    char data[2500] = {0};
    std::vector<measure_result_t> measure_result_vec;
    static uint32_t packetID = 0;
    while (m_state != enExit) {
        measure_result_t measure_result;
        if (!m_resultQueue.dequeue(measure_result))
        {
            //忙等
            // gLogInfo << "Failed to dequeue" << std::endl;
            continue;
        }
        measure_result_vec.push_back(std::move(measure_result));
        if (m_state == enExitStep_1 || m_state == enExitStep_2) {
            if(measure_result_vec.size() == 0) {
                continue;
            }
        }
        else{
            if(measure_result_vec.size() < 100) {
                continue;
            } 
        }

        ByteArray byteArray;
        // 1. 写入头标记  2字节
        uint16_t c_frame_header = 0xEEEE;
#if LOCAL_IS_BIG_ENDIAN
        writeToByteArray(byteArray, c_frame_header);
#else
        writeUint16BE(byteArray, c_frame_header);
#endif
        
        // 2. 写入包类型
        uint16_t packet_type = 0;
#if LOCAL_IS_BIG_ENDIAN
        writeToByteArray(byteArray, packet_type);
#else
        writeUint16BE(byteArray, packet_type);
#endif

        // 3. 写入报序号
#if LOCAL_IS_BIG_ENDIAN
        writeToByteArray(byteArray, packetID);
#else
        writeUint32BE(byteArray, packetID);
#endif

        // 4. 写入数量
        uint32_t num = measure_result_vec.size();
#if LOCAL_IS_BIG_ENDIAN
        writeToByteArray(byteArray, num);
#else
        writeUint32BE(byteArray, num);
#endif

        // 5. 写入结果数据
        for (size_t i = 0; i < measure_result_vec.size(); ++i) {
#if LOCAL_IS_BIG_ENDIAN
            writeToByteArray(byteArray, measure_result_vec[i].first);
            writeToByteArray(byteArray, measure_result_vec[i].second);
#else
            writeFloat32BE(byteArray, measure_result_vec[i].first);
            writeFloat32BE(byteArray, measure_result_vec[i].second);
#endif
        }
        measure_result_vec.clear();

        // 6.结束标记
        uint16_t c_frame_tail = 0xFFFF;
#if LOCAL_IS_BIG_ENDIAN
        writeToByteArray(byteArray, c_frame_tail);
#else
        writeUint16BE(byteArray, c_frame_tail);
#endif

        // 上报数据
        int mtu = 1400;
        int chunk_head_size = 2 + 4 + 4 + 4;
        int chunk_data_size = mtu - chunk_head_size;
        uint chunkCount = (byteArray.size() + chunk_data_size - 1)/(chunk_data_size);
        
        for (uint chunkId = 0; chunkId < chunkCount; chunkId++) {
#if LOCAL_IS_BIG_ENDIAN
            memcpy(data, (char*)(&packet_type), 1);
            memcpy(data, (char*)(&packetID), 4);
            memcpy(data+4, (char*)(&chunkId), 4);
            memcpy(data+8, (char*)(&chunkCount), 4);
#else
            memcpy(data, (char*)(&packet_type)+1, 1);
            memcpy(data+1, (char*)(&packet_type), 1);
            for (int i=0; i<4; i++) {
                memcpy(data+2+i, (char*)(&packetID)+3-i, 1);
                memcpy(data+2+4+i, (char*)(&chunkId)+3-i, 1);
                memcpy(data+2+8+i, (char*)(&chunkCount)+3-i, 1);
            }
#endif
            int data_size = (chunkId + 1) * chunk_data_size <= byteArray.size() ? chunk_data_size : byteArray.size() - chunkId * chunk_data_size;
            memcpy(data+chunk_head_size, byteArray.data() + chunkId * chunk_data_size, data_size);
            if(chunkId % 10 == 0)
                usleep(1000);
            int sent = m_udpClient.send(data, data_size + chunk_head_size);
            if (sent < 0) {
                std::cout << "发送失败" << std::endl;
            }
            // else{
            //     std::cout << "send " << sent << " bytes" << std::endl;
            // }
        }
        // std::cout << "packetID = " << packetID << std::endl;
        packetID += 1;
    }
#endif
}

bool TsMeasure::initializeConfig() {
    std::string config_file_name = "configs/config_ts_measure.yaml";
    if (!CConfigManager::getInstance().parseConfig(config_file_name)) {
        gLogError << "config parser error" << std::endl;
        return false;
    }
    sample::setReportableSeverity(
        (sample::Logger::Severity)CConfigManager::getInstance().system_config.log_level);
    return true;
}

bool TsMeasure::initializeDirectories() {
    // 创建缓存文件夹和存储文件夹 
    if (false == create_directories(CConfigManager::getInstance().persistence_config.data_cache_root)) {
        gLogError << "Failed to create data cache dir: " 
                  << CConfigManager::getInstance().persistence_config.data_cache_root << std::endl;
        return false;
    }
    // create grab dir
    if (false == create_directories(CConfigManager::getInstance().persistence_config.data_root)) {
        gLogError << "Failed to create data dir: " 
                  << CConfigManager::getInstance().persistence_config.data_root << std::endl;
        return false;
    }
    return true;
}

bool TsMeasure::initializePreprocessing() {
    std::string& root_dir = CConfigManager::getInstance().persistence_config.using_cache ?
        CConfigManager::getInstance().persistence_config.data_cache_root:
        CConfigManager::getInstance().persistence_config.data_root;
    
    switch(CConfigManager::getInstance().acquire_config.preoprocessing_type) {
        case Preprocessing_types::Simple:
            m_pPreprocessing = new CPreprocessing_simple(root_dir);
            break;
        case Preprocessing_types::Parted:
            m_pPreprocessing = new CPreprocessing_parted(root_dir);
            break;
        case Preprocessing_types::Dual:
            m_pPreprocessing = new CPreprocessing_dual(root_dir);
            break;
        default:
            std::cout << "Error: preoprocessing_type" << std::endl;
            return false;
    }
    return true;
}

bool TsMeasure::initializeStreamingAI() {
    if(!m_ai.initialize(m_pPreprocessing))
        return false;
    return true;
}

bool TsMeasure::initializeReport() {
#if REPORT_MEASURE
    std::cout << "monitor ip: " <<  CConfigManager::getInstance().LWRmonitor_config.ip << " " << std::endl;
    std::cout << "monitor port: " << CConfigManager::getInstance().LWRmonitor_config.port << " " << std::endl;
    if(CConfigManager::getInstance().report_measure_enabled) {
        if(false == m_udpClient.init(CConfigManager::getInstance().LWRmonitor_config.ip, 
            CConfigManager::getInstance().LWRmonitor_config.port)) {
                return false;
            }
    }
    m_reportThread = std::thread(&TsMeasure::reportMeasure, this);
    set_thread_affinity(m_reportThread, CONTROL_CORE);
#endif
    return true;
}

void TsMeasure::setupSignalHandlers() {
    // 设置SIGINT的处理函数
    if (signal(SIGINT, sigintHandler) == SIG_ERR) {
        perror("signal");
    }
}

bool TsMeasure::initialize() {
    if (!initializeConfig()) {
        return false;
    }
    
    setupSignalHandlers();
    
    // 设置优先级和绑定cpu
    set_policy_priority(SCHED_FIFO, 99);
    set_mainthread_cpu(MAIN_CORE);
    
    if (!initializeDirectories()) {
        return false;
    }
    
    if (!initializePreprocessing()) {
        return false;
    }
    
    if (!initializeStreamingAI()) {
        return false;
    }
    
    if (!initializeReport()) {
        return false;
    }
    
    m_acquireTimes = CConfigManager::getInstance().acquire_config.acquire_times;
    
    return true;
}

void TsMeasure::runMainLoop() {
    sleep(2);
    std::vector<double> inference_results;

    while (true) {
        if(!m_ai.reset()) {
            gLogError << "fail to init grabber" << std::endl;
            m_state = enExit;
            return;
        }

        m_pPreprocessing->reset();

        // ai.printParameters();
        m_ai.m_Acquiring = true;
        m_state = enRunning;

        if (!m_ai.start()) {
            gLogError << "fail to start grabbing" << std::endl;
            m_state = enExit;
            return;
        }

        // inference in main thread 
        // std::cout << "\033[10;1H\033[0J";
        if(CConfigManager::getInstance().acquire_config.trigger_config.enabled) {
            std::cout << "Waiting for trigger, press Ctrl+C to quit ..." << std::endl;
        }
        m_frameID = 0;
        
        do {
            usleep(100);
            
            if (m_state == enExitStep_1) {
                m_ai.stop();
                m_state = enExitStep_2;
            }

            if(m_ai.m_Acquiring == false && m_pPreprocessing->queue_empty()) {
                // std::string png_path = "result.png";
                // draw_result(inference_results, png_path);

                // std::string fileName = m_pPreprocessing->getFileName();
                // // 输出结果文件
                // if (CConfigManager::getInstance().inference_enabled && inference_results.size() > 0) {
                //     std::stringstream ss;
                //     ss << "ts_results/result_"
                //     << fileName
                //     << ".txt";
                //     std::string txt_path = ss.str();
                //     if (false == output_result(inference_results, txt_path)) {
                //         std::cout << "failed to write result file: " 
                //                 << txt_path << std::endl;
                //         exit(0);
                //     };
                // }

                // 将文件从内存文件拷贝到硬盘
                if(CConfigManager::getInstance().persistence_config.enabled) {
                    std::cout << "Acuquirement stopping, storing file to disk" << std::endl;
                }
                m_pPreprocessing->closeFile();
                sleep(1);

                if(m_state == enRunning) {
                    if(CConfigManager::getInstance().acquire_config.acquire_times > 0) {
                        m_acquireTimes--;
                        if(m_acquireTimes > 0) {
                            m_state = enWaiting;
                            break; // 跳出内层循环，继续外层循环
                        }
                        else {
                            m_state = enExit;
                            return;
                        }
                    }
                    else {
                        m_state = enWaiting;
                        break; // 跳出内层循环，继续外层循环
                    }
                }
                else if(m_state == enExitStep_2) {
                    m_state = enExit;
                    return;
                }
            } else{
                int ret = m_pPreprocessing->process_2();
                if(ret > 0) {
                    m_frameID += ret;

                    // std::cout << "\033[4;1H\033[0J";
                    std::cout << "Streaming AI is in progress, press Ctrl+C to quit ..." << std::endl;
                    std::cout << "Frame = " << m_frameID << std::endl;
                }
            } 
        } while(m_state != enExit && m_state != enWaiting);
        
        if (m_state == enExit) {
            break;
        }
    }
}

int TsMeasure::run() {
    runMainLoop();
    
    // 确保状态设置为退出，以便报告线程能够退出
    m_state = enExit;
    
    m_ai.release();
#if REPORT_MEASURE
    if (m_reportThread.joinable()) {
        m_reportThread.join();
    }
#endif
    
    return 0;
}

void TsMeasure::cleanup() {
    if (m_pPreprocessing) {
        delete m_pPreprocessing;
        m_pPreprocessing = nullptr;
    }
}
