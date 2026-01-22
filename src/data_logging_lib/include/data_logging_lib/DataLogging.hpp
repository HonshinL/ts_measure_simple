#ifndef DATA_LOGGING_HPP
#define DATA_LOGGING_HPP
#include <fstream>
#include <cstdint>
#include <vector>
#include <memory>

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

    int32_t num_channels_ = 0;
    int32_t channel_capacity_ = 0;
    int16_t* buffer_ = nullptr;
    int32_t length_ = 0;
    bool    faked_ = false;
};

class DataLogging {
public:
    DataLogging() = default;

    // 修改后的write方法，使用channel_data_t替代原来的SimpleData和DualData
    void write(std::ofstream& file, channel_data_t& data);
    
    // 保留双文件写入方法，但使用channel_data_t
    void write(std::ofstream& file0, std::ofstream& file1, std::vector<std::shared_ptr<channel_data_t>>& channel_data_ptrs);

private:
    // 修改bytes方法参数类型，与channel_data_t保持一致
    static std::streamsize bytes(int32_t length, int32_t num_channels);
};
#endif // DATA_LOGGING_HPP