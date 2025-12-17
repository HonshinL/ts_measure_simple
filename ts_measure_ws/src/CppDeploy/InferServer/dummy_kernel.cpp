#include <cuda_runtime_api.h>
#include <cuda_runtime.h>
#include <cudnn.h>
#include <NvInfer.h>

__global__ void dummy_kernel() {
    for (int i = 0; i < 10000; ++i)
    {
        volatile int x = 0;  // ��ֹ�Ż�
        x = x + 1;
    }
}

void dummy_infer_impl(cudaStream_t& dummy_stream)
{
    cudaLaunchKernel(dummy_kernel, 1, 1, nullptr, 0, dummy_stream);
    cudaStreamSynchronize(dummy_stream);
}