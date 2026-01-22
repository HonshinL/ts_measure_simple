
#include "../InferServer/model_engine.h"

#include <opencv2/opencv.hpp>
#include <opencv2/core/core.hpp>
#include <opencv2/imgproc/imgproc.hpp>

#include <condition_variable>
//!
//! \class WeldSegmentation
//!
//! \brief Implements semantic segmentation.
//!
class WeldSegmentation
{

public:
    WeldSegmentation(const std::string& engineXFilename, const std::string& engineYFilename, int32_t image_width, int32_t image_height);
    bool infer(const cv::Mat& input_image, std::vector< std::pair<int, int>>& track_points);
    //void set_track_start_pos(int track_start_pos);
    void set_direction(int32_t direction);
    void set_start_pos_and_step(int start_pos_x, int step_x, int start_pos_y, int step_y); //step: -1���������Ḻ����Ԥ�⣻0����Ԥ�⣻1����������������Ԥ��
    void set_track_point_num(int track_point_num);
    bool init_engine();
    ~WeldSegmentation();

private:
    std::unique_ptr<ModelEngine> mEngineX;
    std::unique_ptr<ModelEngine> mEngineY;
    ModelEngine* mEngine;
    float mStart_pos_x; //!< The track position along x axis (width)
    float mStart_pos_y; //!< The track position along x axis (width)
    int32_t mTrack_step_x{ 1 };
    int32_t mTrack_step_y{ 1 };
    int32_t mTrack_offset{ 5 }; //!< The track offset before and after the track position 
    int32_t mTrack_start_pos{ 0 };
    int32_t mTrack_point_num{ 10 };
    int32_t mTrack_step{ 10 };
    int32_t mHeight{ 1024 };
    int32_t mWidth{ 1280 };
    int32_t mDirection{ 2 }; // -1: not move; 0: x negative; 1: y negative; 2: x positive; 3: y positive
    float* mOutput_buffer{ nullptr };
    float* mInput_buffer{ nullptr };

    std::vector< std::pair<int, int>> mTrack_points;
    std::vector< cv::Rect > mRoi_rects_x;
    std::vector< cv::Rect > mRoi_rects_y;
    std::vector< cv::Rect > mRoi_rects_x_not_move;
    std::vector< cv::Rect > mRoi_rects_y_not_move;
    std::vector< cv::Rect > mRoi_rects;
    cv::Rect mTrack_region_x_negative;
    cv::Rect mTrack_region_x_positive;
    cv::Rect mTrack_region_y_negative;
    cv::Rect mTrack_region_y_positive;
    cv::Rect mTrack_region_x_not_move;
    cv::Rect mTrack_region_y_not_move;
    std::vector< std::pair<int, int>> mTrack_roi_start_x_negative; //The start point coordinate of every roi, first: x; second: y
    std::vector< std::pair<int, int>> mTrack_roi_start_x_positive; //The start point coordinate of every roi, first: x; second: y
    std::vector< std::pair<int, int>> mTrack_roi_start_y_negative; //The start point coordinate of every roi, first: x; second: y
    std::vector< std::pair<int, int>> mTrack_roi_start_y_positive; //The start point coordinate of every roi, first: x; second: y
    std::vector< std::pair<int, int>> mTrack_roi_start_x_not_move; //The start point coordinate of every roi, first: x; second: y
    std::vector< std::pair<int, int>> mTrack_roi_start_y_not_move; //The start point coordinate of every roi, first: x; second: y
    std::vector< std::pair<int, int>> mTrack_roi_start;
    cv::Rect* mTrack_roi;
    std::unique_ptr<float[]> mTrack_roi_data;

    std::pair<int32_t, int32_t> mInfer_size; //first: width; second: height
    std::thread mInfer_thread;
    bool mInfer_stop{ false }; 
    bool mHave_image{ false };
    std::atomic<bool> mInfer_finished{ false };
    std::condition_variable mInfer_finished_cv;
    std::mutex m_mtx;

private:
    std::pair<int, int> getTrackCenter(const std::unique_ptr<int32_t[]>& pred, float track_pos, int track_offset);
    bool getTrackCenter(const cv::Mat& pred, int track_start, int track_offset);
    std::pair<int, int>  getROICenter(cv::Mat roi);
    void infer_loop();
};
