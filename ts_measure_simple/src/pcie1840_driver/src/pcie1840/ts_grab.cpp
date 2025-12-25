/*******************************************************************************
Copyright (c) 1983-2016 Advantech Co., Ltd.
********************************************************************************
THIS IS AN UNPUBLISHED WORK CONTAINING CONFIDENTIAL AND PROPRIETARY INFORMATION
WHICH IS THE PROPERTY OF ADVANTECH CORP., ANY DISCLOSURE, USE, OR REPRODUCTION,
WITHOUT WRITTEN AUTHORIZATION FROM ADVANTECH CORP., IS STRICTLY PROHIBITED. 

================================================================================
REVISION HISTORY
--------------------------------------------------------------------------------
$Log:  $
--------------------------------------------------------------------------------
$NoKeywords:  $
*/
/******************************************************************************
*
* Windows Example:
*    StreamingAI.cpp
*
* Example Category:
*    AI
*
* Description:
*    This example demonstrates how to use Streaming AI function.
*
* Instructions for Running:
*    1. Set the 'deviceDescription' which can get from system device manager for opening the device. 
*     2. Set the 'profilePath' to save the profile path of being initialized device. 
*    3. Set the 'startChannel' as the first channel for scan analog samples  
*    4. Set the 'channelCount' to decide how many sequential channels to scan analog samples.
*    5. Set the 'sectionLength' as the length of data section for Buffered AI.
*     6. Set the 'sectionCount' as the count of data section for Buffered AI.
*
* I/O Connections Overview:
*    Please refer to your hardware reference manual.
*
******************************************************************************/
#include <stdlib.h>
#include <stdio.h>
#include <time.h>
#include <signal.h>
#include <fstream>
#include <iostream>
#include <chrono>
#include "../ts_grab_infer_config_manager.hpp"
// #include <cuda.h>
// #include <cuda_runtime_api.h>
#include "ts_grab.h"

// using namespace Automation::BDaq;
//-----------------------------------------------------------------------------------
// Configure the following parameters before running the demo
//-----------------------------------------------------------------------------------
// #define       deviceDescription  L"PCIE-1840L,BID#0"
// #define       deviceDescription  L"PCIE-1840,BID#0"
#define       WRITE_BIN  0
// const wchar_t* profilePath = L"../../profile/DemoDevice.xml";

//const int32   sectionLength = 1000000;
//const int32   sectionLength = 10000;
//const double  convClockRate = 10000.0;

// const int32   startChannel = 0;
//const int32   channelCount = 4;
// int32   channelCount = 1;
// const int32   sectionCount = 0;   

// user buffer size should be equal or greater than raw data buffer length, because data ready count
// is equal or more than smallest section of raw data buffer and up to raw data buffer length.
// users can set 'USER_BUFFER_SIZE' according to demand.
//#define       USER_BUFFER_SIZE   (channelCount * sectionLength)
#define       CHANNLE_COUNT_MAX   4
#define       SECTION_LENGTH_MAX   1000000
#define       USER_BUFFER_SIZE   (CHANNLE_COUNT_MAX * SECTION_LENGTH_MAX)
#define DATATYPE int16_t
DATATYPE      userDataBuffer[USER_BUFFER_SIZE]; 
DATATYPE      buffer[USER_BUFFER_SIZE/2];
uint32        userDataBuffer_pos = 0;

void          **sCUDASectionBuffs=NULL;                      /* frame buffs on GPU */

// -- For Debug Only -- BEGIN --
// typedef uint64_t uint64;
// #define uint64_t uint64_t
uint64_t       prevEventTime = 0;   // EPOCH time in ns, since 1970/1/1 00:00:00
uint32         eventCount    = 0;

#define DO_PRINT  1

// TRIGGER
// Set trigger parameters
TriggerAction triggerAction = DelayToStart;
// ActiveSignal  triggerEdge = RisingEdge;
ActiveSignal  triggerEdge = FallingEdge;
int           triggerDelayCount = 0;
double        triggerLevel = 5.0;

//for trigger1 parameters
TriggerAction trigger1Action = DelayToStop;
ActiveSignal  trigger1Edge = RisingEdge;
// ActiveSignal  trigger1Edge = FallingEdge;
int           trigger1DelayCount = 0;
double        trigger1Level = 5.0;

