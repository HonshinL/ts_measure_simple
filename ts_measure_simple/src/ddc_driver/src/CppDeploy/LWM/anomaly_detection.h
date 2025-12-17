
#include "../InferServer/model_engine.h"
#include "../InferServer/multi_context_engine.h"
#include <opencv2/opencv.hpp>
#include <opencv2/core/core.hpp>
#include <opencv2/imgproc/imgproc.hpp>

//!
//! \class AnomalyDetection
//!
//! \brief Implements anomaly detection.
//!
class AnomalyDetection
{

public:
    AnomalyDetection(const std::string& engineFilename, int32_t feature_num, int32_t chunk_len);
    float infer(const cv::Mat& input_seq, int context_id);
    bool init_engine();
    ~AnomalyDetection();

private:
    int32_t mFeature_num;
    int32_t mChunk_len;
    int32_t mInput_size; 
    // std::unique_ptr<ModelEngine> mEngine;
    std::unique_ptr<MultiContextsEngine> mEngine;
    float* mOutput_buffer{ nullptr };
    float* mInput_buffer{ nullptr };
};
