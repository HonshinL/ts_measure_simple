#include "pcie1840/streamingAI.h"
#include <cuda_runtime.h>
#include "CppDeploy/common/logger.h"

using namespace std;
using sample::gLogError;
using sample::gLogInfo;
using sample::gLogger;
using sample::gLogVerbose;

CStreamingAI::CStreamingAI() {}
CStreamingAI::~CStreamingAI() {}

bool CStreamingAI::initialize(CPreprocessing* pPreprocessing) {
    m_pWfAiCtrl = WaveformAiCtrl::Create();
    if(m_pWfAiCtrl == NULL) {
        return false;
    }
    
    m_pPreprocessing = pPreprocessing;
    
    registerCallBacks();

    m_configChannelCount = CConfigManager::getInstance().acquire_config.channel_count;
    m_configClockRate = CConfigManager::getInstance().acquire_config.config_clock_rate;
    m_sectionCount = CConfigManager::getInstance().acquire_config.section_count;
    m_sectionLength = CConfigManager::getInstance().acquire_config.section_length;

    m_triggerEdge = CConfigManager::getInstance().acquire_config.trigger_config.start_type == 0 ? 
        FallingEdge : RisingEdge;
    m_trigger1Edge = CConfigManager::getInstance().acquire_config.trigger_config.stop_type == 0 ? 
        FallingEdge : RisingEdge;

    // std::cout << "m_triggerEdge = " << m_triggerEdge << std::endl;
    // std::cout << "m_trigger1Edge = " << m_trigger1Edge << std::endl;
    return true;
}

void CStreamingAI::release() {
    releaseBuffer();
    if(m_pWfAiCtrl != nullptr) {
        m_pWfAiCtrl->Dispose();
        m_pWfAiCtrl = nullptr;
    }
}

void CStreamingAI::registerCallBacks() {
    m_pWfAiCtrl->addDataReadyHandler(OnDataReadyEvent, this);
    m_pWfAiCtrl->addOverrunHandler(OnOverRunEvent, NULL);
    m_pWfAiCtrl->addCacheOverflowHandler(OnCacheOverflowEvent, NULL);
    m_pWfAiCtrl->addStoppedHandler(OnStoppedEvent, this);
}

// Set trigger parameters
TriggerAction triggerAction = DelayToStart;
// ActiveSignal  triggerEdge = FallingEdge;
int           triggerDelayCount = 0;
double        triggerLevel = 5.0;

//for trigger1 parameters
TriggerAction trigger1Action = DelayToStop;
// ActiveSignal  trigger1Edge = RisingEdge;
int           trigger1DelayCount = 0;
double        trigger1Level = 5.0;

bool CStreamingAI::setTrigger() {
    ErrorCode ret = Success;
    do {
        int32 trgCount =m_pWfAiCtrl->getFeatures()->getTriggerCount();
        if (trgCount) {
            Trigger* trigger =m_pWfAiCtrl->getTrigger();
            if (CConfigManager::getInstance().acquire_config.trigger_config.enabled) {
                ret = trigger->setAction(triggerAction);
                CHK_RESULT(ret);
                /******************************************************************************************/
                /*The different kinds of devices have different trigger source. The details see manual.
                /*In this example, we use the PCIE-1810 and set 'SigExtDigClock' as the default trigger source.
                /******************************************************************************************/
                // Array<SignalDrop>*  srcs =m_pWfAiCtrl->getFeatures()->getTriggerSources();
                //int sourceCount = srcs->getLength();//Uncomment this line, user can get the count of supported trigger source.
                // ret = trigger->setSource(srcs->getItem(1));//To PCIE-1810, the 1 means 'SigExtDigClock'.
                ret = trigger->setSource(SigExtDigTrigger0);
                // ret = trigger->setSource(SigAi0);
                CHK_RESULT(ret);
                ret = trigger->setDelayCount(triggerDelayCount) ;
                CHK_RESULT(ret);
                ret = trigger->setEdge(m_triggerEdge);
                CHK_RESULT(ret);
                ret = trigger->setLevel(triggerLevel);
                // ret = trigger->setLevel(2.0);
                CHK_RESULT(ret);
            }
            else {
                trigger->setSource(SignalNone);
            }
        }

        if (trgCount > 1)
        {
            Trigger* trigger1 =m_pWfAiCtrl->getTrigger1();
            if (CConfigManager::getInstance().acquire_config.trigger_config.enabled) {
                ret = trigger1->setAction(trigger1Action);
                CHK_RESULT(ret);
                // Array<SignalDrop>*  srcs =m_pWfAiCtrl->getFeatures()->getTrigger1Sources();
                // ret = trigger1->setSource(srcs->getItem(1));
                ret = trigger1->setSource(SigExtDigTrigger1);
                // ret = trigger1->setSource(SigAi0);
                CHK_RESULT(ret);
                ret = trigger1->setDelayCount(trigger1DelayCount) ;
                CHK_RESULT(ret);
                ret = trigger1->setEdge(m_trigger1Edge);
                CHK_RESULT(ret);
                ret = trigger1->setLevel(trigger1Level);
                // ret = trigger1->setLevel(2.0);
                CHK_RESULT(ret);
            }
            else
            {
                trigger1->setSource(SignalNone);
            }
        }
    } while(false);
    return true;
}

