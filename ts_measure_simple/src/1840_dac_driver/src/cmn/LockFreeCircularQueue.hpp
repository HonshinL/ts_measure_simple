#ifndef __LOCKFREE_CIRCULAR_QUEUE__
#define __LOCKFREE_CIRCULAR_QUEUE__
#include <stdlib.h>
#include <atomic>
#include <array>
#include <iostream>

template<typename T, size_t N>
class LockFreeCircularQueue {
private:
    std::array<T, N+1> buffer;
    std::atomic<size_t> head{0};
    std::atomic<size_t> tail{0};

public:
    bool enqueue(const T& value) {
        size_t current_tail = tail.load();
        size_t next_tail = (current_tail + 1) % (N + 1);
        
        if (next_tail == head.load()) return false;  // 队列已满
        
        buffer[current_tail] = value;
        tail.store(next_tail);  // 发布写入操作
        return true;
    }

    bool dequeue(T& value) {
        size_t current_head = head.load();
        
        if (current_head == tail.load()) return false;  // 队列为空
        
        value = buffer[current_head];
        // std::cout << "head begin =" << head.load() << std::endl;
        head.store((current_head + 1) % (N + 1));  // 发布读取操作
        // std::cout << "head end =" << head.load() << std::endl;
        return true;
    }

    int getCount() {
        // std::cout << "head =" << head << std::endl;
        // std::cout << "tail =" << tail << std::endl;
        int cnt = tail - head;
        if (cnt < 0) {
            cnt += N;
        }
        if (cnt > 0) {
        std::cout << "head =" << head << std::endl;
        std::cout << "tail =" << tail << std::endl;
            std::cout << "cnt =" << cnt <<  std::endl;
        }
        return cnt;
    }
};

// using tIntPairQueue = LockFreeCircularQueue<std::pair<tCIU32, tCIU8*>, 100>;

#endif // __LOCKFREE_CIRCULAR_QUEUE__