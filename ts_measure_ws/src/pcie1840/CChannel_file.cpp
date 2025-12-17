#include "pcie1840/CChannel_file.h"
#include "cmn/utils.h"
#include <chrono>
#include "config/config_manager.h"
#include <filesystem>
using namespace std;

namespace fs = std::filesystem;

CChannelFile::CChannelFile(const std::string& filePath, const int max_size)
:m_FilePath(filePath)
,m_persistentFilePath("")
,m_size(0.0f)
,m_max_size(max_size) {
}

CChannelFile::CChannelFile(const std::string& filePath)
:m_FilePath(filePath)
,m_persistentFilePath("")
,m_size(0.0f)
,m_max_size(0) {
}

CChannelFile::~CChannelFile() {
}
    
void CChannelFile::openFile() {
    m_File.open(m_FilePath.c_str(), std::ios::out | std::ios::binary | std::ios::trunc);
    if (!m_File.is_open()) {
        std::cerr << "无法打开文件!" << std::endl;
        exit(0);
    }
    m_size = 0.0f;
}

bool CChannelFile::closeFile() {
    std::streamoff pos = m_File.tellp();
    bool hasdata = (pos > 0);
    m_File.close();

    std::string newFilePath = m_persistentFilePath + ".part" + std::to_string(m_file_id);

    if(hasdata && newFilePath != m_FilePath) {
        if(true == moveFileCrossFS(m_FilePath.c_str(), newFilePath.c_str())) {
            std::cout << "Save data to " << newFilePath << std::endl;
            std::string list_file = CConfigManager::getInstance().persistence_config.data_root + "files.txt";
            std::ofstream listFile(list_file.c_str(), std::ios::out | std::ios::app);
            if (!listFile.is_open()){
                std::cout << "Failed to open " << list_file << std::endl;
                exit(0);
            }
            listFile << newFilePath.c_str() << std::endl;
            listFile.close();
        }
        else {
            std::cout << "Failed to save data to " << newFilePath << std::endl;
            exit(0);
        }
    }
    return hasdata;
}

void CChannelFile::write(void* buff, size_t len) {
    if(m_File.is_open()) {
        auto start = std::chrono::steady_clock::now();
        m_File.write(reinterpret_cast<const char*>(buff), len);
        auto end = std::chrono::steady_clock::now();
        std::chrono::duration<double> elapsed = end - start;
        std::cout << "CChannelFile::write(): write " << len \
            << " bytes, spent " << elapsed.count() << " s" << std::endl;

        if(m_max_size > 0) {
            m_size += float(len/(1048576.0f));
            if(m_size > m_max_size) {
                closeFile();
                m_file_id += 1;
                openFile();
            }
        }
    }
}