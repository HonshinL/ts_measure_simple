#include "measure_functions.h"


int get_vibration_idx(const float* h_fft_magnitude, const int len) {
    std::pair<int, float> curMax(0, 0.0f);
    std::vector<int> peaks;

    for (int i = 1; i < len - 1; i++) {
        if(h_fft_magnitude[i] > h_fft_magnitude[i-1] 
            && h_fft_magnitude[i] > h_fft_magnitude[i+1]) {
            // std::cout << "[i, value] = [" << i << ", " << h_fft_magnitude[i] << "]" << std::endl; 

            if(curMax.second < h_fft_magnitude[i]) {
                curMax.second = h_fft_magnitude[i];
                curMax.first = i;
                peaks.clear();
            }
            peaks.push_back(i);
        }
    }

    curMax.first = -1;
    curMax.second = 0.0f;

    for(int i=1; i < peaks.size(); i++) {
        // 找到最大值
        if(curMax.second < h_fft_magnitude[peaks[i]]) {
            curMax.second = h_fft_magnitude[peaks[i]];
            curMax.first = peaks[i];
        }            
    }
    return curMax.first;
}