bool CStreamingAI::reset() {
    ErrorCode ret = Success;
    do {
        DeviceInformation devInfo(CConfigManager::getInstance().acquire_config.device_description.c_str());
        ret = m_pWfAiCtrl->setSelectedDevice(devInfo);
        CHK_RESULT(ret);

      //ret =m_pWfAiCtrl->LoadProfile(profilePath);//Loads a profile to initialize the device.
      //CHK_RESULT(ret);

        // Step 1: Set necessary parameters. 
        Conversion * conversion =m_pWfAiCtrl->getConversion();
        ret = conversion->setChannelStart(m_startChannel);
        CHK_RESULT(ret);
        ret = conversion->setChannelCount(m_configChannelCount);
        CHK_RESULT(ret);
        ret = conversion->setClockRate(m_configClockRate);
        CHK_RESULT(ret);

        Record * record = m_pWfAiCtrl->getRecord();
        ret = record->setSectionCount(m_sectionCount);//The 0 means setting 'streaming' mode.
        CHK_RESULT(ret);
        ret = record->setSectionLength(m_sectionLength);
        CHK_RESULT(ret);
        ret = record->setCycles(1);
        CHK_RESULT(ret);

        // step2: 设置通道信号范围
        Array<AiChannel>* channels =m_pWfAiCtrl->getChannels();
        for (int i = 0; i < channels->getLength(); i++) {
            channels->getItem(i).setValueRange(
                (ValueRange)CConfigManager::getInstance().acquire_config.channels_value_range[i]);
        }

        // Step 3: Trigger parameters setting
        if(!setTrigger()) 
            return false;
        
        // Step 4: The operation has been started.
        ret =m_pWfAiCtrl->Prepare();
        CHK_RESULT(ret);
    
        m_sectionLength = record->getSectionLength();
        m_effectiveChannelCount = conversion->getChannelCount();
        CConfigManager::getInstance().acquire_config.effective_channel_count = m_effectiveChannelCount;
        m_UserDataBufferLength = m_effectiveChannelCount * m_sectionLength;
        m_effectiveClockRate = conversion->getClockRate();
        CConfigManager::getInstance().acquire_config.effective_clock_rate = m_effectiveClockRate;
    } while(false);
   
    // If something wrong in this execution, print the error code on screen for tracking.
    if (BioFailed(ret)) {
        wchar_t enumString[256];
        AdxEnumToString(L"ErrorCode", (int32)ret, 256, enumString);
        printf("Reset: Some error occurred. And the last error code is 0x%X. [%ls]\n", ret, enumString);
        // waitAnyKey();// wait any key to quit!
        return false;
    }

    m_frame_count = 0;
    printParameters();
    return true;
}

void CStreamingAI::printParameters() {
    Conversion * conversion = m_pWfAiCtrl->getConversion();
    Record * record = m_pWfAiCtrl->getRecord();

    std::cout << "start channel =" << m_startChannel
              << ", effective channel count =" << m_effectiveChannelCount
              << ", effectve clock rate=" << m_effectiveClockRate 
              << ", sectionlength=" << record->getSectionLength()
              << ", bufferCapacity=" << m_pWfAiCtrl->getBufferCapacity()
              << std::endl;
}

void CStreamingAI::prepareBuffer() {
    // 申请缓存
    if(m_UserDataBuffer != nullptr) {
        delete [] m_UserDataBuffer;
        m_UserDataBuffer = nullptr;
    }
    gLogVerbose << "m_UserDataBufferLength = " << m_UserDataBufferLength << std::endl;

    m_UserDataBuffer = new int16_t[m_UserDataBufferLength];
    m_UserDataBufferOffset = 0;
}

void CStreamingAI::releaseBuffer() {
    gLogVerbose << "CStreamingAI::releaseBuffer()" << std::endl;
    // 释放缓存
    if(m_UserDataBuffer != nullptr) {
        delete [] m_UserDataBuffer;
        m_UserDataBuffer = nullptr;
    }
    m_UserDataBufferOffset = 0;
}

