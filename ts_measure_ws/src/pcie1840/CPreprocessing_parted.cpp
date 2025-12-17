#include "pcie1840/CPreprocessing_parted.h"
#include <cmath>
#include <stdexcept>
#include "config/config_manager.h"
#include "pcie1840/advancetech_device.h"

parted_data_queue_t g_parted_data_queue;

CPreprocessing_parted::CPreprocessing_parted(const std::string& root_dir)
:m_channelFile_0(root_dir + "/current_0.bin", CConfigManager::getInstance().persistence_config.channel_file_max_size)
,m_channelFile_1(root_dir + "/current_1.bin", CConfigManager::getInstance().persistence_config.channel_file_max_size)
 {
    // 配置参数
    m_downsample_step_0 = CConfigManager::getInstance().preprocessing_parted_config.downsample_step_0;
    m_start_channel_0 = CConfigManager::getInstance().preprocessing_parted_config.start_channel_0;
    m_channel_count_0 = CConfigManager::getInstance().preprocessing_parted_config.channel_count_0;
    
    m_downsample_step_1 = CConfigManager::getInstance().preprocessing_parted_config.downsample_step_1;
    m_start_channel_1 = CConfigManager::getInstance().preprocessing_parted_config.start_channel_1;
    m_channel_count_1 = CConfigManager::getInstance().preprocessing_parted_config.channel_count_1;

    // 配置的通道数量，就是实际需要的数量
    // if (CConfigManager::getInstance().acquire_config.channel_count != 
    //     CConfigManager::getInstance().preprocessing_parted_config.channel_count) {
    //         std::cout << "Error: channel count is not 4" << std::endl;
    // }
    m_configChannelCount = CConfigManager::getInstance().acquire_config.channel_count;
    // 实际采集的通道数量，限于采集卡特性，其实有些是没有用的
    m_effectiveChannelCount = CConfigManager::getInstance().acquire_config.effective_channel_count;

    m_sectionLength = CConfigManager::getInstance().acquire_config.section_length;
    // m_downsample_step = CConfigManager::getInstance().preprocessing_parted_config.downsample_step;        // 下采样步长，限于采集卡特性，有些采样是达不到的

    // 初始化队列
    for (int i=0; i < g_parted_data_queue.capacity(); i++) {
        parted_data_t parted_data(m_sectionLength, m_channel_count_0, m_sectionLength, m_channel_count_1);
        g_parted_data_queue.getVector().push_back(std::move(parted_data));
    }

    if (CConfigManager::getInstance().preprocessing_parted_config.measurement_config.enabled){
        m_pCudaProcessor = std::make_unique<CudaProcessor>(
            CConfigManager::getInstance().acquire_config.section_length, 
            CConfigManager::getInstance().preprocessing_parted_config.measurement_config.local_oscillator_center_freq,
            CConfigManager::getInstance().preprocessing_parted_config.measurement_config.measure_bandwidth,
            125000000.0f);
        if(!m_pCudaProcessor->init()) {
            gLogError << "Fail to init cuda processor" << std::endl;
            exit(0);
        }
    }

    reset();
}

CPreprocessing_parted::~CPreprocessing_parted() {
    if(m_Buffer_0 != NULL) {
        delete [] m_Buffer_0;
        m_Buffer_0 = NULL;
    }
}

void CPreprocessing_parted::reset() {
    // 第一部分
    if(m_Buffer_0 != NULL) {
        delete [] m_Buffer_0;
        m_Buffer_0 = NULL;
    }
    m_Buffer_0 = new int16_t[m_channel_count_0 * m_sectionLength];
    m_Buffer_offset_0 = 0;
    m_realClockRate_0 = CConfigManager::getInstance().acquire_config.effective_clock_rate / m_downsample_step_0;
    m_offset_0 = 0;
    
    // 第二部分
    if(m_Buffer_1 != NULL) {
        delete [] m_Buffer_1;
        m_Buffer_1 = NULL;
    }
    m_Buffer_1 = new int16_t[m_channel_count_1 * m_sectionLength];
    m_Buffer_offset_1 = 0;
    m_realClockRate_1 = CConfigManager::getInstance().acquire_config.effective_clock_rate / m_downsample_step_1;
    m_offset_1 = 0;
    
    m_effectiveChannelCount = CConfigManager::getInstance().acquire_config.effective_channel_count;
    
    m_hasDataArrived = false;
}

