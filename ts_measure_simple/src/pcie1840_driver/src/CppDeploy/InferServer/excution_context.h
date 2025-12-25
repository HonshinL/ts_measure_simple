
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

class ExcutionContext {
public:
    ExcutionContext();
    ~ExcutionContext();

    void free_cuda_memory();
    bool init(std::unique_ptr<nvinfer1::ICudaEngine>& pEngine);
    bool infer();
    
    std::vector<nvinfer1::Dims> get_input_dims();
    std::vector<nvinfer1::Dims> get_output_dims();
    std::vector<float*> GetInputsBuffer();
    std::vector<float*> GetOutputsBuffer();
private:
    std::vector<nvinfer1::Dims> mInputDims;                      //!< The dimensions of the input to the network.
    std::vector<nvinfer1::Dims> mOutputDims;                      //!< The dimensions of the input to the network.
    std::unique_ptr<nvinfer1::IExecutionContext> mContext;
    cudaGraphExec_t mGraphExec;
    cudaGraph_t mGraph;
    cudaStream_t mStream;
    float* mInput_buffer;
    std::vector<float*> mOutputs_buffer;
    std::vector<float*> mInputs_buffer;
    bool misInitialized{false};
};

