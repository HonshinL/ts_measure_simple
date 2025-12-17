#include "cmn/monitor.h"

bool isLittleEndian() {
    union {
        uint32_t i;    // 4字节整数
        uint8_t c[4];  // 1字节数组
    } u;

    u.i = 0x01234567;  // 假设存储的十六进制值

    // 小端：低地址存储低位字节（0x67）
    // 大端：低地址存储高位字节（0x01）
    return (u.c[0] == 0x67);
}

// 定义字节数组类型（使用vector<uint8_t>模拟bytearray）
using ByteArray = std::vector<uint8_t>;

// // 向字节数组写入任意类型的数据
// template <typename T>
// void writeToByteArray(ByteArray& byteArray, const T& data) {
//     const uint8_t* dataPtr = reinterpret_cast<const uint8_t*>(&data);
//     byteArray.insert(byteArray.end(), dataPtr, dataPtr + sizeof(T));
// }

// 以大端字节序写入16位无符号整数
void writeUint8(ByteArray& byteArray, uint8_t value) {
    byteArray.push_back(static_cast<uint8_t>(value & 0xFF));         // 低8位
}

// 以大端字节序写入16位无符号整数
void writeUint16BE(ByteArray& byteArray, uint16_t value) {
    byteArray.push_back(static_cast<uint8_t>((value >> 8) & 0xFF));  // 高8位
    byteArray.push_back(static_cast<uint8_t>(value & 0xFF));         // 低8位
}

// 以大端字节序写入32位无符号整数
void writeUint32BE(ByteArray& byteArray, uint32_t value) {
    byteArray.push_back(static_cast<uint8_t>((value >> 24) & 0xFF));
    byteArray.push_back(static_cast<uint8_t>((value >> 16) & 0xFF));
    byteArray.push_back(static_cast<uint8_t>((value >> 8) & 0xFF));
    byteArray.push_back(static_cast<uint8_t>(value & 0xFF));
}

// 以大端字节序写入32位浮点数
void writeFloat32BE(ByteArray& byteArray, float value) {
    // 将浮点数的内存表示转换为32位无符号整数
    uint32_t intVal = *reinterpret_cast<uint32_t*>(&value);
    // 按大端写入
    writeUint32BE(byteArray, intVal);
}