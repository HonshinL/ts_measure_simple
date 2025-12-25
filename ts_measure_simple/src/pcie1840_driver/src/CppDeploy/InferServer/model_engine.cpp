
//#include <opencv2/opencv.hpp>
//#include <opencv2/core/core.hpp>
//#include <opencv2/imgproc/imgproc.hpp>
#include "model_engine.h"
#include "../common/util.h"
#include "../common/logger.h"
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

ModelEngine::ModelEngine(const std::string& engineFilename)
    : mEngineFilename(engineFilename)
    , mEngine(nullptr)
{
    gLogInfo<< "Initialzie ModelEngine" << std::endl;
}

std::vector<float*> ModelEngine::GetInputsBuffer()
{
    return mInputs_buffer;
}

std::vector<float*>  ModelEngine::GetOutputsBuffer()
{
    return mOutputs_buffer;
}

std::vector<nvinfer1::Dims> ModelEngine::get_input_dims()
{
    return mInputDims;
}

ModelEngine::~ModelEngine()
{
    this->free_cuda_memeory();
}

bool ModelEngine::IsEngineInitialized()
{
    return mEngine_initialized;
}

bool ModelEngine::init_engine()
{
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

    mContext = std::unique_ptr<nvinfer1::IExecutionContext>(mEngine->createExecutionContext());
    if (!mContext)
    {
        return false;
    }

    float* d1_data{ nullptr };
    float* d2_data{ nullptr };
    cudaError_t err{ cudaErrorInvalidValue };
    std::vector<const char*> input_names;
    std::vector<const char*> output_names;
    for (int32_t i = 0; i < mEngine->getNbIOTensors(); i++) {
        const char* tensorName = mEngine->getIOTensorName(i);
        if (mEngine->getTensorIOMode(tensorName) == nvinfer1::TensorIOMode::kINPUT)
        {
            // std::cout << "Input tensor Name: " << tensorName << std::endl;
            input_names.push_back(tensorName);
        }
        else if (mEngine->getTensorIOMode(tensorName) == nvinfer1::TensorIOMode::kOUTPUT)
        {
            float* output_buffer;
            // std::cout << "Output tensor Name: " << tensorName << std::endl;
            output_names.push_back(tensorName);
        }
    }

    for (const auto& input_name : input_names)
    {
        assert(mEngine->getTensorDataType(input_name) == nvinfer1::DataType::kFLOAT);
        nvinfer1::Dims shape = mEngine->getTensorShape(input_name);
        mContext->setInputShape(input_name, shape);
        mInputDims.push_back(shape);
        size_t input_size = util::getMemorySize(shape, sizeof(float));
        // std::cout << "input_size: " << input_size << std::endl;
        float* buffer{ nullptr };
        err = cudaHostAlloc(&buffer, input_size, cudaHostAllocMapped);
        if (err != cudaSuccess)
        {
            gLogError << "cudaHostAlloc mInput_buffer error: " << err << std::endl;
        }
        //gLogInfo << "input_buffer: " << buffer << std::endl;
        cudaHostGetDevicePointer(&d1_data, buffer, 0);
        mContext->setTensorAddress(input_name, d1_data);
        mInputs_buffer.push_back(buffer);
        //gLogInfo << "d1_data: " << d1_data << std::endl;
    }

    for (const auto& output_name : output_names)
    {
        std::cout << "output_name: " << output_name << std::endl;
        // assert(mEngine->getTensorDataType(output_name) == nvinfer1::DataType::kFLOAT);
        nvinfer1::Dims shape = mEngine->getTensorShape(output_name);
        size_t output_size = util::getMemorySize(shape, sizeof(float));
        // std::cout << "output_size: " << output_size << std::endl;
        float* buffer{ nullptr };
        err = cudaHostAlloc(&buffer, output_size, cudaHostAllocMapped);
        if (err != cudaSuccess)
        {
            gLogError << "cudaHostAlloc mOutput_buffer error:" << err << std::endl;
        }
        cudaHostGetDevicePointer(&d2_data, buffer, 0);
        mContext->setTensorAddress(output_name, d2_data);
        mOutputs_buffer.push_back(buffer);
        //gLogInfo << "d2_data: " << d2_data << std::endl;
    }

    if (cudaStreamCreate(&mStream) != cudaSuccess)
    {
        gLogError << "ERROR: cuda stream creation failed." << std::endl;
        return false;
    }

    if (cudaStreamCreate(&mDummy_stream) != cudaSuccess)
    {
        gLogError << "ERROR: cuda stream creation failed." << std::endl;
        return false;
    }

    // ���� CUDA Graph
    mContext->setEnqueueEmitsProfile(false);
    mContext->setOptimizationProfileAsync(0, mStream);
    // ���� CUDA Graph
    cudaStreamBeginCapture(mStream, cudaStreamCaptureModeGlobal);
    mContext->enqueueV3(mStream);
    cudaStreamEndCapture(mStream, &mGraph);
    cudaGraphInstantiate(&mGraphExec, mGraph, nullptr, nullptr, 0);

    mEngine_initialized = true;
    return true;
}

void ModelEngine::free_cuda_memeory()
{
    cudaGraphDestroy(mGraph);
    cudaGraphExecDestroy(mGraphExec);
    for (const auto& input_buffer : mInputs_buffer) {
        cudaFree(input_buffer);
    }
    for (const auto& output_buffer : mOutputs_buffer) {
        cudaFree(output_buffer);
    }
}

void ModelEngine::dummy_infer()
{
    dummy_infer_impl(mDummy_stream);
}

bool ModelEngine::infer()
{
    if (mEngine_initialized == false)
    {
        gLogError << "ERROR: infer engine is not initialized, please call init_engine() befer infering." << std::endl;
        return false;
    }

    cudaDeviceSynchronize();
    // ִ�� CUDA Graph
    cudaGraphLaunch(mGraphExec, mStream);

    cudaStreamSynchronize(mStream);
    cudaDeviceSynchronize();

    return true;
}
