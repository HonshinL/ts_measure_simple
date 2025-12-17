#include "CppDeploy/common/util.h"
#include "CppDeploy/common/logger.h"
#include "excution_context.h"

using sample::gLogError;
using sample::gLogInfo;
using sample::gLogger;


ExcutionContext::ExcutionContext() {
    }

ExcutionContext::~ExcutionContext() {
        this->free_cuda_memory();
    }

std::vector<nvinfer1::Dims> ExcutionContext::get_input_dims()
{
    return mInputDims;
}

std::vector<nvinfer1::Dims> ExcutionContext::get_output_dims()
{
    return mOutputDims;
}

std::vector<float*> ExcutionContext::GetInputsBuffer()
{
    return mInputs_buffer;
}

std::vector<float*>  ExcutionContext::GetOutputsBuffer()
{
    return mOutputs_buffer;
}

void ExcutionContext::free_cuda_memory() {
    cudaGraphDestroy(mGraph);
    cudaGraphExecDestroy(mGraphExec);
    for (const auto& input_buffer : mInputs_buffer) {
        cudaFree(input_buffer);
    }
    for (const auto& output_buffer : mOutputs_buffer) {
        cudaFree(output_buffer);
    }
}

bool ExcutionContext::init(std::unique_ptr<nvinfer1::ICudaEngine>& pEngine) { 
    mContext = std::unique_ptr<nvinfer1::IExecutionContext>(pEngine->createExecutionContext());
    if (!mContext)
    {
        return false;
    }
    float* d1_data{ nullptr };
    float* d2_data{ nullptr };
    cudaError_t err{ cudaErrorInvalidValue };
    std::vector<const char*> input_names;
    std::vector<const char*> output_names;
    for (int32_t i = 0; i < pEngine->getNbIOTensors(); i++) {
        const char* tensorName = pEngine->getIOTensorName(i);
        if (pEngine->getTensorIOMode(tensorName) == nvinfer1::TensorIOMode::kINPUT)
        {
            // std::cout << "Input tensor Name: " << tensorName << std::endl;
            input_names.push_back(tensorName);
        }
        else if (pEngine->getTensorIOMode(tensorName) == nvinfer1::TensorIOMode::kOUTPUT)
        {
            float* output_buffer;
            // std::cout << "Output tensor Name: " << tensorName << std::endl;
            output_names.push_back(tensorName);
        }
    }

    for (const auto& input_name : input_names)
    {
        assert(pEngine->getTensorDataType(input_name) == nvinfer1::DataType::kFLOAT);
        nvinfer1::Dims shape = pEngine->getTensorShape(input_name);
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
        assert(pEngine->getTensorDataType(output_name) == nvinfer1::DataType::kFLOAT);
        nvinfer1::Dims shape = pEngine->getTensorShape(output_name);
        size_t output_size = util::getMemorySize(shape, sizeof(float));
        // std::cout << "output_size: " << output_size << std::endl;
        mOutputDims.push_back(shape);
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

    // ���� CUDA Graph
    mContext->setEnqueueEmitsProfile(false);
    mContext->setOptimizationProfileAsync(0, mStream);
    // ���� CUDA Graph
    cudaStreamBeginCapture(mStream, cudaStreamCaptureModeGlobal);
    mContext->enqueueV3(mStream);
    cudaStreamEndCapture(mStream, &mGraph);
    cudaGraphInstantiate(&mGraphExec, mGraph, nullptr, nullptr, 0);

    misInitialized = true;
    return true;
}

bool ExcutionContext::infer()
{
    if (misInitialized == false)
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

