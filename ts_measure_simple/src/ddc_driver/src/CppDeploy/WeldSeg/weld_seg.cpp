
//#include <opencv2/opencv.hpp>
//#include <opencv2/core/core.hpp>
//#include <opencv2/imgproc/imgproc.hpp>

#include "weld_seg.h"
#include "../common/util.h"
#include "../common/logger.h"
#ifdef _WIN32
#include <windows.h>
#else
#include <pthread.h>
#include <sched.h>
#endif


constexpr long long operator"" _MiB(long long unsigned val)
{
    return val * (1 << 20);
}

using sample::gLogError;
using sample::gLogInfo;
using sample::gLogger;

// 定义焊接缝的标签
const int WELD_SEAM_LABEL = 3;
const int TRACK_POINT_NUM_NOT_MOVE = 59;
const int TRACK_POINT_NUM_MOVE = 30;
const int ROI_START_POS = 640;
const int TRACK_START_POS = 0;
const int ROI_SHORT_EDGE = 384;
const int ROI_LONG_EDGE = 1024;
const int TRACK_STEP = 10;
const int TRACK_POINTS_WIDTH = TRACK_POINT_NUM_MOVE * TRACK_STEP;
const int TRACK_WIDTH_NOT_MOVE = TRACK_POINT_NUM_NOT_MOVE * TRACK_STEP;

void convert_range(unsigned char* data, float* output, size_t start, size_t end)
{
    for (size_t i = start; i < end; ++i) {
        output[i] = static_cast<float>(data[i]);
    }
}

void setThreadHighPriority() {
#ifdef _WIN32
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_HIGHEST);
#else
    struct sched_param param;
    param.sched_priority = sched_get_priority_max(SCHED_FIFO);
    pthread_setschedparam(pthread_self(), SCHED_FIFO, &param);
#endif
}

void pinThreadToCore(int coreId) {
#ifdef _WIN32
    SetThreadAffinityMask(GetCurrentThread(), 1 << coreId);
#else
    cpu_set_t cpuset;
    CPU_ZERO(&cpuset);
    CPU_SET(coreId, &cpuset);
    pthread_setaffinity_np(pthread_self(), sizeof(cpu_set_t), &cpuset);
#endif
}

WeldSegmentation::~WeldSegmentation()
{
    mInfer_stop = true;       // 设置终止标志
    if (mInfer_thread.joinable()) {
        mInfer_thread.join(); // 等待线程结束
    }
}

