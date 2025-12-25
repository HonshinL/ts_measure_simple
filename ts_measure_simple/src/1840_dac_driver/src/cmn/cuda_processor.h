#ifndef __CUDA_PROCESSOR_H__
#define __CUDA_PROCESSOR_H__
#include <cufft.h>
#include <cuda_runtime.h>

// 错误检查宏
#define CHECK_CUDA(err) \
    if (err != cudaSuccess) { \
        std::cerr << "CUDA错误: " << cudaGetErrorString(err) << " 行: " << __LINE__ << std::endl; \
        exit(EXIT_FAILURE); \
    }

#define CHECK_CUFFT(result) \
    if (result != CUFFT_SUCCESS) { \
        std::cerr << "cuFFT错误: " << result << " 行: " << __LINE__ << std::endl; \
        exit(EXIT_FAILURE); \
    }

class CudaProcessor {
public:
    CudaProcessor(int N, float center_freq, float base_bandwidth, float sample_rate);
    ~CudaProcessor();
    
    // void process(int16_t* h_int16_data, std::vector<float>& h_fft_magnitude);
    // void process(int16_t* h_int16_data, float*& h_fft_magnitude, int& h_fft_magnitude_len);
    void process(int16_t* h_int16_data);
    bool init();
    float getVibrationFreq(int fft_idx);

    int16_t* get_input_pointer() const {  return m_h_int16_data; };
    int get_input_len() const {  return m_fftN; };
    float* get_output_pointer() const {  return m_h_fft_magnitude; };
    int get_output_len() const {  return m_fftN/2 + 1; };
    
    int getBaseBandStartIdx() const {  return m_FreqBandStart; };
    int getBaseBandLen() const {  return m_FreqBandLen; };

private:
    void release();

public:
    int m_fftN {1048576};               // 单批数据长度（2的幂次方）
    float m_center_freq {40000000.0f};
    float m_sample_rate {125000000.0f};
    int m_FreqBandStart {335456};
    int m_FreqBandLen {178};
    dim3 m_blockDim {512};
    dim3 m_gridDim {32};
    
    cufftHandle m_fftplan;
    
    int16_t*    m_h_int16_data;    // 主机输入
    int16_t*    m_d_int16_data;
    float*      m_d_float_data;
    cuComplex*  m_d_fft_complex;
    float*      m_h_fft_magnitude; // 主机输出
    float*      m_d_fft_magnitude;

};

#endif // __CUDA_PROCESSOR_H__