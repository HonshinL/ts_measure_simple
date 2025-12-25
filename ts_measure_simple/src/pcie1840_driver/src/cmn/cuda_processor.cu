#include <iostream>
#include <fstream>
#include <functional>
#include <vector>
#include <cstdint>
#include <cuda_runtime.h>
#include <chrono>  // 用于计时
#include "cuda_processor.h"

// 核函数：int16_t转float（归一化）
__global__ void int16ToFloatKernel(const int16_t* input, float* output, int size) {
    int idx = blockIdx.x * blockDim.x + threadIdx.x;
    if (idx < size) {
        // output[idx] = static_cast<float>(input[idx]) / 32768.0f;  // 归一化到[-1.0, 1.0]
        output[idx] = static_cast<float>(input[idx]^(-32768));  // 归一化到[-1.0, 1.0]
        output[idx] = output[idx] * 20.0f/65536.0f;
    }
}

// 核函数：计算复数幅度
__global__ void complexMagnitudeKernel(const cuComplex* d_complex, float* d_magnitude, int size) {
    int idx = blockIdx.x * blockDim.x + threadIdx.x;
    if (idx < size) {
        // 方法1：手动计算 sqrt(x² + y²)
        // float real = d_complex[idx].x;
        // float imag = d_complex[idx].y;
        // d_magnitude[idx] = sqrtf(real * real + imag * imag);

        // 方法2：使用CUDA提供的hypotf函数（更高效）
        d_magnitude[idx] = hypotf(d_complex[idx].x, d_complex[idx].y);
    }
 }

CudaProcessor::CudaProcessor(int N, float center_freq, float base_bandwidth, float sample_rate)
:m_fftN(N) {
    m_center_freq = center_freq;
    m_sample_rate = sample_rate;

    m_FreqBandStart = int((center_freq - base_bandwidth) / (sample_rate / m_fftN));
    int BandEnd= int((center_freq + base_bandwidth) / (sample_rate / m_fftN)+1.0);
    m_FreqBandLen = BandEnd - m_FreqBandStart + 1;

    // std::cout << "freq interval = [" << m_FreqBandStart 
    //             << ", " << BandEnd << "]" << std::endl;

    m_blockDim.x = 512;
    m_blockDim.y = 1;
    m_blockDim.z = 1;
    m_gridDim.x = ((N + m_blockDim.x - 1) / m_blockDim.x);
    m_gridDim.y = 1;
    m_gridDim.z = 1;
}

float CudaProcessor::getVibrationFreq(int fft_idx) {
    float ret = m_sample_rate / m_fftN * (m_FreqBandStart + fft_idx) - m_center_freq;
    return ret > 0 ? ret : -ret;
}

CudaProcessor::~CudaProcessor() {
    release();
}

bool CudaProcessor::init() {
    CHECK_CUDA(cudaHostAlloc(&m_h_int16_data, m_fftN * sizeof(int16_t), cudaHostAllocMapped));
    CHECK_CUDA(cudaHostGetDevicePointer(&m_d_int16_data, m_h_int16_data, 0));
    CHECK_CUDA(cudaHostAlloc(&m_h_fft_magnitude, (m_fftN/2 + 1) * sizeof(float), cudaHostAllocDefault));
    CHECK_CUDA(cudaHostGetDevicePointer(&m_d_fft_magnitude, m_h_fft_magnitude, 0));  

    CHECK_CUDA(cudaMalloc(&m_d_float_data, m_fftN * sizeof(float)));
    CHECK_CUDA(cudaMalloc(&m_d_fft_complex, (m_fftN/2 + 1) * sizeof(cuComplex)));

    // cufftPlan1d必须要在前面申请内存后调用，进行创建fftplan，否则对于大于512长度的傅里叶变换会失败
    CHECK_CUFFT(cufftPlan1d(&m_fftplan, m_fftN, CUFFT_R2C, 1));  
    return true;
}

void CudaProcessor::release() {
    cufftDestroy(m_fftplan);
    CHECK_CUDA(cudaFreeHost(m_h_fft_magnitude));
    m_d_fft_magnitude = NULL;
    
    CHECK_CUDA(cudaFree(m_d_fft_complex));
    CHECK_CUDA(cudaFree(m_d_float_data));
    
    CHECK_CUDA(cudaFreeHost(m_h_int16_data));
    m_d_int16_data = NULL;
};


/**
 * 调用处理
 * args: 
 *      int16_t* h_int16_data: 可以外部分配，也可以通过get_input_pointer获取，此时效率较高
 * 示例:
 *  CudaProcessor cp(N, center_freq, base_bandwidth, sample_rate);
    cp.init();
    int16_t* h_int16_data = cp.get_input_pointer(); // 直接使用CudaProcessor中申请的内存

    ... // 复制数据到h_int16_data
    cp.process();
 */
void CudaProcessor::process(int16_t* h_int16_data) {
    // std::cout << "m_h_int16_data = " << m_h_int16_data << std::endl;
    // std::cout << "h_int16_data = " << h_int16_data << std::endl;
    if(m_h_int16_data != h_int16_data) { //可能是直接拷贝，也可能是直接操作了内存
        memcpy(m_h_int16_data, h_int16_data, m_fftN * sizeof(int16_t));
    }

    // 1. GPU上转换int16到float
    int16ToFloatKernel<<<m_gridDim, m_blockDim>>>(m_d_int16_data, m_d_float_data, m_fftN);
    CHECK_CUDA(cudaGetLastError());

    // 2. 执行FFT
    CHECK_CUFFT(cufftExecR2C(m_fftplan, m_d_float_data, m_d_fft_complex));


    // 3. 计算幅度
    dim3 gridDim((m_fftN/2+1 + m_blockDim.x - 1) / m_blockDim.x);
    complexMagnitudeKernel<<<gridDim, m_blockDim>>>(m_d_fft_complex, m_d_fft_magnitude, m_fftN/2+1);
    CHECK_CUDA(cudaGetLastError());

    CHECK_CUDA(cudaDeviceSynchronize());
}