stTransferParam stPara;

inline void waitAnyKey()
{
   do{SLEEP(1);} while(!kbhit());
}

// EPOCH time in ns
uint64_t getTimestamp()
{
#if defined(_WIN32) || defined(WIN32)
#  define EPOCH_SYSTIME_US              0x295E9648864000ULL
#  define SYSTIME_TO_EPOCH_US(sys_time) ((sys_time) / 10 - EPOCH_SYSTIME_US)

   uint64_t sys_time = 0;
   GetSystemTimeAsFileTime((FILETIME*)&sys_time);
   return SYSTIME_TO_EPOCH_US(sys_time) * 1000;
#else
   timespec tm;
   clock_gettime(CLOCK_MONOTONIC, &tm);
   //clock_gettime(CLOCK_REALTIME, &tm);
   return uint64_t(tm.tv_sec) * 1000 * 1000 * 1000 + tm.tv_nsec;
#endif
}

// -- For Debug Only -- END ----


// This function is used to deal with 'DataReady' Event. 
// Notice:
// 1.It is not recommended to process or print too much information in this function,
// which can easily cause event blockage.
// 2.In theory, the amount of data argsCount returned by a DataReady should be equal to sectionLen * channelCount.
// However, in reality, when the dataReady callback function is executed is also affected by system load,
// so it cannot be guaranteed that the amount of data argsCount in each DataReady is equal to sectionLen * channelCount.