WeldSegmentation::WeldSegmentation(const std::string& engineXFilename, const std::string& engineYFilename, int32_t image_width, int32_t image_height)
    : mTrack_offset(10)
    , mHeight(image_height)
    , mWidth(image_width)
    , mTrack_region_x_negative(cv::Rect(image_width/2 - TRACK_POINTS_WIDTH, 0, ROI_SHORT_EDGE, ROI_LONG_EDGE))
    , mTrack_region_x_positive(cv::Rect(image_width/2 - TRACK_STEP, 0, ROI_SHORT_EDGE, ROI_LONG_EDGE))
    , mTrack_region_y_negative(cv::Rect((image_width - ROI_LONG_EDGE)/2, image_height / 2 - TRACK_POINTS_WIDTH, ROI_LONG_EDGE, ROI_SHORT_EDGE))
    , mTrack_region_y_positive(cv::Rect((image_width - ROI_LONG_EDGE) / 2, image_height / 2 - TRACK_STEP, ROI_LONG_EDGE, ROI_SHORT_EDGE))
    , mTrack_region_x_not_move(cv::Rect(image_width / 2 - TRACK_POINTS_WIDTH, 0, ROI_SHORT_EDGE*2, ROI_LONG_EDGE))
    , mTrack_region_y_not_move(cv::Rect((image_width - ROI_LONG_EDGE) / 2, image_height / 2 - TRACK_POINTS_WIDTH, ROI_LONG_EDGE, ROI_SHORT_EDGE*2))
    , mEngineX(std::make_unique<ModelEngine>(engineXFilename))
    , mEngineY(std::make_unique<ModelEngine>(engineYFilename))
{
    std::vector< std::pair<int32_t, int32_t>> mRoi_start_x;
    std::vector< std::pair<int32_t, int32_t>> mRoi_start_y;
    std::vector< std::pair<int32_t, int32_t>> mRoi_start_x_not_move;
    std::vector< std::pair<int32_t, int32_t>> mRoi_start_y_not_move;
    int32_t roi_start = 0;
    int32_t roi_width = 2 * TRACK_STEP;
    for (int32_t i = 0; i < TRACK_POINT_NUM_MOVE; i++)
    {
        roi_start = i * TRACK_STEP;
        mRoi_rects_x.push_back(cv::Rect(roi_start, 0, roi_width, ROI_LONG_EDGE));
        mTrack_roi_start_x_negative.push_back({ mTrack_region_x_negative.x + roi_start, 0 });
        mTrack_roi_start_x_positive.push_back({ mTrack_region_x_positive.x + roi_start, 0 });
        mRoi_rects_y.push_back(cv::Rect(0, roi_start, ROI_LONG_EDGE, roi_width));
        mTrack_roi_start_y_negative.push_back({ 0, mTrack_region_y_negative.y + roi_start });
        mTrack_roi_start_y_positive.push_back({ 0, mTrack_region_y_positive.y + roi_start });
    }
    /*std::cout << "mTrack_roi_start_x_negative[0].first:" << mTrack_roi_start_x_negative[0].first << std::endl;
    std::cout << "mTrack_roi_start_x_positive[0].first:" << mTrack_roi_start_x_positive[0].first << std::endl;
    std::cout << "mTrack_roi_start_y_negative[0].second:" << mTrack_roi_start_y_negative[0].second << std::endl;
    std::cout << "mTrack_roi_start_y_positive[0].v:" << mTrack_roi_start_y_positive[0].second << std::endl;*/
    for (int32_t i = 0; i < TRACK_POINT_NUM_NOT_MOVE; i++)
    {
        roi_start = i * TRACK_STEP;
        mRoi_rects_x_not_move.push_back(cv::Rect(roi_start, 0, roi_width, ROI_LONG_EDGE));
        mTrack_roi_start_x_not_move.push_back({ mTrack_region_x_not_move.x + roi_start, 0 });
        mRoi_rects_y_not_move.push_back(cv::Rect(0, roi_start, ROI_LONG_EDGE, roi_width));
        mTrack_roi_start_y_not_move.push_back({ 0, mTrack_region_y_not_move.y + roi_start });
    }

    mTrack_roi_data = std::unique_ptr<float[]>{ new float[ROI_LONG_EDGE * ROI_SHORT_EDGE] };
    mDirection = 2;
    mEngine = mEngineX.get();
    mTrack_roi = &mTrack_region_x_positive;
    //std::vector<nvinfer1::Dims> input_dims = mEngine->get_input_dims();
    //mInfer_size.first = input_dims.at(0).d[3]; // width
    //mInfer_size.second = input_dims.at(0).d[2]; //height
    mRoi_rects = mRoi_rects_x;
    mTrack_roi_start = mTrack_roi_start_x_positive;
}

void WeldSegmentation::set_start_pos_and_step(int start_pos_x, int step_x, int start_pos_y, int step_y)
{
    mStart_pos_x = start_pos_x;
    mTrack_step_x = 
    mStart_pos_y = start_pos_y;
}

void WeldSegmentation::set_track_point_num(int track_num)
{
    mTrack_point_num = track_num;
}

std::pair<int, int>  WeldSegmentation::getROICenter(cv::Mat roi_32)
{
    cv::Mat roi;
    roi_32.convertTo(roi, CV_8UC1);
    roi.setTo(0, roi != WELD_SEAM_LABEL);

    //get the contours of track region
    std::vector<std::vector<cv::Point>> contours;
    cv::findContours(roi, contours, cv::RETR_LIST, cv::CHAIN_APPROX_SIMPLE);

    if (contours.size() == 1) {
        //calculate the minimum bounding box and return its center
        cv::RotatedRect rect = cv::minAreaRect(contours[0]);
        cv::Point2f center = rect.center;
        return { static_cast<int>(center.x), static_cast<int>(center.y) };
    }

    return { -1, -1 };
}

