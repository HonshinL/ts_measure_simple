#ifndef TS_MEASURE_H
#define TS_MEASURE_H

#include "pcie1840/streamingAI.h"
#include "pcie1840/CPreprocessing.h"
#include "cmn/udpclient.hpp"
#include "cmn/LockFreeCircularQueue.hpp"
#include <thread>
#include <atomic>
#include <cstdint>
#include <utility>

#define REPORT_MEASURE 0
#define LOCAL_IS_BIG_ENDIAN 0 //因为本地是aarch64的，是小端

#define CONTROL_CORE 9
#define MAIN_CORE 10
#define INFERENCE_CORE 11

enum enState {
    enWaiting = 0,  // 等待触发信号
    enRunning,       // 推理运行中
    enExitStep_1,
    enExitStep_2,
    enExit
};

using measure_result_t = std::pair<float, float>;
using MeasureResultQueue = LockFreeCircularQueue<measure_result_t, 200>;

class TsMeasure {
public:
    TsMeasure();
    ~TsMeasure();
    
    bool initialize();
    int run();
    
private:
    // 初始化方法
    bool initializeConfig();
    bool initializeDirectories();
    bool initializePreprocessing();
    bool initializeStreamingAI();
    bool initializeReport();
    void setupSignalHandlers();
    
    // 运行逻辑
    void runMainLoop();
    
    // 辅助函数
    void requestExit();
    void reportMeasure();
    void reportDual();
    static void sigintHandler(int signum);
    
    // 清理
    void cleanup();
    
    // 成员变量
    enState m_state;
    CPreprocessing* m_pPreprocessing;
    CStreamingAI m_ai;
    int32_t m_acquireTimes;
    int m_frameID;
    
#if REPORT_MEASURE
    std::thread m_reportThread;
    MeasureResultQueue m_resultQueue;
    UdpClient m_udpClient;
#endif
    
    static TsMeasure* s_instance;
};

#endif // TS_MEASURE_H

