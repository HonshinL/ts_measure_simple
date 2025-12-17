#include "pcie1840/CPreprocessing_simple.h"
#include <cmath>
#include <stdexcept>
#include "config/config_manager.h"
#include "pcie1840/advancetech_device.h"

simple_data_queue_t g_simple_data_queue;

CPreprocessing_simple::CPreprocessing_simple(const std::string& root_dir)
:m_channelFile(root_dir+"/current.bin", CConfigManager::getInstance().persistence_config.channel_file_max_size)
{
    // 配置的通道数量，就是实际需要的数量
    m_configChannelCount = CConfigManager::getInstance().acquire_config.channel_count;
    // 实际采集的通道数量，限于采集卡特性，其实有些是没有用的
    m_effectiveChannelCount = CConfigManager::getInstance().acquire_config.effective_channel_count;

    m_sectionLength = CConfigManager::getInstance().acquire_config.section_length;
    m_downsample_step = CConfigManager::getInstance().preprocessing_simple_config.downsample_step;        // 下采样步长，限于采集卡特性，有些采样是达不到的


    // 初始化队列
    for (int i=0; i < g_simple_data_queue.capacity(); i++) {
        channel_data_t channel_data(m_sectionLength, m_configChannelCount);
        g_simple_data_queue.getVector().push_back(std::move(channel_data));
    }

    reset();
}

CPreprocessing_simple::~CPreprocessing_simple() {
    if(m_Buffer != NULL) {
        delete [] m_Buffer;
        m_Buffer = NULL;
    }
}

void CPreprocessing_simple::reset() {
    if(m_Buffer != NULL) {
        delete [] m_Buffer;
        m_Buffer = NULL;
    }

    m_Buffer = new int16_t[m_configChannelCount * m_sectionLength];
    m_realClockRate = CConfigManager::getInstance().acquire_config.effective_clock_rate / m_downsample_step;

    m_offset = 0;
    m_effectiveChannelCount = CConfigManager::getInstance().acquire_config.effective_channel_count;

    m_hasDataArrived = false;
}

bool CPreprocessing_simple::queue_empty() {
    return g_simple_data_queue.empty();
}

void CPreprocessing_simple::processing(int16_t* data, int sectionLength, int channelCount) {
    if (data == nullptr || sectionLength <= 0 || channelCount <= 0) {
        throw std::invalid_argument("Invalid input data or length");
    }

    if (m_configChannelCount > channelCount) {
        std::cout << "Error: # of config channels [" << m_configChannelCount 
                  << "] is greater than # effective channels [" << channelCount
                  << "]" << std::endl;
        exit(0);
    }

    if (!m_hasDataArrived) {
        auto now = std::chrono::system_clock::now();
        m_timeStampString = format_time_safely(now);
        m_hasDataArrived = true;
        openFile();
        setPersistentFilePath();
    }

    size_t tail = 0;
    if(false == g_simple_data_queue.getTail(tail)) {
        std::cout << "Error: simple data queue is full" << std::endl;
        exit(0);
    }
    gLogVerbose << "CPreprocessing_simple::processing: tail = " << tail << std::endl;

    // 进入队列：
    channel_data_t src(data, sectionLength, channelCount);
    channel_data_t& simple_data = g_simple_data_queue.getElement(tail);
    simple_data.selectively_copy_from(src, m_start_channel, m_effectiveChannelCount, m_offset, m_downsample_step);

    g_simple_data_queue.updateTail();

}

int32_t CPreprocessing_simple::process_2() {
    size_t head = 0;
    if(g_simple_data_queue.getHead(head) == false) {
        return 0;
    }
    gLogVerbose << "CPreprocessing_simple::process2: head = " << head << std::endl;
    auto& simple_data = g_simple_data_queue.getElement(head);

    // persistence
    if(CConfigManager::getInstance().persistence_config.enabled) {
        m_channelFile.write(simple_data.buffer_, 
            simple_data.length_*simple_data.num_channels_*sizeof(int16_t));
        simple_data.clear();
    }
    
    g_simple_data_queue.updateHead();

    return 1;
}

void CPreprocessing_simple::openFile() {
    m_channelFile.openFile();
}

void CPreprocessing_simple::setPersistentFilePath() {
    std::stringstream ss;
    // ss << std::fixed;
    ss << "daqyh_sn000000000_" << int(m_realClockRate)
       << "_c" << m_configChannelCount; // 这种情况只有两个通道的数据
    for (int i = 0; i < m_configChannelCount; i++) {
        int ch = (i + m_start_channel)%m_effectiveChannelCount;
        int vr = CConfigManager::getInstance().acquire_config.channels_value_range[ch];
        ss << "_" << getMarkFromValueRange(vr);
    }
    ss << "_int16_" << m_timeStampString << ".bin";
    std::string dest_file = CConfigManager::getInstance().persistence_config.data_root + ss.str();

    m_channelFile.setPersistentFilePath(dest_file);
}

void CPreprocessing_simple::closeFile() {
    m_channelFile.closeFile();
}