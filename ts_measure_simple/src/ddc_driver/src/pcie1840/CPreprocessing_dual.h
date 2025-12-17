#ifndef C_CPREPROCESSING_DUAL_H
#define C_CPREPROCESSING_DUAL_H

/*
    CPreprocessing_dual: 各个通道的处理模式是一样的，可对数据进行下采样，并进行处理
*/

#include <vector>
#include <fstream>
#include <iostream>
#include "CPreprocessing.h"
#include "../queue/LockFreeQueue.hpp"
#include "../cmn/monitor.h"
#include "../cmn/udpclient.hpp"

using dual_data_queue_t = LockFreeQueue<channel_data_t, 1024>;

// 数据归一化预处理子类
class CPreprocessing_dual : public CPreprocessing{
protected:
    int32_t      m_downsample_step {1};        // 下采样步长，限于采集卡特性，有些采样是达不到的
    int32_t      m_offset {0};                 // 每个section的采样开始节点可能不同，原因是采样步长跟sectionLength不是倍数关系


    int32_t      m_sectionLength {1024};

    
public:
    // 构造函数和析构函数
    CPreprocessing_dual() = delete;
    CPreprocessing_dual(const std::string& root_dir);
    // ~CPreprocessing_dual() override = default;
    ~CPreprocessing_dual();
    
    // 实现处理接口：将int16_t数据进行采样等处理
    void processing(int16_t* data, int sectionLength, int channelCount) override;
    int32_t process_2() override;
    virtual void reset() override;

    virtual bool queue_empty() override;

    virtual void openFile() override;
    virtual void closeFile() override;
    virtual void setPersistentFilePath() override;

private:
    int32_t downsample_and_send();
    int32_t m_report_downsample_step {1};
    int32_t m_report_downsample_offset {0};

private: 
    int16_t*     m_Buffer {nullptr};           // 大小为m_sectionLength*
    int32_t      m_Buffer_offset {0};

private:
    void         initialize_udp();

private:
    UdpClient    m_udp_client;
    uint32_t     m_packet_id {0};

private:
    CChannelFile m_channelFile;
};

#endif // C_CPREPROCESSING_DUAL_H
    