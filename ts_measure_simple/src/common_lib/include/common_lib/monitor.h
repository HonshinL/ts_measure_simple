#ifndef __MONITOR_H__
#define __MONITOR_H__

#include <iostream>
#include <vector>
#include <cstdint>  // 包含uint8_t等类型
#include <cstring>  // 包含memcpy

bool isLittleEndian();

// 定义字节数组类型（使用vector<uint8_t>模拟bytearray）
using ByteArray = std::vector<uint8_t>;

// // 向字节数组写入任意类型的数据
// template <typename T>
// void writeToByteArray(ByteArray& byteArray, const T& data) {
//     const uint8_t* dataPtr = reinterpret_cast<const uint8_t*>(&data);
//     byteArray.insert(byteArray.end(), dataPtr, dataPtr + sizeof(T));
// }

// 以大端字节序写入16位无符号整数
void writeUint8(ByteArray& byteArray, uint8_t value);

// 以大端字节序写入16位无符号整数
void writeUint16BE(ByteArray& byteArray, uint16_t value);

// 以大端字节序写入32位无符号整数
void writeUint32BE(ByteArray& byteArray, uint32_t value);

// 以大端字节序写入32位浮点数
void writeFloat32BE(ByteArray& byteArray, float value);

#endif //__MONITOR_H__