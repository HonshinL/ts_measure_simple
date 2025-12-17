#include <NvInfer.h>
#include <opencv2/opencv.hpp>
#include <opencv2/core/core.hpp>
#include <opencv2/imgproc/imgproc.hpp>
#include <chrono>
#include <thread>
#include <iostream>
#include <vector>
#include <charconv>
#include "terminal.h"
#include "cmn/plot.h"
#include "cmn/utils.h"
#include <signal.h>
#include "config/config_manager.h"
#include "streamingAI.h"
// #include "cmn/udpclient.hpp"
#include "cmn/LockFreeCircularQueue.hpp"
// #include "cmn/monitor.hpp"
#include "cmn/measure_functions.h"
#include "pcie1840/CPreprocessing_simple.h"
#include "pcie1840/CPreprocessing_dual.h"
#include "pcie1840/CPreprocessing_parted.h"

using namespace std;

#define REPORT_MEASURE 0
#define LOCAL_IS_BIG_ENDIAN 0 //因为本地是aarch64的，是小端

#define CONTROL_CORE 9
#define MAIN_CORE 10
#define INFERENCE_CORE 11

using measure_result_t = std::pair<float, float>;
using MeasureResultQueue = LockFreeCircularQueue<measure_result_t, 200>;

extern dual_data_queue_t g_dual_data_queue;

// using MeasureResultQueue = LockFreeCircularQueue<measure_result_t, 100>;

CConfigManager CConfigManager::instance;

enum enState {
    enWaiting          = 0,  // 等待触发信号
    enRunning,               // 推理运行中
    enExitStep_1,
    enExitStep_2,
    enExit
};

int g_state = enWaiting;
void request_exit() {
    g_state = enExitStep_1;
}

void sigint_handler(int signum) {
    const char msg[] = "Caught SIGINT\n";
    write(STDERR_FILENO, msg, sizeof(msg) - 1);
    // g_state.store(enState_abort, std::memory_order_relaxed);
    request_exit();
}

void report_dual(CPreprocessing* pPreprocessing) {
    while(g_state != enExit) {
        usleep(1000);
        pPreprocessing->process_2();
    }
}