void BDAQCALL OnDataReadyEvent(void * sender, BfdAiEventArgs * args, void *userParam)
{
   WaveformAiCtrl * wfAiCtrl = (WaveformAiCtrl *)sender;
   int32 rest     = args->Count;
   int32 returned = 0;
   int32 total    = 0;
   stTransferParam *pSt = (stTransferParam*)userParam;
   uint32 packetLength = pSt->packetLength * pSt->channel_count;
   uint32 channel_count = pSt->channel_count;
   RingBuffers* pRingBuffers = pSt->pRingBuffers;
   std::ofstream* binfile = pSt->binfile;
   int effective_channel_count = pSt->effective_channel_count;
   int frame_length = pSt->packetLength;

#if DO_PRINT
   printf("begin transfering rest = %d, packetlength = %d\n", rest, packetLength);
#endif

   // Get timestamp of current event
   // uint64_t eventTime = getTimestamp();

   // Check data size
   if (rest % channel_count != 0)  {
      printf("data error: rest is not multiple of channels\n");
      exit(1);
   }

   // auto start = std::chrono::steady_clock::now();
   // get data and save to userDataBuffer


   while(rest > 0 && rest+userDataBuffer_pos >= packetLength) {
      // 1. 获取一帧数据
      int32_t wanted = packetLength - userDataBuffer_pos;
      int32_t returned = 0;
      ErrorCode ret = wfAiCtrl->GetData(wanted, (DATATYPE*)(userDataBuffer+userDataBuffer_pos), 0, &returned);
      if (ret != Success) {
         std::cout << 
         printf("Error [0X%X] occurs, and program exit\n", ret);
         exit(1);
      }
      rest -= returned;
      total += returned;
      userDataBuffer_pos += returned;
      userDataBuffer_pos = userDataBuffer_pos%packetLength;

      // 2.选择通道
      int buffer_i = 0;
      for(int j=0; j<frame_length; j++) {
         for (int k=0; k<effective_channel_count; k++) {
            buffer[buffer_i] = userDataBuffer[j*channel_count + k];
            buffer_i += 1;
         }
      }

      // 3.缓存内的数据写入bin文件
      if(buffer_i > 0) {
         if(binfile->is_open()) {
            binfile->write(reinterpret_cast<const char*>(buffer), buffer_i*sizeof(DATATYPE));
         }
      }

      // 4.将int16转换为f32，并拷贝到缓存队列
      int nrows = CConfigManager::getInstance().model_input_length;
      int ncols = CConfigManager::getInstance().model_input_num_chennels;
#if 0
      // std::cout << "buffer[0] = " << buffer[0] << std::endl; 
      int16_t raw = buffer[0];
      // std::cout << "raw = " << raw << std::endl;
      int16_t raw_tran = raw ^ (1<<15);
      // std::cout << "raw_tran = " << raw_tran << std::endl;
      float f = raw_tran*20.0/65536.0;
      // std::cout << "f = " << f << std::endl;
#endif

      cv::Mat mat16S(nrows, ncols, CV_16SC1, buffer, 0);
      // std::cout << "mat16S[0][0] = " << mat16S.at<int16_t>(0, 0) << std::endl;
      int16_t mask = 0x8000;
      cv::Mat mat_mask;
      bitwise_xor(mat16S, mask, mat_mask);
      // std::cout << "mat_mask[0][0] = " << mat_mask.at<int16_t>(0, 0) << std::endl;
      cv::Mat mat32F;
      mat_mask.convertTo(mat32F, CV_32FC1);
      // std::cout << "mat32F[0][0] = " << mat32F.at<float>(0, 0) << std::endl;
      float scalar = 20.0/65536.0;
      mat32F = mat32F * scalar;
      // std::cout << "mat32F[0][0] = " << mat32F.at<float>(0, 0) << std::endl;
 
      cv::Mat transposed;
      cv::transpose(mat32F, transposed);

      memcpy((float*)pRingBuffers->buffers[pRingBuffers->head], 
            (float*)transposed.ptr<float>(), 
            ncols*nrows*sizeof(float));
      
      pRingBuffers->head = (pRingBuffers->head+1)%NUMBER_SECTIONS;
      if (pRingBuffers->head == pRingBuffers->tail) {
         std::cout << "OnDataReady: RingBuffer error pRingBuffers->head == pRingBuffers->tail == " 
                  << pRingBuffers->tail << std::endl;
         exit(0);
      }
   }

   // 将剩余的不足一帧的数据拷贝到缓存中
   while(rest > 0 && rest+userDataBuffer_pos < packetLength) {
      int32_t wanted = rest;
      int32_t returned = 0;
      ErrorCode ret = wfAiCtrl->GetData(wanted, (DATATYPE*)(userDataBuffer+userDataBuffer_pos), 0, &returned);
      if (ret != Success) {
         std::cout << 
         printf("Error [0X%X] occurs, and program exit\n", ret);
         exit(1);
      }
      rest -= returned;
      total += returned;
      userDataBuffer_pos += returned;
   }
   // auto duration = std::chrono::duration_cast<std::chrono::microseconds>(
   //    std::chrono::steady_clock::now() - start);
   // std::cout << "移动数据: " << duration.count() << " us" << std::endl;

#if DO_PRINT
   std::cout << "userDataBuffer_pos = " << userDataBuffer_pos << std::endl;
#endif

   // Print timestamp
#if 0
   std::cout << "\033[1,1H\033[2K";
   printf("Data Ready#%d, delay: %llu ns, eventTime: %llu ns, read: %d\n", eventCount, eventTime - prevEventTime, eventTime, total);
#endif
   // prevEventTime = eventTime;
}

//The function is used to deal with 'OverRun' Event.
void BDAQCALL OnOverRunEvent(void * sender, BfdAiEventArgs * args, void *userParam)
{
   printf("Streaming AI Overrun: offset = %d, count = %d\n", args->Offset, args->Count);
}
//The function is used to deal with 'CacheOverflow' Event.
void BDAQCALL OnCacheOverflowEvent(void * sender, BfdAiEventArgs * args, void *userParam)
{
   printf(" Streaming AI Cache Overflow: offset = %d, count = %d\n", args->Offset, args->Count);
}

struct stopUserParam {
   void (*stop_acquiring)();
} myStopUserParam;

//The function is used to deal with 'Stopped' Event.
void BDAQCALL OnStoppedEvent(void * sender, BfdAiEventArgs * args, void *userParam)
{
   WaveformAiCtrl *wfAiCtrl = (WaveformAiCtrl *)sender;
   stopUserParam* pStopUserParam = (stopUserParam*)userParam; 
   
   int32 rest     = args->Count;
   int32 returned = 0;
   int32 total    = 0;

   do {
      int32 getDataCount = MinValue(USER_BUFFER_SIZE, rest);
      wfAiCtrl->GetData(getDataCount, userDataBuffer + userDataBuffer_pos, 0, &returned);
      rest  -= returned;
      total += returned;
   } while (rest > 0);

   // printf("Streaming AI Stopped Event get data count is  %d, argsCount is %d\n", total, args->Count); 
   pStopUserParam->stop_acquiring();
}