bool CStreamingAI::start() {
    prepareBuffer();
    ErrorCode ret =m_pWfAiCtrl->Start();
    if (BioFailed(ret)) {
        wchar_t enumString[256];
        AdxEnumToString(L"ErrorCode", (int32)ret, 256, enumString);
        printf("Start: Some error occurred. And the last error code is 0x%X. [%ls]\n", ret, enumString);
        // waitAnyKey();// wait any key to quit!
        return false;
    }
    return true;
}

void CStreamingAI::stop() {
    // 释放内存
    releaseBuffer();
    if(m_Acquiring) {


        ErrorCode ret = m_pWfAiCtrl->Stop(); 
        if (BioFailed(ret)) {
            wchar_t enumString[256];
            AdxEnumToString(L"ErrorCode", (int32)ret, 256, enumString);
            printf("StopGrab: Some error occurred. And the last error code is 0x%X. [%ls]\n", ret, enumString);
            // waitAnyKey();// wait any key to quit!
        }
        m_Acquiring = false;
    }
}
    
bool CStreamingAI::getRingBufferTail(int& tail) {
    int new_tail = (m_RingBuffers.tail + 1) % m_RingBuffers.capacity;
    if (new_tail == m_RingBuffers.head) 
        return false;

    m_RingBuffers.tail = new_tail;
    tail = new_tail;
    return true;
}

void CStreamingAI::putBuffer(float* buffer, int ncols, int nrows) {
    memcpy((float*)m_RingBuffers.buffers[m_RingBuffers.head], 
               buffer, ncols*nrows*sizeof(float));

    m_RingBuffers.head = (m_RingBuffers.head+1)%m_RingBuffers.capacity;
    if (m_RingBuffers.head == m_RingBuffers.tail) {
        std::cout << "OnDataReady: RingBuffer error pRingBuffers->head == pRingBuffers->tail == " 
                  << m_RingBuffers.tail << std::endl;
        exit(0);
    }
}

void CStreamingAI::putBuffer_int16(int16_t* buffer, int size) {
    memcpy((char*)m_RingBuffers.buffers_int16[m_RingBuffers.head], 
               (const char*)buffer, size*sizeof(int16_t));

    m_RingBuffers.head = (m_RingBuffers.head+1)%m_RingBuffers.capacity;
    if (m_RingBuffers.head == m_RingBuffers.tail) {
        std::cout << "OnDataReady: RingBuffer error pRingBuffers->head == pRingBuffers->tail == " 
                  << m_RingBuffers.tail << std::endl;
        exit(0);
    }
}

float* CStreamingAI::getTailBuffer() {
    return m_RingBuffers.buffers[m_RingBuffers.tail];
}

