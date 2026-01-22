#include "data_logging_lib/DataLogging.hpp"

std::streamsize DataLogging::bytes(int32_t length, int32_t num_channels) {
    return static_cast<std::streamsize>(length * num_channels * sizeof(int16_t));
}

void DataLogging::write(std::ofstream& file0, std::ofstream& file1, std::vector<std::shared_ptr<channel_data_t>>& channel_data_ptrs) {
    if (channel_data_ptrs.size() >= 2) {
        file0.write(reinterpret_cast<const char*>(channel_data_ptrs[0]->buffer_),
                    bytes(channel_data_ptrs[0]->length_, channel_data_ptrs[0]->num_channels_));
        file1.write(reinterpret_cast<const char*>(channel_data_ptrs[1]->buffer_),
                    bytes(channel_data_ptrs[1]->length_, channel_data_ptrs[1]->num_channels_));
    }
}

void DataLogging::write(std::ofstream& file, channel_data_t& data) {
    file.write(reinterpret_cast<const char*>(data.buffer_),
               bytes(data.length_, data.num_channels_));
}