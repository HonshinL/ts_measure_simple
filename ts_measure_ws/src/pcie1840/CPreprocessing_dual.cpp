#include "pcie1840/CPreprocessing_dual.h"
#include <cmath>
#include <stdexcept>
#include "config/config_manager.h"
#include "pcie1840/advancetech_device.h"

dual_data_queue_t g_dual_data_queue;

CPreprocessing_dual::CPreprocessing_dual(const std::string& root_dir)
:m_channelFile(root_dir+"/current.bin", CConfigManager::getInstance().persistence_config.channel_file_max_size)
{
    // 配置的通道数量，就是实际需要的数量
    if (CConfigManager::getInstance().acquire_config.channel_count != 
        CConfigManager::getInstance().preprocessing_dual_config.channel_count) {
            std::cout << "Error: channel count is not 4" << std::endl;
    }
    m_configChannelCount = CConfigManager::getInstance().acquire_config.channel_count;
    // 实际采集的通道数量，限于采集卡特性，其实有些是没有用的
    m_effectiveChannelCount = CConfigManager::getInstance().acquire_config.effective_channel_count;

    m_sectionLength = CConfigManager::getInstance().acquire_config.section_length;
    m_downsample_step = CConfigManager::getInstance().preprocessing_dual_config.downsample_step;        // 下采样步长，限于采集卡特性，有些采样是达不到的

    // 上报上位机采样
    m_report_downsample_step = CConfigManager::getInstance().preprocessing_dual_config.report_data_downsample_step;

    // 初始化队列
    for (int i=0; i < g_dual_data_queue.capacity(); i++) {
        channel_data_t channel_data(m_sectionLength, 2);
        g_dual_data_queue.getVector().push_back(std::move(channel_data));
    }

    initialize_udp();

    reset();
}

CPreprocessing_dual::~CPreprocessing_dual() {
    if(m_Buffer != NULL) {
        delete [] m_Buffer;
        m_Buffer = NULL;
    }
}

void CPreprocessing_dual::reset() {
    if(m_Buffer != NULL) {
        delete [] m_Buffer;
        m_Buffer = NULL;
    }

    m_Buffer = new int16_t[m_configChannelCount * m_sectionLength];
    m_Buffer_offset = 0;
    m_effectiveChannelCount = CConfigManager::getInstance().acquire_config.effective_channel_count;
    m_realClockRate = CConfigManager::getInstance().acquire_config.effective_clock_rate / m_downsample_step;

    m_report_downsample_offset = 0;
    m_hasDataArrived = false;

    m_packet_id = 0;
}

bool CPreprocessing_dual::queue_empty() {
    return g_dual_data_queue.empty();
}

void CPreprocessing_dual::processing(int16_t* data, int sectionLength, int channelCount) {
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
    if(false == g_dual_data_queue.getTail(tail)) {
        std::cout << "Error: dual data queue is full" << std::endl;
        exit(0);
    }
    gLogVerbose << "CPreprocessing_dual::processing: tail = " << tail << std::endl;
    
    channel_data_t& dual_data = g_dual_data_queue.getElement(tail);

    // 采样、选通道
    int pos = 0;
    int i = m_offset;
    for (; i<sectionLength; i+=m_downsample_step) {
        dual_data.buffer_[dual_data.num_channels_*pos + 0] = (uint16_t(data[i*m_effectiveChannelCount + 0])>>1) + (uint16_t(data[i*m_effectiveChannelCount + 1])>>1);
        // dual_data.data_[num_chans*pos + 0] = data[i*m_effectiveChannelCount + 0];
        // std::cout << uint16_t(data[i*m_effectiveChannelCount + 0]) << " + "
        //           << uint16_t(data[i*m_effectiveChannelCount + 1]) << " = "
        //           << uint16_t(dual_data.data_[pos]) << std::endl;
        dual_data.buffer_[dual_data.num_channels_*pos + 1] = (uint16_t(data[i*m_effectiveChannelCount + 2])>>1) + (uint16_t(data[i*m_effectiveChannelCount + 3])>>1);
        pos += 1; 
    }
    dual_data.length_ = pos;
    m_offset = i - sectionLength;
    
    g_dual_data_queue.updateTail();
}