void report_measure(MeasureResultQueue& queue, UdpClient& udp_client) {
    char data[2500] = {0};
    std::vector<measure_result_t> measure_result_vec;
    static uint32_t packetID = 0;
    while (g_state != enExit) {
        measure_result_t measure_result;
        if (!queue.dequeue(measure_result))
        {
            //忙等
            // gLogInfo << "Failed to dequeue" << std::endl;
            continue;
        }
        measure_result_vec.push_back(std::move(measure_result));
        if (g_state == enExitStep_1 || g_state == enExitStep_2) {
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
            int sent = udp_client.send(data, data_size + chunk_head_size);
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
}

int main(int argc, char** argv)
{
    // clear_screen();
    std::string config_file_name = "config_ts_measure.yaml";
    if (!CConfigManager::getInstance().parseConfig(config_file_name)) {
        gLogError << "config parser error" << std::endl;
        return 1;
    }
    sample::setReportableSeverity(
        (sample::Logger::Severity)CConfigManager::getInstance().system_config.log_level);

    // 设置SIGINT的处理函数
    if (signal(SIGINT, sigint_handler) == SIG_ERR) {
        perror("signal");
        return 1;
    }

    // 设置优先级和绑定cpu
    set_policy_priority(SCHED_FIFO, 99);
    set_mainthread_cpu(MAIN_CORE);


    // 创建缓存文件夹和存储文件夹 
    if (false == create_directories(CConfigManager::getInstance().persistence_config.data_cache_root)) {
        gLogError << "Failed to create data cache dir: " 
                  << CConfigManager::getInstance().persistence_config.data_cache_root << std::endl;
        return 1;
    }
    // create grab dir
    if (false == create_directories(CConfigManager::getInstance().persistence_config.data_root)) {
        gLogError << "Failed to create data dir: " 
                  << CConfigManager::getInstance().persistence_config.data_root << std::endl;
        return 1;
    }

    // 创建预处理
    CPreprocessing* pPreprocessing = nullptr;
    std::string& root_dir = CConfigManager::getInstance().persistence_config.using_cache ?
        CConfigManager::getInstance().persistence_config.data_cache_root:
        CConfigManager::getInstance().persistence_config.data_root;
    switch(CConfigManager::getInstance().acquire_config.preoprocessing_type) {
        case Preprocessing_types::Simple:
            pPreprocessing = new CPreprocessing_simple(root_dir);
            break;
        case Preprocessing_types::Parted:
            pPreprocessing = new CPreprocessing_parted(root_dir);
            break;
        case Preprocessing_types::Dual:
            pPreprocessing = new CPreprocessing_dual(root_dir);
            break;
        default:
            std::cout << "Error: preoprocessing_type" << std::endl;
            return 1;
            break;
    }

    // 初始化 streamingAI
    CStreamingAI ai;
    if(!ai.initialize(pPreprocessing))
        return 1;
        
    // 向上位机汇报
#if REPORT_MEASURE
    UdpClient udp_monitor_client;
    std::cout << "monitor ip: " <<  CConfigManager::getInstance().monitor_ip << " " << std::endl;
    std::cout << "monitor port: " << CConfigManager::getInstance().monitor_port << " " << std::endl;
    if(CConfigManager::getInstance().report_measure_enabled) {
        if(false == udp_monitor_client.init(CConfigManager::getInstance().monitor_ip, 
            CConfigManager::getInstance().monitor_port)) {
                return 1;
            }
    }
    MeasureResultQueue result_queue;
    std::thread Report(report_measure, std::ref(result_queue), std::ref(udp_monitor_client));
    set_thread_affinity(Report, CONTROL_CORE);
#endif
    
    // malloc_by_cuda(ai.m_RingBuffers.buffers_int16, 
    //     ai.m_RingBuffers.capacity, CConfigManager::getInstance().acquire_config.section_length);
    // // for (int i=0; i < 100; i++) {
    // //     int16_t* pBuffer = NULL;
    // //     CHECK_CUDA(cudaHostAlloc(&pBuffer, 
    // //         CConfigManager::getInstance().section_length * sizeof(int16_t), 
    // //         cudaHostAllocDefault));
    // //     ai.m_RingBuffers.buffers_int16.push_back(pBuffer);
    // // }

#if DO_PRINT
    gLogInfo << "Print input buffer pointers: " << std::endl;
    for (auto elem : ringBuff.buffers) {
        gLogInfo << elem << std::endl;
    }
#endif 

    int32_t acquire_times = CConfigManager::getInstance().acquire_config.acquire_times;

    sleep(2);
    std::vector<double> inference_results;

restart:
    if(!ai.reset()) {
        gLogError << "fail to init grabber" << std::endl;
        return 3;
    }

    pPreprocessing->reset();

    // ai.printParameters();
    ai.m_Acquiring = true;
    g_state = enRunning;

    if (!ai.start()) {
        gLogError << "fail to start grabbing" << std::endl;
        return 3;
    }

    // inference in main thread 
    // std::cout << "\033[10;1H\033[0J";
    if(CConfigManager::getInstance().acquire_config.trigger_config.enabled) {
        std::cout << "Waiting for trigger, press Ctrl+C to quit ..." << std::endl;
    }
    int frameID = 0;
    do {
        usleep(100);
        

        if (g_state == enExitStep_1) {
            ai.stop();
            g_state = enExitStep_2;
        }

        if(ai.m_Acquiring == false && pPreprocessing->queue_empty()) {
            // std::string png_path = "result.png";
            // draw_result(inference_results, png_path);

            // std::string fileName = pPreprocessing->getFileName();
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
            pPreprocessing->closeFile();
            sleep(1);

            if(g_state == enRunning) {
                if(CConfigManager::getInstance().acquire_config.acquire_times > 0) {
                    acquire_times--;
                    if(acquire_times > 0) {
                        g_state = enWaiting;
                        goto restart;
                    }
                    else {
                        g_state = enExit;
                        break;
                    }
                }
                else {
                    g_state = enWaiting;
                    goto restart;
                }
            }
            else if(g_state == enExitStep_2) {
                g_state = enExit;
                break;
            }
        } else{
            int ret = pPreprocessing->process_2();
            if(ret > 0) {
                frameID += ret;

                // std::cout << "\033[4;1H\033[0J";
                std::cout << "Streaming AI is in progress, press Ctrl+C to quit ..." << std::endl;
                std::cout << "Frame = " << frameID << std::endl;
            }
        } 
    } while(g_state != enExit);
    
    ai.release();
#if REPORT_MEASURE
    Report.join();
#endif
    return 0;
}

