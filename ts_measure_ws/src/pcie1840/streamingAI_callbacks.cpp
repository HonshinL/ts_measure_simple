#include "pcie1840/streamingAI.h"

void BDAQCALL CStreamingAI::OnDataReadyEvent(void * sender, BfdAiEventArgs * args, void *userParam)
{
    // printf("CStreamingAI::OnDataReadyEvent\n");
    CStreamingAI* ai = static_cast<CStreamingAI*>(userParam);
    ai->processData(args->Count);
}

//The function is used to deal with 'OverRun' Event.
void BDAQCALL CStreamingAI::OnOverRunEvent(void * sender, BfdAiEventArgs * args, void *userParam)
{
   printf("Streaming AI Overrun: offset = %d, count = %d\n", args->Offset, args->Count);
   exit(0);
}
//The function is used to deal with 'CacheOverflow' Event.
void BDAQCALL CStreamingAI::OnCacheOverflowEvent(void * sender, BfdAiEventArgs * args, void *userParam)
{
   printf("Streaming AI Cache Overflow: offset = %d, count = %d\n", args->Offset, args->Count);
   exit(0);
}

//The function is used to deal with 'Stopped' Event.
void BDAQCALL CStreamingAI::OnStoppedEvent(void * sender, BfdAiEventArgs * args, void *userParam)
{
    // printf("CStreamingAI::OnStoppedEvent\n");
    CStreamingAI* ai = static_cast<CStreamingAI*>(userParam);
    if(args->Count > 0) {
        ai->processData(args->Count);
    }
    ai->m_Acquiring = false;
}