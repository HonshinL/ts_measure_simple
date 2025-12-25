
#include "anomaly_detection.h"
#include "../common/util.h"
#include "../common/logger.h"

using sample::gLogError;
using sample::gLogInfo;
using sample::gLogger;

AnomalyDetection::~AnomalyDetection()
{
}

AnomalyDetection::AnomalyDetection(const std::string& engineFilename, int32_t feature_num, int32_t chunk_len)
    : mFeature_num(feature_num)
    , mChunk_len(chunk_len)
    , mEngine(std::make_unique<MultiContextsEngine>(engineFilename, 10))
{
    mInput_size = feature_num * chunk_len * sizeof(float);
}

bool AnomalyDetection::init_engine()
{
    gLogInfo << "init anomaly detection enginge" << std::endl;

    bool init = false;
    init = mEngine->init_engine();

    if (!init)
    {
        gLogError << "ERROR: can't init enginge along X axis " << std::endl;
        return false;
    }

    // std::vector<float*> outputs_buffer = mEngine->GetOutputsBuffer(0);
    // std::vector<float*> inputs_buffer = mEngine->GetInputsBuffer(0);
    // mInput_buffer = inputs_buffer.at(0);
    // mOutput_buffer = outputs_buffer.at(0);

    return true;
}

//!
//! \Runs the anomaly detection inference.
//!
float AnomalyDetection::infer(const cv::Mat& input_seq, int context_id)
{
    //gLogInfo << "AnomalyDetection::infer  mInput_buffer" << mInput_buffer << std::endl;
    std::vector<float*> outputs_buffer = mEngine->GetOutputsBuffer(context_id);
    std::vector<float*> inputs_buffer = mEngine->GetInputsBuffer(context_id);
    mInput_buffer = inputs_buffer.at(0);
    mOutput_buffer = outputs_buffer.at(0);
    memcpy(mInput_buffer, (void*)input_seq.ptr<float>(), mInput_size);
    mEngine->infer(context_id);
    cv::Mat output_seq(mFeature_num, mChunk_len, CV_32FC1, mOutput_buffer);
    
    cv::Mat diff = output_seq - input_seq;
    // gLogInfo << diff << std::endl;
    cv::Scalar result = cv::mean(diff.mul(diff));
    return result[0];
}