void CStreamingAI::processData(int32 rest) {
    int32 returned = 0;
    int32 total    = 0;
    static int32   frameID = 0;

    // std::cout << "\033[10;1H\033[0J";
    gLogVerbose << "begin transfering, rest = " << rest << std::endl;

    // Check data size
    if (rest % m_effectiveChannelCount != 0)  {
        printf("data error: rest is not multiple of channels\n");
        exit(1);
    }

    // auto start = std::chrono::steady_clock::now();
    // get data and save to m_UserDataBuffer
    while(rest > 0 && rest+m_UserDataBufferOffset >= m_UserDataBufferLength) {
        // 1. 获取一帧数据
        int32_t wanted = m_UserDataBufferLength - m_UserDataBufferOffset;
        int32_t returned = 0;
        if(m_UserDataBuffer == nullptr) {
            std::cout << "the buff is null" << std::endl;
        }
        ErrorCode ret = m_pWfAiCtrl->GetData(wanted, (int16*)(m_UserDataBuffer+m_UserDataBufferOffset), 0, &returned);
        if (ret != Success) {
            printf("processData 1: Error [0x%X] occurs, and program exit\n", ret);
            exit(1);
        }
        rest -= returned;
        total += returned;
        m_UserDataBufferOffset += returned;
        m_UserDataBufferOffset = m_UserDataBufferOffset%m_UserDataBufferLength;

        // 缓冲区没有填满
        if(returned > 0 && m_UserDataBufferOffset > 0)
            continue;


        if (CConfigManager::getInstance().acquire_config.max_frames_num <= 0) {
            m_pPreprocessing->processing(m_UserDataBuffer, m_sectionLength, m_effectiveChannelCount);
            m_frame_count += 1;
        }
        else{
            if(m_frame_count <= CConfigManager::getInstance().acquire_config.max_frames_num) {
                m_pPreprocessing->processing(m_UserDataBuffer, m_sectionLength, m_effectiveChannelCount);
                m_frame_count += 1;
                // std::cout << "m_frame_count = " << m_frame_count << std::endl;
            }
        }


    //     //  转换并拷贝数据到ringbuffer
    //     if (CConfigManager::getInstance().inference_enabled) {
    //         // 4.将int16转换为f32，并拷贝到缓存队列，CV：：mat使用行优先存储
    //         int nrows = CConfigManager::getInstance().model_input_length;
    //         int ncols = CConfigManager::getInstance().model_input_num_chennels;
    // #if 0
    //         // std::cout << "buffer[0] = " << buffer[0] << std::endl; 
    //         int16_t raw = buffer[0];
    //         // std::cout << "raw = " << raw << std::endl;
    //         int16_t raw_tran = raw ^ (1<<15);
    //         // std::cout << "raw_tran = " << raw_tran << std::endl;
    //         float f = raw_tran*20.0/65536.0;
    //         // std::cout << "f = " << f << std::endl;
    // #endif

    //         cv::Mat mat16S(nrows, ncols, CV_16SC1, m_Buffer, 0);
    //         // std::cout << "mat16S[0][0] = " << mat16S.at<int16_t>(0, 0) << std::endl;
    //         int16_t mask = 0x8000;
    //         cv::Mat mat_mask;
    //         bitwise_xor(mat16S, mask, mat_mask);
    //         // std::cout << "mat_mask[0][0] = " << mat_mask.at<int16_t>(0, 0) << std::endl;
    //         //  cv::Mat mat32F;
    //         //  mat_mask.convertTo(mat32F, CV_32FC1);
    //         // std::cout << "mat32F[0][0] = " << mat32F.at<float>(0, 0) << std::endl;

    //         //  float scalar = 20.0/65536.0;
    //         //  mat32F = mat32F * scalar;
    //         // std::cout << "mat32F[0][0] = " << mat32F.at<float>(0, 0) << std::endl;
    
    //         cv::Mat transposed;
    //         cv::transpose(mat_mask, transposed);

    //         //  转换
    //         cv::Mat result(ncols, nrows, CV_32FC1);
        
    //         // 遍历每行，乘以对应的标量
    //         for (int chan = 0; chan < transposed.rows; ++chan) {
    //             // 获取当前行的指针
    //             cv::Mat row = transposed.row(chan);
    //             // 乘以标量并存储到结果矩阵
    //             // std::cout << getScalar(chan) << std::endl;
    //             row.convertTo(result.row(chan), CV_32FC1, getScalar(chan));
    //         }
    //         putBuffer((float*)result.ptr<float>(), ncols, nrows);
    //     }
    //     else if (CConfigManager::getInstance().measure_enabled) {
    //         // 直接使用m_UserDataBuffer中的数据，节省一次拷贝
    //         putBuffer_int16(m_UserDataBuffer, m_UserDataBufferLength);
    //     }
    //     else {
    //         // 此处只是空转，并没有真正拷贝数据
    //         m_RingBuffers.head = (m_RingBuffers.head+1)%m_RingBuffers.capacity;
    //     }
    }

    // 将剩余的不足一帧的数据拷贝到缓存中
    while(rest > 0 && rest+m_UserDataBufferOffset < m_UserDataBufferLength) {
        int32_t wanted = rest;
        int32_t returned = 0;
        ErrorCode ret = m_pWfAiCtrl->GetData(wanted, 
            (int16*)(m_UserDataBuffer+m_UserDataBufferOffset), 0, &returned);
        if (ret != Success) {
            printf("ProcessData 2: Error [0x%X] occurs, and program exit\n", ret);
            exit(1);
        }
        rest -= returned;
        total += returned;
        m_UserDataBufferOffset += returned;
    }
    
    // 达到预定帧数停止
    if (CConfigManager::getInstance().acquire_config.max_frames_num > 0) {
        if(m_frame_count >= CConfigManager::getInstance().acquire_config.max_frames_num) {
            this->stop();
        }
    }
    // auto duration = std::chrono::duration_cast<std::chrono::microseconds>(
    //    std::chrono::steady_clock::now() - start);
    // std::cout << "移动数据: " << duration.count() << " us" << std::endl;

   #if DO_PRINT
      std::cout << "m_UserDataBufferOffset = " << m_UserDataBufferOffset << std::endl;
   #endif

      // Print timestamp
   #if 0
      std::cout << "\033[1,1H\033[2K";
      printf("Data Ready#%d, delay: %llu ns, eventTime: %llu ns, read: %d\n", eventCount, eventTime - prevEventTime, eventTime, total);
   #endif
      // prevEventTime = eventTime;

}

void malloc_by_cuda(std::vector<int16_t*>& vec, int n, int size) {
    for (int i=0; i < n; i++) {
        int16_t* pBuffer = NULL;
        cudaHostAlloc(&pBuffer, size * sizeof(int16_t), 
            cudaHostAllocDefault);
        vec.push_back(pBuffer);
    }
}

void free_by_cuda(std::vector<int16_t*>& vec) {
    for( auto elem : vec) {
        cudaFreeHost(elem);
    }
}