bool CPreprocessing_parted::queue_empty() {
    return g_parted_data_queue.empty();
}

void subsampling_and_select_1(int16_t* dest, int dest_start_channel, int dest_num_channels, int16_t* src, int src_len, int src_num_channels, int& src_offset, int downsample_step) {
    if(dest_start_channel >= src_num_channels 
        || dest_num_channels > src_num_channels
        || dest_start_channel + dest_num_channels > src_num_channels) {
        std::cout << "Error: channel is not right!!!" << std::endl;
        exit(0);
    }

    if(downsample_step == 1 && dest_num_channels == src_num_channels) {
        memcpy((void*)dest, (void*)src, src_len*src_num_channels*sizeof(int16_t));
        return;
    }

    if(downsample_step > 1) {
        int pos = 0;
        int i = src_offset;
        for(; i<src_len; i+=downsample_step) {
            memcpy((void*)(dest + pos), 
                   (void*)(src + i*src_num_channels + dest_start_channel),
                   dest_num_channels * sizeof(int16_t));
            pos++;
        }
        src_offset = i-src_len;
    }
}

void CPreprocessing_parted::processing(int16_t* data, int sectionLength, int channelCount) {
    if (data == nullptr || sectionLength <= 0 || channelCount <= 0 || channelCount < m_channel_count_0 + m_channel_count_1) {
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

    std::cout << "CPreprocessing_parted::processing: g_parted_data_queue.size() = " 
              << g_parted_data_queue.size() << std::endl;

    size_t tail = 0;
    if(false == g_parted_data_queue.getTail(tail)) {
        std::cout << "Error: parted data queue is full" << std::endl;
        exit(0);
    }
    gLogVerbose << "CPreprocessing_parted::processing: tail = " << tail << std::endl;

    channel_data_t src(data, sectionLength, channelCount);
    parted_data_t& dual_data = g_parted_data_queue.getElement(tail);


    // 对于第一部分通道，先采样、选通道
    dual_data.channel_data_ptr[0]->selectively_copy_from(src,
                    m_start_channel_0, m_channel_count_0, m_offset_0, m_downsample_step_0);
    // dual_data.channel_data_ptr[0]->selectively_copy_from_opt_4(src,
    //                 m_start_channel_0, m_channel_count_0, m_offset_0, m_downsample_step_0);

    // 对于第二部分通道，先采样、选通道
    // dual_data.channel_data_ptr[1]->selectively_copy_from(src,
    //                 m_start_channel_1, m_channel_count_1, m_offset_1, m_downsample_step_1);
    dual_data.channel_data_ptr[1]->selectively_copy_from_opt_16(src,
                    m_start_channel_1, m_channel_count_1, m_offset_1, m_downsample_step_1);


    g_parted_data_queue.updateTail();


    
}


int32_t CPreprocessing_parted::process_2() {

    return process2_impl();
}

int32_t CPreprocessing_parted::process2_impl() {
    size_t head = 0;
    if(g_parted_data_queue.getHead(head) == false) {
        return 0;
    }
    gLogVerbose << "CPreprocessing_parted::process2_impl: head = " << head << std::endl;
    auto& parted_data = g_parted_data_queue.getElement(head);
    
    // persistence
    if(CConfigManager::getInstance().persistence_config.enabled) {
        m_channelFile_0.write((void*)parted_data.channel_data_ptr[0]->buffer_, 
            parted_data.channel_data_ptr[0]->length_*parted_data.channel_data_ptr[0]->num_channels_*sizeof(int16_t));

        m_channelFile_1.write((void*)parted_data.channel_data_ptr[1]->buffer_, 
            parted_data.channel_data_ptr[1]->length_*parted_data.channel_data_ptr[1]->num_channels_*sizeof(int16_t));
        parted_data.clear();
    }
    
    if (CConfigManager::getInstance().preprocessing_parted_config.measurement_config.enabled){
        m_pCudaProcessor->process(parted_data.channel_data_ptr[1]->buffer_);
        float* h_fft_magnitude = m_pCudaProcessor->get_output_pointer();
        int len = m_pCudaProcessor->get_output_len();
        int baseband_start = m_pCudaProcessor->getBaseBandStartIdx();
        int baseband_len = m_pCudaProcessor->getBaseBandLen();
        // for(int i = 0; i < baseband_len; i++) {
        //     std::cout << h_fft_magnitude[baseband_start + i] << " ";
        // }
        // std::cout << std::endl;
    }
    
    // // downsample
    // if(m_report_downsample_step == 1) { //直接拷贝
    //     memcpy((void*)(m_Buffer), 
    //             (void*)(dual_data.buffer_),
    //             dual_data.length_*dual_data.num_channels_*sizeof(int16_t));
    //     m_Buffer_offset = dual_data.length_;
    // }
    // else if(m_report_downsample_step > 1) {
    //     int i = m_report_downsample_offset;
    //     for (; i < dual_data.length_; i += m_report_downsample_step) {
    //         memcpy((void*)(m_Buffer + m_Buffer_offset), 
    //             (void*)(dual_data.buffer_ + i*dual_data.num_channels_), 
    //             dual_data.num_channels_*sizeof(int16_t));
    //         m_Buffer_offset ++;
    //     }
    //     m_report_downsample_offset = i - dual_data.length_;
    // }
    // else{
    //     std::cout << "Error: m_report_downsample_step = "
    //               << m_report_downsample_step
    //               << " < 0" << std::endl;
    // }
    g_parted_data_queue.updateHead();

    // gLogVerbose << "CPreprocessing_dual::downsample_and_send m_Buffer_offset = " << m_Buffer_offset << std::endl;

    // // 上报上位机
    // if(m_Buffer_offset*num_channels > 4096) {
    //     ByteArray byteArray;
    //     do_packet(byteArray, m_packet_id, m_Buffer, m_Buffer_offset);
    //     gLogVerbose << "CPreprocessing_dual::downsample_and_send m_packet_id = " << m_packet_id 
    //         << ", size = " << byteArray.size() << std::endl;
    //     send(byteArray, m_packet_id, m_udp_client);
    //     m_packet_id += 1;
    //     m_Buffer_offset = 0;
    // }

    return 1;
}


void CPreprocessing_parted::openFile() {
    m_channelFile_0.openFile();
    m_channelFile_1.openFile();
}

void CPreprocessing_parted::setPersistentFilePath() {
    std::stringstream ss;
    ss << "daqyh_sn000000000_" << int(m_realClockRate_0)
       << "_c" <<  m_channel_count_0;
    for (int i = 0; i < m_channel_count_0; i++) {
        int ch = (m_start_channel_0 + i + m_start_channel)%m_effectiveChannelCount;
        int vr = CConfigManager::getInstance().acquire_config.channels_value_range[ch];
        ss << "_" << getMarkFromValueRange(vr);
    }
    ss << "_int16_" << m_timeStampString << ".bin";
    std::string dest_file0 = CConfigManager::getInstance().persistence_config.data_root + ss.str();

    m_channelFile_0.setPersistentFilePath(dest_file0);

    ss.str("");
    ss.clear();
    ss << "daqyh_sn000000000_" << int(m_realClockRate_1)
       << "_c" <<  m_channel_count_1;
    for (int i = 0; i < m_channel_count_1; i++) {
        int ch = (m_start_channel_1 + i + m_start_channel)%m_effectiveChannelCount;
        int vr = CConfigManager::getInstance().acquire_config.channels_value_range[ch];
        ss << "_" << getMarkFromValueRange(vr);
    }
    ss << "_int16_" << m_timeStampString << ".bin";
    std::string dest_file1 = CConfigManager::getInstance().persistence_config.data_root + ss.str();
    m_channelFile_1.setPersistentFilePath(dest_file1);
}

void CPreprocessing_parted::closeFile() {
    m_channelFile_0.closeFile();
    m_channelFile_1.closeFile();
}