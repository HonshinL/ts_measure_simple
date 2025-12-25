#ifndef __CCHANNEL_FILE_H__
#define __CCHANNEL_FILE_H__

#include <iostream>
#include <fstream>
#include <string>

using namespace std;

class CChannelFile {
public:
    CChannelFile() = delete;
    CChannelFile(const std::string& filePath);
    CChannelFile(const std::string& filePath, const int max_size);
    ~CChannelFile();
    
    void openFile();
    bool closeFile();
    void setPersistentFilePath(const std::string& filePath) {
        m_persistentFilePath = filePath;
        m_file_id = 0;
    }

    void write(void* buff, size_t len);

private:
    std::ofstream m_File;
    std::string   m_FilePath {""};
    std::string   m_persistentFilePath {""};
    int32_t       m_file_id {0};
    double        m_size {0.0f}; // 当前文件大小，单位Mbytes
    int32_t       m_max_size {10240}; // 最大文件大小，单位Mbytes, 0的时候，表示是不限制大小
};


#endif // __CHANNEL_FILE_H__