std::pair<int, int>  WeldSegmentation::getTrackCenter(const std::unique_ptr<int32_t[]>& pred, float track_pos, int track_offset)
{
    //copy and process the prediction
    cv::Mat weld_seam_32(mHeight, mWidth, CV_32SC1, pred.get());
    //calculate the track region
    int track_center = static_cast<int>(mWidth * track_pos);
    int track_start = track_center - track_offset;
    cv::Rect track_region(track_start, 0, 2*track_offset, mHeight);
    cv::Mat roi_32 = weld_seam_32(track_region);
    std::pair<int, int> track_result = getROICenter(roi_32);
    return track_result;
}

bool  WeldSegmentation::getTrackCenter(const cv::Mat& pred, int track_start, int track_offset)
{
    //calculate the track region
    mTrack_points.clear();
    for (int i = 0; i < mRoi_rects.size(); i++)
    {
        std::pair<int, int> track_result = getROICenter(pred(mRoi_rects[i]));
        mTrack_points.push_back(track_result);
    }
    return true;
}

bool WeldSegmentation::init_engine()
{
    gLogInfo << "init enginge along X axis " << std::endl;
    bool init = mEngineX->init_engine();
    if (!init)
    {
        gLogError << "ERROR: can't init enginge along X axis " << std::endl;
        return false;
    }


    gLogInfo << "init enginge along Y axis " << std::endl;
    init = mEngineY->init_engine();
    if (!init)
    {
        gLogError << "ERROR: can't init enginge along Y axis " << std::endl;
        return false;
    }
    /*std::thread infer_t([this] {
        infer_loop();
        });
    mInfer_thread = std::move(infer_t);
    mInfer_thread.detach();*/
    set_direction(2);

    return true;
}

void WeldSegmentation::set_direction(int32_t direction)
{
    mDirection = direction;
    switch (direction)
    {
        case -1:
        {
            mRoi_rects = mRoi_rects_x_not_move;
            mTrack_roi = &mTrack_region_x_not_move;
            mTrack_roi_start = mTrack_roi_start_x_not_move;
            mEngine = mEngineX.get();
            break;
        }
        // 0: moving toward negative x；1：moving toward negative y; 2: moveing toward positive x; 3: moving toward positive y
        case 0:
        {
            mRoi_rects = mRoi_rects_x;
            mTrack_roi = &mTrack_region_x_negative;
            mTrack_roi_start = mTrack_roi_start_x_negative;
            mEngine = mEngineX.get();
            break;
        }
        case 1:
        {
            mRoi_rects = mRoi_rects_y;
            mTrack_roi = &mTrack_region_y_negative;
            mTrack_roi_start = mTrack_roi_start_y_negative;
            mEngine = mEngineY.get();
            break;
        }
        case 2:
        {
            mRoi_rects = mRoi_rects_x;
            mTrack_roi = &mTrack_region_x_positive;
            mTrack_roi_start = mTrack_roi_start_x_positive;
            mEngine = mEngineX.get();
            break;
        }
        case 3:
        {
            mRoi_rects = mRoi_rects_y;
            mTrack_roi = &mTrack_region_y_positive;
            mTrack_roi_start = mTrack_roi_start_y_positive;
            mEngine = mEngineY.get();
        }
    }

    std::vector<nvinfer1::Dims> input_dims = mEngine->get_input_dims();
    mInfer_size.first = input_dims.at(0).d[3]; // width
    mInfer_size.second = input_dims.at(0).d[2]; //height
    std::vector<float*> outputs_buffer = mEngine->GetOutputsBuffer();
    std::vector<float*> inputs_buffer = mEngine->GetInputsBuffer();
    mInput_buffer = inputs_buffer.at(0);
    mOutput_buffer = outputs_buffer.at(0);
}

