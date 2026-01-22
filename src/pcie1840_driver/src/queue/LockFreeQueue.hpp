#ifndef  __LOCK_FREE_QUEUE_HPP__
#define  __LOCK_FREE_QUEUE_HPP__
#include <atomic>
#include <cstddef>
#include <stdexcept>
#include <type_traits>

template <typename T, size_t Capacity>
class LockFreeQueue {
    static_assert(Capacity > 0, "队列容量必须大于0");
    static_assert((Capacity & (Capacity - 1)) == 0, "容量必须是2的幂（便于位运算优化）");

public:
    LockFreeQueue() : head_(0), tail_(0) {
        // arr_.reserve(Capacity);
        // std::cout << "arr_.capacity() = " << arr_.capacity() << std::endl;
    }
    ~LockFreeQueue() = default;

    // 禁止拷贝和移动（原子操作不支持简单拷贝）
    LockFreeQueue(const LockFreeQueue&) = delete;
    LockFreeQueue& operator=(const LockFreeQueue&) = delete;
    LockFreeQueue(LockFreeQueue&&) = delete;
    LockFreeQueue& operator=(LockFreeQueue&&) = delete;

    void initialize(int cap, int num_channel) {
        for(int i = 0; i < Capacity; i++) {
            arr_[i].initialize(cap, num_channel);
        }
    }

    /**
      getTail, getElement和updateTail三个函数一定要依次使用，否则会出大问题
      examples:
        size_t tail = 0;
        if(getTail(tail) == false) {
            return 1;
        }
        T& elem = getElement(tail);
        elem = xxxx;
        updateTail();
     */

    /**
     * @brief 获取tail（生产者调用）,
     * @param tail 要获得的tail值
     * @return 
     */
    bool getTail(size_t& tail) {
        const size_t current_tail = tail_.load(std::memory_order_relaxed);
        next_tail_ = (current_tail + 1) & mask_;  // 环形递增（利用位运算替代取模）

        // 检查队列是否已满（tail + 1 == head 表示满）
        if (next_tail_ == head_.load(std::memory_order_acquire)) {
            return false;
        }
        tail = current_tail;
        return true;
    }

    T& getElement(size_t idx) {
        return arr_[idx];
    }

    void updateTail() {
        tail_.store(next_tail_, std::memory_order_release);
    }



    // /**
    //  * @brief 入队操作（生产者调用）
    //  * @param value 要入队的数据（会被移动或拷贝）
    //  * @return 入队成功返回true，队列满则返回false
    //  */
    // bool enqueue(T value) {
    //     const size_t current_tail = tail_.load(std::memory_order_relaxed);
    //     const size_t next_tail = (current_tail + 1) & mask_;  // 环形递增（利用位运算替代取模）

    //     // 检查队列是否已满（tail + 1 == head 表示满）
    //     if (next_tail == head_.load(std::memory_order_acquire)) {
    //         return false;
    //     }

    //     // 写入数据（此时tail尚未更新，消费者看不到未完成的写入）
    //     buffer_[current_tail] = std::move(value);

    //     // 发布写入：更新tail，让消费者可见（release语义保证之前的写入已完成）
    //     tail_.store(next_tail, std::memory_order_release);
    //     return true;
    // }

    // /**
    //  * @brief 出队操作（消费者调用）
    //  * @param[out] value 用于接收出队数据的引用
    //  * @return 出队成功返回true，队列为空则返回false
    //  */
    // bool dequeue(T& value) {
    //     const size_t current_head = head_.load(std::memory_order_relaxed);

    //     // 检查队列是否为空（head == tail 表示空）
    //     if (current_head == tail_.load(std::memory_order_acquire)) {
    //         return false;
    //     }

    //     // 读取数据（acquire语义保证读取到完整的写入）
    //     value = std::move(buffer_[current_head]);

    //     // 发布更新：移动head，释放当前位置（release语义保证之后的写入可覆盖）
    //     head_.store((current_head + 1) & mask_, std::memory_order_release);
    //     return true;
    // }

    bool getHead(size_t& head) {
        current_head_ = head_.load(std::memory_order_relaxed);

        // 检查队列是否为空（head == tail 表示空）
        if (current_head_ == tail_.load(std::memory_order_acquire)) {
            return false;
        }
        
        head = current_head_;
        return true;
    }

    void updateHead() {
        // 发布更新：移动head，释放当前位置（release语义保证之后的写入可覆盖）
        head_.store((current_head_ + 1) & mask_, std::memory_order_release);
    }
    

    /**
     * @brief 检查队列是否为空
     */
    bool empty() const {
        return head_.load(std::memory_order_acquire) == tail_.load(std::memory_order_acquire);
    }

    /**
     * @brief 检查队列是否已满
     */
    bool full() const {
        const size_t next_tail = (tail_.load(std::memory_order_acquire) + 1) & mask_;
        return next_tail == head_.load(std::memory_order_acquire);
    }

    /**
     * @brief 获取当前队列中的元素数量
     */
    size_t size() const {
        const size_t current_head = head_.load(std::memory_order_acquire);
        const size_t current_tail = tail_.load(std::memory_order_acquire);
        return (current_tail - current_head) & mask_;  // 环形计算数量
    }

    /**
     * @brief 获取队列的最大容量
     */
    static constexpr size_t capacity() {
        return Capacity;
    }
    
    /**
     * @brief 获取vector
     */
    std::vector<T>& getVector() {
        return arr_;
    }


private:
    // alignas(64) T buffer_[Capacity];  // 对齐到缓存行，避免伪共享
    // alignas(64) T arr_[Capacity];  // 对齐到缓存行，避免伪共享
    std::vector<T> arr_;
    alignas(64) std::atomic<size_t> head_;  // 头指针（消费者读取位置）
    alignas(64) std::atomic<size_t> tail_;  // 尾指针（生产者写入位置）
    size_t current_head_;
    size_t next_tail_;
    static constexpr size_t mask_ = Capacity - 1;  // 位运算掩码（替代取模，提升性能）
};

#endif  //__LOCK_FREE_QUEUE_HPP__