int32_t CPreprocessing_dual::process_2() {
    return downsample_and_send();
}

void do_packet(ByteArray& byteArray, uint32_t packet_id, int16_t* data, uint32_t dataLen) {
    // 1. 写入头标记  2字节
    uint16_t c_frame_header = 0xEEEE;
#if LOCAL_IS_BIG_ENDIAN
    writeToByteArray(byteArray, c_frame_header);
#else
    writeUint16BE(byteArray, c_frame_header);
#endif
        
    // 2. 写入包类型
    uint16_t packet_type = 101;
#if LOCAL_IS_BIG_ENDIAN
    writeToByteArray(byteArray, packet_type);
#else
    writeUint16BE(byteArray, packet_type);
#endif

    // 3. 写入帧号
#if LOCAL_IS_BIG_ENDIAN
    writeToByteArray(byteArray, packet_id);
#else
    writeUint32BE(byteArray, packet_id);
#endif

    // 4.写入数据
#if LOCAL_IS_BIG_ENDIAN
    writeToByteArray(byteArray, dataLen);
#else
    writeUint32BE(byteArray, dataLen);
#endif

    // 5.写入数据
    for (int i = 0; i < dataLen; i++) {
#if LOCAL_IS_BIG_ENDIAN
        writeToByteArray(byteArray, data[i]);
#else
        // std::cout << (uint16_t)data[i] << " = " << ((data[i]^((int16_t)(1<<15))))*(20.0f/65536.0f) << std::endl;
        writeUint16BE(byteArray, data[i]);
        // int16_t v = 0;
        // *((int8_t*)&v) = byteArray[byteArray.size() - 1];
        // *(((int8_t*)&v) + 1) = byteArray[byteArray.size() - 2];
        // std::cout << (uint16_t)v << " = " << ((v^((int16_t)(1<<15))))*(20.0f/65536.0f) << std::endl;
#endif
    }
    
    // 6.结束标记
    uint16_t c_frame_tail = 0xFFFF;
#if LOCAL_IS_BIG_ENDIAN
    writeToByteArray(byteArray, c_frame_tail);
#else
    writeUint16BE(byteArray, c_frame_tail);
#endif 

}
    
#pragma pack(1)
struct udp_head {
    uint16  packet_type; // 包类型  2 byte
    uint32  packet_index;       // 包序号    4 bytes
    uint32  chunk_index;      //  分包序号，范围0到N-1。占4 bytes
    uint32  chunk_count;      // 分包数量，N，占4 bytes
};
#pragma pack()

void send(ByteArray& byteArray, uint32_t packet_index, UdpClient& udp_client) {
    // 上报数据

    // 计算chunk数量
    udp_head uhead;
    uhead.packet_type = 101;
    uhead.packet_index = packet_index;
    int chunk_head_size = sizeof(udp_head);
    int mtu = 1400;
    int chunk_data_size = mtu - chunk_head_size;
    uhead.chunk_count = (byteArray.size() + chunk_data_size - 1)/(chunk_data_size);

    // 打包并发送
    ByteArray data;
    data.reserve(1400);
#if LOCAL_IS_BIG_ENDIAN
    memcpy(data, (char*)(&uhead.packet_type), 2);
    memcpy(data, (char*)(&uhead.packet_index), 4);
    memcpy(data+4, (char*)(&uhead.chunk_index ), 4);
    memcpy(data+8, (char*)(&uhead.chunk_count), 4);
#else
    writeUint16BE(data, uhead.packet_type);
    writeUint32BE(data, uhead.packet_index);
    writeUint32BE(data, uhead.chunk_index);
    writeUint32BE(data, uhead.chunk_count);
#endif
    
    for (uint chunkId = 0; chunkId < uhead.chunk_count; chunkId++) {
        uint8_t* ptr = data.data();
        uint32_t offset = offsetof(udp_head, chunk_index);
        // memcpy((char*)(ptr + offsetof(udp_head, chunk_index)), (char*)(&chunkId), 4);
        for (int i = 0; i < 4; i++) {
            memcpy((char*)(ptr + offset + i), (char*)(&chunkId) + 3 - i, 1);
        }

        int data_size = (chunkId + 1) * chunk_data_size <= byteArray.size() ? \
            chunk_data_size : byteArray.size() - chunkId * chunk_data_size;
        memcpy(ptr+chunk_head_size, byteArray.data() + chunkId * chunk_data_size, data_size);


        int sent = udp_client.send((const char*)(data.data()), data_size + chunk_head_size);
        if (sent < 0) {
            std::cout << "发送失败" << std::endl;
        }
        else{
            gLogVerbose << "send " << sent << " bytes" << std::endl;
        }
    }
    // std::cout << "packetID = " << packetID << std::endl;
}