bool InitGrab(WaveformAiCtrl *wfAiCtrl, int32_t effective_channel_count, double convClockRate, 
   int32_t sectionLength, int32_t sectionCount, 
   RingBuffers& ringBuff, void (*func_stop_acquiring)(), std::ofstream& binfile)
{
   stPara.effective_channel_count = effective_channel_count;
   stPara.packetLength = sectionLength;
   stPara.pRingBuffers = &ringBuff;
   stPara.binfile = &binfile;

   ErrorCode ret = Success;
   // WaveformAiCtrl *wfAiCtrl = NULL;

   // // Step 1: Create a 'WaveformAiCtrl' for buffered AI function.
   // wfAiCtrl = WaveformAiCtrl::Create();

   // Step 2: Set the notification event Handler by which we can known the state of operation effectively.
   // wfAiCtrl->addDataReadyHandler(OnDataReadyEvent, NULL);
   wfAiCtrl->addDataReadyHandler(OnDataReadyEvent, (void*)&stPara);
   wfAiCtrl->addOverrunHandler(OnOverRunEvent, NULL);
   wfAiCtrl->addCacheOverflowHandler(OnCacheOverflowEvent, NULL);

   myStopUserParam.stop_acquiring = func_stop_acquiring;
   wfAiCtrl->addStoppedHandler(OnStoppedEvent, (void*)&myStopUserParam);

   do {
      // Step 3: Select a device by device number or device description and specify the access mode.
      // in this example we use ModeWrite mode so that we can fully control the device, including configuring, sampling, etc.
      // DeviceInformation devInfo(deviceDescription);
      DeviceInformation devInfo(CConfigManager::getInstance().device_description.c_str());
      ret = wfAiCtrl->setSelectedDevice(devInfo);
      CHK_RESULT(ret);

      //ret = wfAiCtrl->LoadProfile(profilePath);//Loads a profile to initialize the device.
      //CHK_RESULT(ret);

      // Trigger
      if (CConfigManager::getInstance().trigger_enabled) {
         if (!(wfAiCtrl->getFeatures()->getTriggerCount() > 1))
         {
            printf("The device does not support this demo\n");
            break;
         }
      }

      // Step 4: Set necessary parameters. 
      Conversion * conversion = wfAiCtrl->getConversion();
      const int32   startChannel = 0;
      ret = conversion->setChannelStart(startChannel);
      CHK_RESULT(ret);
      // std::cout << "effective_channel_count = " << effective_channel_count << std::endl;
      ret = conversion->setChannelCount(effective_channel_count);
      CHK_RESULT(ret);

      ret = conversion->setClockRate(convClockRate);
      CHK_RESULT(ret);

      // std::cout << "\033[7;1H\033[2K";

      Record * record = wfAiCtrl->getRecord();
      ret = record->setSectionCount(sectionCount);//The 0 means setting 'streaming' mode.
      CHK_RESULT(ret);
      ret = record->setSectionLength(sectionLength);
      CHK_RESULT(ret);
      ret = record->setCycles(1);
      CHK_RESULT(ret);

      // 设置通道信号范围
      Array<AiChannel>* channels = wfAiCtrl->getChannels();
      for (int i = 0; i < channels->getLength(); i++) {
         channels->getItem(i).setValueRange(
            (ValueRange)CConfigManager::getInstance().channels_value_range[i]);
         // channels->getItem(i).setSignalType(SingleEnd);
         // std::cout << "channels->getItem(i).getSignalType() =" 
         // <<  channels->getItem(i).getSignalType() << std::endl;
      }

      //Step 5: Trigger parameters setting
      int32 trgCount = wfAiCtrl->getFeatures()->getTriggerCount();
      if (trgCount)
      {
         Trigger* trigger = wfAiCtrl->getTrigger();
         if (CConfigManager::getInstance().trigger_enabled) {
            ret = trigger->setAction(triggerAction);
            CHK_RESULT(ret);
            /******************************************************************************************/
            /*The different kinds of devices have different trigger source. The details see manual.
            /*In this example, we use the PCIE-1810 and set 'SigExtDigClock' as the default trigger source.
            /******************************************************************************************/
            // Array<SignalDrop>*  srcs = wfAiCtrl->getFeatures()->getTriggerSources();
            //int sourceCount = srcs->getLength();//Uncomment this line, user can get the count of supported trigger source.
            // ret = trigger->setSource(srcs->getItem(1));//To PCIE-1810, the 1 means 'SigExtDigClock'.
            ret = trigger->setSource(SigExtDigTrigger0);
            // ret = trigger->setSource(SigAi0);
            CHK_RESULT(ret);
            ret = trigger->setDelayCount(triggerDelayCount) ;
            CHK_RESULT(ret);
            ret = trigger->setEdge(triggerEdge);
            CHK_RESULT(ret);
            ret = trigger->setLevel(triggerLevel);
            // ret = trigger->setLevel(2.0);
            CHK_RESULT(ret);
         }
         else {
            trigger->setSource(SignalNone);
         }
      }

      if (trgCount > 1)
      {
         Trigger* trigger1 = wfAiCtrl->getTrigger1();
         if (CConfigManager::getInstance().trigger_enabled) {
            ret = trigger1->setAction(trigger1Action);
            CHK_RESULT(ret);
            // Array<SignalDrop>*  srcs = wfAiCtrl->getFeatures()->getTrigger1Sources();
            // ret = trigger1->setSource(srcs->getItem(1));
            ret = trigger1->setSource(SigExtDigTrigger1);
            // ret = trigger1->setSource(SigAi0);
            CHK_RESULT(ret);
            ret = trigger1->setDelayCount(trigger1DelayCount) ;
            CHK_RESULT(ret);
            ret = trigger1->setEdge(trigger1Edge);
            // ret = trigger1->setEdge(FallingEdge);
            CHK_RESULT(ret);
            ret = trigger1->setLevel(trigger1Level);
            // ret = trigger1->setLevel(2.0);
            CHK_RESULT(ret);
         }
         else
         {
            trigger1->setSource(SignalNone);
         }
      }

      // Step 5: The operation has been started.
      ret = wfAiCtrl->Prepare();
      CHK_RESULT(ret);
      uint32 bufferSize = wfAiCtrl->getBufferCapacity();
      // getChannelCount()
      // std::cout << "\033[8;1H\033[2K";
      std::cout << "channelCount=" << conversion->getChannelCount() \
                << ", clockRate=" << conversion->getClockRate() \
                << ", sectionlength=" << record->getSectionLength() \
                << ", bufferCapacity=" << bufferSize \
                << std::endl;
      stPara.channel_count = conversion->getChannelCount();

      // Save the startup timestamp
      prevEventTime = getTimestamp();
      ret = wfAiCtrl->Start();
      CHK_RESULT(ret);
   } while(false);
   
   // If something wrong in this execution, print the error code on screen for tracking.
   if (BioFailed(ret)) {
      wchar_t enumString[256];
      AdxEnumToString(L"ErrorCode", (int32)ret, 256, enumString);
      printf("InitGrab: Some error occurred. And the last error code is 0x%X. [%ls]\n", ret, enumString);
      // waitAnyKey();// wait any key to quit!
      return false;
   }

   return true;
}

void StopGrab(WaveformAiCtrl *wfAiCtrl) {
   ErrorCode ret = wfAiCtrl->Stop(); 

   if (BioFailed(ret)) {
      wchar_t enumString[256];
      AdxEnumToString(L"ErrorCode", (int32)ret, 256, enumString);
      printf("StopGrab: Some error occurred. And the last error code is 0x%X. [%ls]\n", ret, enumString);
      // waitAnyKey();// wait any key to quit!
   }
}

void ReleaseGrab(WaveformAiCtrl *wfAiCtrl) {
   //Close device, release any allocated resource.
   wfAiCtrl->Dispose();
}
