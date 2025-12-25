#ifndef __PLOT_H__
#define __PLOT_H__

#include <matplot/matplot.h>  // 包含 matplot++ 头文件
#include <vector>
#include <cmath>

void draw_result(std::vector<double>& y, std::string& png_path);
bool output_result(std::vector<double>& inference_results, std::string& txt_path);

#endif // __PLOT_H__