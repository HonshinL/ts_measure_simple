#ifndef C_PREPROCESSING_H
#define C_PREPROCESSING_H

#include <cstdint>
#include <string>
#include "config/config_manager.h"
#include "pcie1840/advancetech_device.h"
#include "CppDeploy/common/logger.h"
#include "pcie1840/CChannel_file.h"

using sample::gLogError;
using sample::gLogInfo;
using sample::gLogger;
using sample::gLogVerbose;

// 定义分支预测宏
#define likely(x)   __builtin_expect(!!(x), 1)
#define unlikely(x) __builtin_expect(!!(x), 0)

#define MY_MEMCPY(n) memcpy((void*)(buffer_ + pos + num_channels*n), \
                (void*)(other.buffer_ + i*other.num_channels_ + start_channel + downsample_step*n), \
                num_channels_ * sizeof(int16_t));

struct channel_data_t {
public:
    channel_data_t(int32_t channel_capacity, int32_t num_channels) {
        length_ = 0;
        num_channels_ = num_channels;
        channel_capacity_ = channel_capacity;
        buffer_ = new int16_t[channel_capacity_*num_channels_];
    }

    channel_data_t() {
        length_ = 0;
        num_channels_ = 0;
        channel_capacity_ = 0;
        buffer_ = nullptr;
    }
    
    channel_data_t(int16_t* buff, int32_t len, int32_t num_channels) {
        length_ = len;
        num_channels_ = num_channels;
        channel_capacity_ = num_channels * len;
        buffer_ = buff;
        faked_ = true;
    }
    
    channel_data_t(channel_data_t&& other) {
        buffer_ = other.buffer_;
        length_ = other.length_;
        num_channels_ = other.num_channels_;
        channel_capacity_ = other.channel_capacity_;

        other.buffer_ = nullptr;
        other.channel_capacity_ = 0;
        other.length_ = 0;
        other.num_channels_ = 0;
    }

    ~channel_data_t() {
        if(!faked_ && buffer_) {
            delete [] buffer_;
            buffer_ = NULL;
        }
        channel_capacity_ = 0;
        num_channels_ = 0;
        length_ = 0;
    }

    inline void clear() {
        length_ = 0;
    }

    void selectively_copy_from(channel_data_t& other, int start_channel, int num_channels, int& src_offset, int downsample_step) {
        if( num_channels > other.num_channels_
            || start_channel + num_channels > other.num_channels_) {
            std::cout << "channel_data_t::selectively_copy_from: Error, channel is not right!!!" << std::endl;
            exit(0);
        }

        int pos = 0;
        int i = src_offset;
        for(; i<other.length_; i+=downsample_step) {
            memcpy((void*)(buffer_ + pos), 
                (void*)(other.buffer_ + i*other.num_channels_ + start_channel),
                num_channels_ * sizeof(int16_t));
            pos+=num_channels_;
            length_ += 1;
        }
        src_offset = i-other.length_;
    }

    void selectively_copy_from_opt_4(channel_data_t& other, int start_channel, int num_channels, int& src_offset, int downsample_step) {
        if( num_channels > other.num_channels_
            || start_channel + num_channels > other.num_channels_) {
            std::cout << "channel_data_t::selectively_copy_from: Error, channel is not right!!!" << std::endl;
            exit(0);
        }

        int pos = 0;
        int i = src_offset;
        int batch_num = 4;
        for(; likely(i<other.length_ - downsample_step*(batch_num-1)); i+=downsample_step*batch_num) {
            MY_MEMCPY(0);
            MY_MEMCPY(1);
            MY_MEMCPY(2);
            MY_MEMCPY(3);
            pos+=num_channels_*batch_num;
            length_ += batch_num;
        }
        for(; i<other.length_; i+=downsample_step) {
            memcpy((void*)(buffer_ + pos), 
                (void*)(other.buffer_ + i*other.num_channels_ + start_channel),
                num_channels_ * sizeof(int16_t));
            pos+=num_channels_;
            length_ += 1;
        }
        src_offset = i-other.length_;
    }


    void selectively_copy_from_opt_16(channel_data_t& other, int start_channel, int num_channels, int& src_offset, int downsample_step) {
        if( num_channels > other.num_channels_
            || start_channel + num_channels > other.num_channels_) {
            std::cout << "channel_data_t::selectively_copy_from: Error, channel is not right!!!" << std::endl;
            exit(0);
        }

        int pos = 0;
        int i = src_offset;
        int batch_num = 16;
        for(; likely(i<other.length_ - downsample_step*(batch_num-1)); i+=downsample_step*batch_num) {
            MY_MEMCPY(0);
            MY_MEMCPY(1);
            MY_MEMCPY(2);
            MY_MEMCPY(3);
            MY_MEMCPY(4);
            MY_MEMCPY(5);
            MY_MEMCPY(6);
            MY_MEMCPY(7);
            MY_MEMCPY(8);
            MY_MEMCPY(9);
            MY_MEMCPY(10);
            MY_MEMCPY(11);
            MY_MEMCPY(12);
            MY_MEMCPY(13);
            MY_MEMCPY(14);
            MY_MEMCPY(15);
            pos+=num_channels_*batch_num;
            length_ += batch_num;
        }

        for(; i<other.length_; i+=downsample_step) {
            memcpy((void*)(buffer_ + pos), 
                (void*)(other.buffer_ + i*other.num_channels_ + start_channel),
                num_channels_ * sizeof(int16_t));
            pos+=num_channels_;
            length_ += 1;
        }
        src_offset = i-other.length_;
    }

    int32_t num_channels_ = 0;     // the number of channels
    int32_t channel_capacity_ = 0; // capacity for each channel, so num_channesl_ * channel_capacity_ is the total capacity of the buffer_
    int16_t* buffer_ = nullptr;    // 数据buffer
    int32_t length_ = 0;           // 实际使用的buffer空间长度，以int16为单位
    bool    faked_ = false;        // 如果是假的，不能释放buffer_指针
};

// 抽象基类CPreprocessing
class CPreprocessing {
public:
    // 纯虚函数作为接口，用于数据预处理
    // 参数：data - 指向int16类型数据的指针，
    // sectionLength - 数据长度
    // channelCount - 通道数量
    virtual void processing(int16_t* data, int sectionLength, int channelCount) = 0;
    virtual int32_t process_2() = 0;
    virtual void reset() = 0;

    virtual bool queue_empty() = 0;

    virtual void openFile() = 0;
    virtual void closeFile() = 0;
    virtual void setPersistentFilePath() = 0;
    
    // 虚析构函数，确保派生类析构函数能被正确调用
    virtual ~CPreprocessing() = default;
protected:
    const int32_t      m_start_channel {0};          // 开始通道数
    int32_t      m_configChannelCount {1};     // 配置的通道数量，就是实际需要的数量
    int32_t      m_effectiveChannelCount {1};  // 实际采集的通道数量，限于采集卡特性，其实有些是没有用的

    double       m_realClockRate {10000.0f};    // 下采样后，数据的实际采样率

    // 用于记录是否有数据达到
    bool                m_hasDataArrived {false};
    std::string  m_timeStampString;


};

#endif // C_PREPROCESSING_H
