#ifndef C_CPREPROCESSING_PARTED_H
#define C_CPREPROCESSING_PARTED_H

/*
    CPreprocessing_parted: 各个通道的处理模式是一样的，可对数据进行下采样，并进行处理
*/
#include <vector>
#include <fstream>
#include <iostream>
#include "LockFreeQueue.hpp"
#include "pcie1840/CChannel_file.h"
#include "cmn/cuda_processor.h"
#include "pcie1840/CPreprocessing.h"

struct parted_data_t {
public:
    parted_data_t() = delete;

    parted_data_t(int32_t capacity_0, int32_t num_chan_0, int32_t capacity_1, int32_t num_chan_1) {
        channel_data_ptr[0] = new channel_data_t(capacity_0, num_chan_0); 
        channel_data_ptr[1] = new channel_data_t(capacity_1, num_chan_1); 
    }

    parted_data_t(parted_data_t&& other) {
        channel_data_ptr[0] = other.channel_data_ptr[0]; 
        other.channel_data_ptr[0] = nullptr; 
        channel_data_ptr[1] = other.channel_data_ptr[1];
        other.channel_data_ptr[1] = nullptr; 
    }

    ~parted_data_t() {
        for(int i = 0; i< 2; i++) {
            if(channel_data_ptr[i] == nullptr) {
                delete channel_data_ptr[i];
                channel_data_ptr[i] = nullptr;
            }
        }
    }

    void clear() {
        for(int i = 0; i< 2; i++) {
            if(channel_data_ptr[i] != nullptr) {
                channel_data_ptr[i]->clear();
            }
        }
    }

    channel_data_t* channel_data_ptr[2] {nullptr};
};

using parted_data_queue_t = LockFreeQueue<parted_data_t, 1024>;

// 数据归一化预处理子类
class CPreprocessing_parted : public CPreprocessing{
protected:
    // 第一部分 
    int32_t      m_downsample_step_0 {1};
    int32_t      m_start_channel_0 {0};
    int32_t      m_channel_count_0 {3};
    int32_t      m_realClockRate_0 {1};
    int32_t      m_offset_0 {0};  // 用于记录第一次拷贝数据的offset

    int16_t*     m_Buffer_0 {nullptr};           // 大小为m_sectionLength*
    int32_t      m_Buffer_offset_0 {0};                 // 每个section的采样开始节点可能不同，原因是采样步长跟sectionLength不是倍数关系

    // 第二部分
    int32_t      m_downsample_step_1 {1};
    int32_t      m_start_channel_1 {0};
    int32_t      m_channel_count_1 {3};
    int32_t      m_realClockRate_1 {1};
    int32_t      m_offset_1 {0};            // 用于记录第一次拷贝数据的offset

    int16_t*     m_Buffer_1 {nullptr};           // 大小为m_sectionLength*
    int32_t      m_Buffer_offset_1 {0};                 // 每个section的采样开始节点可能不同，原因是采样步长跟sectionLength不是倍数关系

    int32_t      m_sectionLength {1024};
public:
    // 构造函数和析构函数
    CPreprocessing_parted() = delete;
    CPreprocessing_parted(const std::string& root_dir);
    // ~CPreprocessing_parted() override = default;
    ~CPreprocessing_parted();
    
    // 实现处理接口：将int16_t数据进行采样等处理
    void processing(int16_t* data, int sectionLength, int channelCount) override;
    int32_t process_2() override;
    void reset() override;

    bool queue_empty() override;

    virtual void openFile() override;
    virtual void closeFile() override;
    virtual void setPersistentFilePath() override;

private:
    int32_t process2_impl();

private:
    CChannelFile m_channelFile_0;
    CChannelFile m_channelFile_1;

private: 
    std::unique_ptr<CudaProcessor> m_pCudaProcessor = nullptr;
};

#endif // C_CPREPROCESSING_PARTED_H