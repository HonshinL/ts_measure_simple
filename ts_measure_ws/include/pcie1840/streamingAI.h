#ifndef __STREAMING_AI_H__
#define __STREAMING_AI_H__

#include <vector>
#include <atomic>

#include <opencv2/opencv.hpp>
#include <opencv2/core/core.hpp>
#include <opencv2/imgproc/imgproc.hpp>

#include <stdlib.h>
#include <stdio.h>
#include <time.h>
#include <signal.h>
#include <fstream>
#include <iostream>
#include <chrono>

#include "config/config_manager.h"
#include "pcie1840/CPreprocessing.h"

using namespace Automation::BDaq;

struct RingBuffers{
    // int32_t head = 0; // 标记队列头，当前正在写的内存块，当一个节点写完成后，更新。如果
    std::atomic<int32_t> head = 0; // 标记队列头，当前正在写的内存块，当一个节点写完成后，更新。如果
    int32_t head_pos = 0; // 标记正在写的内存的位置
    std::atomic<int32_t> tail = -1;   // 标记队列尾，当前正在推理的内存块，推理完成后，更新。更新条件是g_vec_tail + 1 != g_vec_head
    bool    tail_infered = true; //标记g_vec_tail块是否已经推理了
    // g_vec_header == g_vec_header
    std::vector<float*> buffers;
    std::vector<int16_t*> buffers_int16;
    int capacity = 100;
};

void malloc_by_cuda(std::vector<int16_t*>& vec, int size, int n);
void free_by_cuda(std::vector<int16_t*>& vec);

class CStreamingAI {
public:
    CStreamingAI();
    ~CStreamingAI();

    bool initialize(CPreprocessing* pPreprocessing);
    void release();

    bool reset();

    bool start();
    void stop();

    void printParameters();

    bool getRingBufferTail(int& tail);
    float* getTailBuffer();
    void putBuffer(float* buffer, int ncols, int nrows);
    void putBuffer_int16(int16_t* buffer, int size);

    void prepareBuffer(); // 在reset之后调用
    void releaseBuffer(); 

private:
    void registerCallBacks();
    bool setTrigger();
    void processData(int32 rest);

public:
    WaveformAiCtrl*     m_pWfAiCtrl {nullptr};

    // 采集配置
    const int32_t       m_startChannel {0};       // 配置起始通道，决定最后采集数据从哪个通道开始
    int32_t             m_configChannelCount {4}; // 配置的通道数 
    /* 实际生效的通道数，只能是1、2和4。当配置3个通道时，实际是4个通道都会进行数据采集，
       需要根据配置通道数，舍弃最后一个通道的数据 */
    int32_t             m_effectiveChannelCount {0};

    double              m_configClockRate {10000.0f};
    /* 实际的生效采样率，当配置采样率时，芯片内部会自动找到匹配到最接近采样率，
       比如配置100MHz的采样率，但是实际会是125MHz */
    double              m_effectiveClockRate;
    
    int32_t             m_sectionLength {-1};
    int32_t             m_sectionCount {0};

    // RingBuffers& ringBuff, void (*func_request_exit)(), 

    int16_t*            m_UserDataBuffer {nullptr}; 
    uint32              m_UserDataBufferLength {0};
    uint32              m_UserDataBufferOffset {0}; 

    RingBuffers         m_RingBuffers;
    bool                m_Acquiring {false};

    bool                m_isMeasure {false};

    CPreprocessing*     m_pPreprocessing {nullptr};

    // trigger

    ActiveSignal        m_triggerEdge {FallingEdge};
    ActiveSignal        m_trigger1Edge {RisingEdge};

    uint32_t            m_frame_count {0};    

public:
    //This function is used to deal with 'DataReady' Event. 
    static void BDAQCALL OnDataReadyEvent(void * sender, BfdAiEventArgs * args, void *userParam);
    //The function is used to deal with 'OverRun' Event.
    static void BDAQCALL OnOverRunEvent(void * sender, BfdAiEventArgs * args, void *userParam);
    //The function is used to deal with 'CacheOverflow' Event.
    static void BDAQCALL OnCacheOverflowEvent(void * sender, BfdAiEventArgs * args, void *userParam);
    //The function is used to deal with 'Stopped' Event.
    static void BDAQCALL OnStoppedEvent(void * sender, BfdAiEventArgs * args, void *userParam);
};

#endif //__STREAMING_AI_H__