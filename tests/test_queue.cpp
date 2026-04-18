#include <gtest/gtest.h>
#include <mcp/utils/thread_safe_queue.hpp>
#include <string>
#include <thread>
#include <vector>
#include <atomic>

TEST(ThreadSafeQueueTest, BasicPushAndPop) {
    ThreadSafeQueue<int> queue;
    EXPECT_TRUE(queue.empty());

    queue.push(10);
    queue.push(20);
    EXPECT_FALSE(queue.empty());

    int value = 0;
    EXPECT_TRUE(queue.wait_and_pop(value));
    EXPECT_EQ(value, 10);

    EXPECT_TRUE(queue.wait_and_pop(value));
    EXPECT_EQ(value, 20);
    EXPECT_TRUE(queue.empty());
}

TEST(ThreadSafeQueueTest, MoveSemantics) {
    ThreadSafeQueue<std::string> queue;
    std::string test_str = "Huge Payload";
    
    queue.push(std::move(test_str));
    EXPECT_TRUE(test_str.empty());

    std::string result;
    queue.wait_and_pop(result);
    EXPECT_EQ(result, "Huge Payload");
}

TEST(ThreadSafeQueueTest, ConcurrentAccessStressTest) {
    ThreadSafeQueue<int> queue;
    std::atomic<int> sum{0};
    const int num_producers = 5;
    const int items_per_producer = 1000;

    std::vector<std::thread> producers;
    for (int i = 0; i < num_producers; ++i) {
        producers.emplace_back([&queue, items_per_producer]() {
            for (int j = 0; j < items_per_producer; ++j) {
                queue.push(1);
            }
        });
    }

    std::thread consumer([&queue, &sum, num_producers, items_per_producer]() {
        int val = 0;
        int expected_total = num_producers * items_per_producer;
        for (int i = 0; i < expected_total; ++i) {
            queue.wait_and_pop(val);
            sum += val;
        }
    });

    for (auto& p : producers) {
        p.join();
    }
    consumer.join();

    EXPECT_EQ(sum.load(), 5000);
}

TEST(ThreadSafeQueueTest, MoveOnlyTypes) {
    // Проверяем, что очередь умеет работать с объектами, у которых удален конструктор копирования
    ThreadSafeQueue<std::unique_ptr<int>> queue;
    
    queue.push(std::make_unique<int>(42));
    
    std::unique_ptr<int> result;
    EXPECT_TRUE(queue.wait_and_pop(result));
    
    ASSERT_NE(result, nullptr);
    EXPECT_EQ(*result, 42);
    EXPECT_TRUE(queue.empty());
}

TEST(ThreadSafeQueueTest, MultiProducerMultiConsumer) {
    ThreadSafeQueue<int> queue;
    std::atomic<int> processed_count{0};
    const int num_threads = 4;
    const int items_per_thread = 500;

    // 4 писателя
    std::vector<std::thread> producers;
    for (int i = 0; i < num_threads; ++i) {
        producers.emplace_back([&queue, items_per_thread]() {
            for (int j = 0; j < items_per_thread; ++j) {
                queue.push(1);
            }
        });
    }

    // 4 читателя
    std::vector<std::thread> consumers;
    for (int i = 0; i < num_threads; ++i) {
        consumers.emplace_back([&queue, &processed_count, num_threads, items_per_thread]() {
            int val = 0;
            // Каждый читатель пытается вытащить свою долю
            for (int j = 0; j < items_per_thread; ++j) {
                if (queue.wait_and_pop(val)) {
                    processed_count++;
                }
            }
        });
    }

    for (auto& p : producers) p.join();
    for (auto& c : consumers) c.join();

    EXPECT_EQ(processed_count.load(), num_threads * items_per_thread);
    EXPECT_TRUE(queue.empty());
}