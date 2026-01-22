#include <matplot/matplot.h>  // 包含 matplot++ 头文件
#include <vector>
#include <cmath>
#include <fstream>
#include "plot.h"

void draw_result(std::vector<double>& y, std::string& png_path) {
    // auto f = figure<backend::opengl>(true);

    // matplot::backend("Agg");
    // matplot::backend("Agg");
    // 2. 创建图表（类似 MATLAB 的 figure）
    // auto fig = matplot::figure<backend::opengl>(true);
    auto fig = matplot::figure();
    fig->title("Spectral Signal anomaly detecting result");  // 图表标题

    // 3. 绘制折线图（类似 MATLAB 的 plot(x, y)）
    // auto plot = matplot::plot(x, y);
    auto plot = matplot::plot(y);
    // plot->line_width(1);          // 线条宽度
    // plot->color("red");           // 线条颜色
    // plot->marker("o");            // 数据点标记（圆形）
    // plot->marker_size(5);         // 标记大小

    // 4. 设置坐标轴（类似 MATLAB 的 xlabel/ylabel）
    matplot::title("anomaly transformer result");   // X轴标签
    matplot::xlabel("frame index");   // X轴标签
    matplot::ylabel("Probability");    // Y轴标签
    matplot::grid(true);          // 显示网格

    // 5. 显示图表（阻塞等待关闭，类似 MATLAB 的 hold on）
    // matplot::show();
    matplot::save(png_path);

    // matplot::close_all_figures();
}


bool output_result(std::vector<double>& inference_results, std::string& txt_path) {
    std::fstream file(txt_path.c_str(), std::ios::in | std::ios::out | std::ios::trunc);
    if (!file.is_open()) {
        std::cerr << "无法打开文件" << std::endl;
        return false;
    }

    for (auto e : inference_results) {
        file << e << std::endl;
    }
    file.close();
    return true;
}