void WeldSegmentation::infer_loop()
{
    unsigned int num_cores = std::thread::hardware_concurrency();
    setThreadHighPriority();
    pinThreadToCore(num_cores-1);
    while (!mInfer_stop) {
        if (mHave_image)
        {
            mEngine->infer();
            mHave_image = false;
            mInfer_finished.store(true, std::memory_order_relaxed);
        }
        else
        {
            mEngine->dummy_infer();
        }
    }
}

//!
//! \Runs the weld segmentation inference.
//!
bool WeldSegmentation::infer(const cv::Mat& input_image, std::vector< std::pair<int, int>> &track_points)
{
    //const uchar* data = input_image.ptr<uchar>();
    auto num_pixels = mInfer_size.first * mInfer_size.second;
    cv::Mat roi_8 = input_image(*mTrack_roi).clone();
    cv::Mat roi_resized;
    /*std::cout << "mTrack_roi->x:" << mTrack_roi->x << std::endl;
    std::cout << "mTrack_roi->y:" << mTrack_roi->y << std::endl;
    std::cout << "mTrack_roi->width:" << mTrack_roi->width << std::endl;
    std::cout << "mTrack_roi->height:" << mTrack_roi->height << std::endl;
    std::cout << "mInfer_size.first:" <<mInfer_size.first << std::endl;
    std::cout << "mInfer_size.second:" << mInfer_size.second << std::endl;*/
    //cv::imwrite("./roi_8.png", roi_8);
    uchar* data = roi_8.ptr<uchar>();
    if (mDirection == -1)
    {
        cv::resize(roi_8, roi_resized, cv::Size(mInfer_size.first, mInfer_size.second));
        data = roi_resized.ptr<uchar>();
    }
    //std::cout << "mInput_buffer:" << mInput_buffer << std::endl;
    convert_range(data, mInput_buffer, 0, num_pixels);

    //auto start1 = std::chrono::high_resolution_clock::now();
    //mInfer_finished.store(false, std::memory_order_relaxed);
    //mHave_image = true;
    //while (!mInfer_finished.load(std::memory_order_relaxed)) {
    //    // 自旋等待，不释放 CPU
    //}
    mEngine->infer();
    //auto end1 = std::chrono::high_resolution_clock::now();
    //auto duration1 = std::chrono::duration_cast<std::chrono::microseconds>(end1 - start1);
    //gLogInfo << "Infer time taken: " << duration1.count() << "microseconds" << std::endl;
    //mEngine->infer(mInput_buffer, mOutput_buffer);
    //copy and process the prediction
    cv::Mat weld_seam_32(mInfer_size.second, mInfer_size.first, CV_32SC1, mOutput_buffer);
    cv::Mat weld_seam_8;
    cv::Mat weld_seam_resized;
    weld_seam_32.convertTo(weld_seam_8, CV_8UC1);
    if (mDirection == -1)
    { 
        cv::resize(weld_seam_8, weld_seam_resized, cv::Size(mTrack_roi->width, mTrack_roi->height));
    }
    else
    {
        weld_seam_resized = weld_seam_8;
    }

    /*cv::imwrite("./seg_result.png", weld_seam_8);
    cv::imwrite("./weld_seam_resized.png", weld_seam_resized);*/
    mTrack_points.clear();
    for (int i = 0; i < mRoi_rects.size(); i++)
    {
        std::pair<int, int> track_result = getROICenter(weld_seam_resized(mRoi_rects[i]));
        /*track_result.first += mTrack_roi_start[i].first;
        track_result.second += mTrack_roi_start[i].second;*/
        if (track_result.first != -1)
        {
            track_result.first += mTrack_roi_start[i].first;
            track_result.second += mTrack_roi_start[i].second;
        }
        mTrack_points.push_back(track_result);
    }
    track_points = mTrack_points;

    return true;
}