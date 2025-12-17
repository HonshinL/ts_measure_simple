//#include <opencv2/opencv.hpp>
//#include <opencv2/core/core.hpp>
//#include <opencv2/imgproc/imgproc.hpp>
#include "multi_context_engine.h"
#include "CppDeploy/common/util.h"
#include "CppDeploy/common/logger.h"
#ifdef _WIN32
#include <windows.h>
#else
#include <pthread.h>
#include <sched.h>
#endif

using sample::gLogError;
using sample::gLogInfo;
using sample::gLogger;

extern void dummy_infer_impl(cudaStream_t& dummy_stream);


MultiContextsEngine::MultiContextsEngine(const std::string& engineFilename, int32_t num_contexts)
    : mEngineFilename(engineFilename)
    , mEngine(nullptr)
    , mNbContexts(num_contexts)
{
    gLogInfo<< "Initialzie MultiContextsEngine" << std::endl;
}

MultiContextsEngine::~MultiContextsEngine()
{
    // this->free_cuda_memeory();
}

bool MultiContextsEngine::IsEngineInitialized()
{
    return mEngine_initialized;
}

std::vector<float*> MultiContextsEngine::GetInputsBuffer(int context_id)
{
    return mContexts[context_id]->GetInputsBuffer();
}

std::vector<float*>  MultiContextsEngine::GetOutputsBuffer(int context_id)
{
    return mContexts[context_id]->GetOutputsBuffer();
}

std::vector<nvinfer1::Dims> MultiContextsEngine::get_input_dims(int context_id)
{
    return mContexts[context_id]->get_input_dims();
}

std::vector<nvinfer1::Dims> MultiContextsEngine::get_output_dims(int context_id)
{
    return mContexts[context_id]->get_output_dims();
}

bool MultiContextsEngine::init_engine() 
{
    if (mNbContexts < 1) {
        gLogError << "number of contexts is less then 1" << std::endl;
        return false;
    }
    // De-serialize engine from file
    std::ifstream engineFile(mEngineFilename, std::ios::binary);
    if (engineFile.fail())
    {
        return false;
    }

    engineFile.seekg(0, std::ifstream::end);
    auto fsize = engineFile.tellg();
    engineFile.seekg(0, std::ifstream::beg);

    std::vector<char> engineData(fsize);
    engineFile.read(engineData.data(), fsize);

    mRuntime.reset(nvinfer1::createInferRuntime(gLogger.getTRTLogger()));
    mEngine.reset(mRuntime->deserializeCudaEngine(engineData.data(), fsize));
    assert(mEngine.get() != nullptr);

    for(int i = 0; i < mNbContexts; ++i) {
        // std::cout << "\033[5;1H\033[2K";
        std::unique_ptr<ExcutionContext> pContext(new ExcutionContext());
        bool ret = pContext->init(mEngine);
        if (!ret) {
            return false;
        }
        mContexts.push_back(std::move(pContext));
    }
    return true;
}

bool MultiContextsEngine::infer(int context_id)
{
    return mContexts[context_id]->infer();
}

void MultiContextsEngine::dummy_infer()
{
    dummy_infer_impl(mDummy_stream);
}

bool MultiContextsEngine::getInputBuffers(std::vector<float*>& bufferVec)
{
    for (int i=0; i<mNbContexts; ++i) {
        bufferVec.push_back(mContexts[i]->GetInputsBuffer().at(0));
    }
    return true;
}

bool MultiContextsEngine::getOutputBuffers(std::vector<float*>& bufferVec)
{
    for (int i=0; i<mNbContexts; ++i) {
        bufferVec.push_back(mContexts[i]->GetOutputsBuffer().at(0));
    }
    return true;
}

bool MultiContextsEngine::getBuffers(std::vector<float*>& inputBufferVec, std::vector<float*>& outputBufferVec) {
    return getInputBuffers(inputBufferVec) && getOutputBuffers(outputBufferVec);
}