void CPreprocessing_dual::initialize_udp() {
    if(false == m_udp_client.init(CConfigManager::getInstance().LWRmonitor_config.ip, 
            CConfigManager::getInstance().LWRmonitor_config.port)) {
        std::cout << "Error: CPreprocessing_dual::initialize_udp failed" << std::endl;
        exit(0);
    }
}

int32_t CPreprocessing_dual::downsample_and_send() {
    size_t head = 0;
    if(g_dual_data_queue.getHead(head) == false) {
        return 0;
    }
    gLogVerbose << "CPreprocessing_dual::downsample_and_send: head = " << head << std::endl;
    auto& dual_data = g_dual_data_queue.getElement(head);
    int num_channels = dual_data.num_channels_;

    // persistence
    if(CConfigManager::getInstance().persistence_config.enabled) {
        m_channelFile.write(reinterpret_cast<void*>(dual_data.buffer_), 
            dual_data.length_*dual_data.num_channels_ *sizeof(int16_t));
        dual_data.clear();
    }

    // downsample
    if(m_report_downsample_step == 1) { //直接拷贝
        memcpy((void*)(m_Buffer), 
                (void*)(dual_data.buffer_),
                dual_data.length_*dual_data.num_channels_*sizeof(int16_t));
        m_Buffer_offset = dual_data.length_;
    }
    else if(m_report_downsample_step > 1) {
        int i = m_report_downsample_offset;
        for (; i < dual_data.length_; i += m_report_downsample_step) {
            memcpy((void*)(m_Buffer + m_Buffer_offset), 
                (void*)(dual_data.buffer_ + i*dual_data.num_channels_), 
                dual_data.num_channels_*sizeof(int16_t));
            m_Buffer_offset ++;
        }
        m_report_downsample_offset = i - dual_data.length_;
    }
    else{
        std::cout << "Error: m_report_downsample_step = "
                  << m_report_downsample_step
                  << " < 0" << std::endl;
    }
    g_dual_data_queue.updateHead();

    gLogVerbose << "CPreprocessing_dual::downsample_and_send m_Buffer_offset = " << m_Buffer_offset << std::endl;

    // 上报上位机
    if(m_Buffer_offset*num_channels > 4096) {
        ByteArray byteArray;
        do_packet(byteArray, m_packet_id, m_Buffer, m_Buffer_offset);
        gLogVerbose << "CPreprocessing_dual::downsample_and_send m_packet_id = " << m_packet_id 
            << ", size = " << byteArray.size() << std::endl;
        send(byteArray, m_packet_id, m_udp_client);
        m_packet_id += 1;
        m_Buffer_offset = 0;
    }

    return 1;
}

void CPreprocessing_dual::openFile() {
    m_channelFile.openFile();
}


void CPreprocessing_dual::setPersistentFilePath() {
    std::stringstream ss;
    // ss << std::fixed;
    ss << "daqyh_sn000000000_" << int(m_realClockRate)
       << "_c" <<  2; // 这种情况只有两个通道的数据
    for (int i = m_start_channel; i < m_start_channel + m_configChannelCount; i+=2) {
        int ch = (i + m_start_channel)%m_effectiveChannelCount;
        int vr = CConfigManager::getInstance().acquire_config.channels_value_range[ch];
        ss << "_" << getMarkFromValueRange(vr);
    }
    ss << "_int16_" << m_timeStampString << ".bin";
    std::string dest_file = CConfigManager::getInstance().persistence_config.data_root + ss.str();

    m_channelFile.setPersistentFilePath(dest_file);
}

void CPreprocessing_dual::closeFile() {
    m_channelFile.closeFile();
}