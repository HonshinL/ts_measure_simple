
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
#include "excution_context.h"

#pragma once


class MultiContextsEngine
{
public:
    MultiContextsEngine(const std::string& engineFilename, int32_t contexts_num);
    void dummy_infer();
    // std::vector<nvinfer1::Dims> get_input_dims();
    bool IsEngineInitialized();
    std::vector<float*> GetInputsBuffer();
    std::vector<float*> GetOutputsBuffer();
    ~MultiContextsEngine();
private:
    std::string mEngineFilename;                    //!< Filename of the serialized engine.

    std::vector<nvinfer1::Dims> mInputDims;                      //!< The dimensions of the input to the network.

    std::unique_ptr<nvinfer1::IRuntime> mRuntime;   //!< The TensorRT runtime used to run the network
    std::unique_ptr<nvinfer1::ICudaEngine> mEngine; //!< The TensorRT engine used to run the network
    cudaStream_t mDummy_stream;
    bool mEngine_initialized{ false };
    int32_t mNbContexts{ 1 };

    std::vector<std::unique_ptr<ExcutionContext>> mContexts;

public:
    bool init_engine();
    bool infer(int context_id);
    std::vector<nvinfer1::Dims> get_input_dims(int context_id);
    std::vector<nvinfer1::Dims> get_output_dims(int context_id);
    std::vector<float*> GetInputsBuffer(int context_id);
    std::vector<float*> GetOutputsBuffer(int context_id);

    bool getInputBuffers(std::vector<float*>& bufferVec);
    bool getOutputBuffers(std::vector<float*>& bufferVec);
    bool getBuffers(std::vector<float*>& inputBufferVec, std::vector<float*>& outputBufferVec);

};

