#include <termios.h>
#include <unistd.h>
#include <fcntl.h>

// 保存终端原始配置
static struct termios original_termios;
static bool terminal_modified = false;

// 初始化终端为非阻塞、无缓冲模式
void setup_terminal() {
    // 获取当前终端配置
    tcgetattr(STDIN_FILENO, &original_termios);
    terminal_modified = true;

    // 修改配置：禁用规范模式（无需回车）、关闭回显
    struct termios tty = original_termios;
    tty.c_lflag &= ~(ICANON | ECHO);  // ICANON：禁用规范模式；ECHO：关闭输入回显
    tty.c_cc[VMIN] = 0;               // 读取最小字节数：0（非阻塞）
    tty.c_cc[VTIME] = 0;              // 超时时间：0（立即返回）

    // 应用新配置
    tcsetattr(STDIN_FILENO, TCSANOW, &tty);

    // 设置标准输入为非阻塞模式
    int flags = fcntl(STDIN_FILENO, F_GETFL, 0);
    fcntl(STDIN_FILENO, F_SETFL, flags | O_NONBLOCK);
}

// 恢复终端原始配置（自定义 reset_terminal 函数）
void reset_terminal() {
    if (terminal_modified) {
        // 恢复原始 termios 配置
        tcsetattr(STDIN_FILENO, TCSANOW, &original_termios);
        // 恢复标准输入为阻塞模式
        int flags = fcntl(STDIN_FILENO, F_GETFL, 0);
        fcntl(STDIN_FILENO, F_SETFL, flags & ~O_NONBLOCK);
        terminal_modified = false;
    }
}

void clear_screen() {
    printf("\033[2J\033[1;1H");  // ANSI 清屏序列
}