
#include <cassert>
#include <cfloat>
#include <fstream>
#include <iostream>
#include <memory>
#include <sstream>

#include <cuda_runtime_api.h>
#include <cuda_runtime.h>
#include <cudnn.h>
#include <NvInfer.h>

#include <chrono>
#include <thread>
#include <map>
#include <vector>


#pragma once


class ModelEngine
{
public:
    ModelEngine(const std::string& engineFilename);
    bool infer();
    void dummy_infer();
    bool init_engine();
    void free_cuda_memeory();
    std::vector<nvinfer1::Dims> get_input_dims();
    bool IsEngineInitialized();
    std::vector<float*> GetInputsBuffer();
    std::vector<float*> GetOutputsBuffer();
    ~ModelEngine();
private:
    std::string mEngineFilename;                    //!< Filename of the serialized engine.

    std::vector<nvinfer1::Dims> mInputDims;                      //!< The dimensions of the input to the network.

    std::unique_ptr<nvinfer1::IRuntime> mRuntime;   //!< The TensorRT runtime used to run the network
    std::unique_ptr<nvinfer1::ICudaEngine> mEngine; //!< The TensorRT engine used to run the network
    std::unique_ptr<nvinfer1::IExecutionContext> mContext; //!< The TensorRT context used to run the network
    cudaGraphExec_t mGraphExec;
    cudaGraph_t mGraph;
    cudaStream_t mStream;
    cudaStream_t mDummy_stream;
    std::vector<float*> mOutputs_buffer;
    std::vector<float*> mInputs_buffer;
    float* mInput_buffer;
    bool mEngine_initialized{ false };
};

