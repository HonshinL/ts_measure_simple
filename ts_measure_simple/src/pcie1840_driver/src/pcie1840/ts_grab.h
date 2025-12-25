#ifndef __TS_GRAB_H__
#define __TS_GRAB_H__

#include <vector>
#include <atomic>
#include "compatibility.h"
#include "bdaqctrl.h"
#include <opencv2/opencv.hpp>
#include <opencv2/core/core.hpp>
#include <opencv2/imgproc/imgproc.hpp>

#define       NUMBER_SECTIONS     100

using namespace Automation::BDaq;

struct RingBuffers{
    // int32_t head = 0; // 标记队列头，当前正在写的内存块，当一个节点写完成后，更新。如果
    std::atomic<int32_t> head = 0; // 标记队列头，当前正在写的内存块，当一个节点写完成后，更新。如果
    int32_t head_pos = 0; // 标记正在写的内存的位置
    std::atomic<int32_t> tail = -1;   // 标记队列尾，当前正在推理的内存块，推理完成后，更新。更新条件是g_vec_tail + 1 != g_vec_head
    bool    tail_infered = true; //标记g_vec_tail块是否已经推理了
    // g_vec_header == g_vec_header
    std::vector<float*> buffers;
};

struct stTransferParam {
   uint channel_count;
   uint effective_channel_count;
   int packetLength;
   RingBuffers* pRingBuffers;
   std::ofstream* binfile;
};

// bool InitGrab(WaveformAiCtrl *wfAiCtrl, int32_t channelCount, double convClockRate, int32_t sectionLength, int32_t sectionCount, RingBuffers& ringBuff);
bool InitGrab(WaveformAiCtrl *wfAiCtrl, int32_t effective_channel_count, double convClockRate, int32_t sectionLength, int32_t sectionCount, 
   RingBuffers& ringBuff, void (*func_request_exit)(), std::ofstream& binfile);
void StopGrab(WaveformAiCtrl *wfAiCtrl);
void ReleaseGrab(WaveformAiCtrl *wfAiCtrl);

#endif //__TS_GRAB_H__