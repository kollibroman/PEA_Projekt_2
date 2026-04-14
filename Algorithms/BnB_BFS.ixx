module;

#include <limits>
#include <utility>
#include <chrono>

export module BnB_BFS;

import BnB_Base;
import TestData;
import AlgorithmResult;
import BnBNode;

// Branch and Bound z przeszukiwaniem wszerz (Breadth-First Search).
// Kolejka FIFO (tablica cykliczna z dynamiczną realokacją).
export class BnB_BFS : public BnB_Base
{
public:
    AlgorithmResult SolveProblem(const TestData& data) const override
    {
        const int numberOfCities = data.size;
        if (numberOfCities < 2)
            return AlgorithmResult{0, {}, false};

        auto startTime = std::chrono::steady_clock::now();
        auto sol       = GetInitialSolution(data);
        BnBNode root   = CreateRootNode(data);

        InitializeQueue(16);
        Enqueue(std::move(root));

        bool timedOut = false;

        while (!IsQueueEmpty())
        {
            auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(
                std::chrono::steady_clock::now() - startTime).count();

            if (elapsed >= TIME_LIMIT_SECONDS || queueSize_ > MAX_NODES)
            {
                timedOut = true;
                break;
            }

            BnBNode current = Dequeue();

            if (current.lowerBound >= sol.upperBound)
                continue;

            if (current.treeLevel == numberOfCities - 1)
            {
                TryUpdateBestSolution(current, data, numberOfCities,
                                      sol.upperBound, sol.bestPath, sol.bestPathLength);
                continue;
            }

            GenerateChildren(current, numberOfCities, sol.upperBound,
                [this](BnBNode&& child) { Enqueue(std::move(child)); });
        }

        CleanupQueue();
        return BuildResult(sol.upperBound, sol.bestPath, sol.bestPathLength, timedOut);
    }

private:
    mutable BnBNode* queueArray_    = nullptr;
    mutable size_t   queueFront_    = 0;
    mutable size_t   queueRear_     = 0;
    mutable size_t   queueSize_     = 0;
    mutable size_t   queueCapacity_ = 0;

    void InitializeQueue(size_t capacity) const
    {
        queueArray_    = new BnBNode[capacity];
        queueCapacity_ = capacity;
        queueFront_ = queueRear_ = queueSize_ = 0;
    }

    void CleanupQueue() const
    {
        delete[] queueArray_;
        queueArray_ = nullptr;
        queueFront_ = queueRear_ = queueSize_ = queueCapacity_ = 0;
    }

    void Enqueue(BnBNode&& node) const
    {
        if (queueSize_ == queueCapacity_)
        {
            size_t newCap   = (queueCapacity_ == 0) ? 16 : queueCapacity_ * 2;
            BnBNode* newArr = new BnBNode[newCap];
            for (size_t i = 0; i < queueSize_; ++i)
                newArr[i] = std::move(queueArray_[(queueFront_ + i) % queueCapacity_]);
            delete[] queueArray_;
            queueArray_    = newArr;
            queueCapacity_ = newCap;
            queueFront_    = 0;
            queueRear_     = queueSize_;
        }
        queueArray_[queueRear_] = std::move(node);
        queueRear_ = (queueRear_ + 1) % queueCapacity_;
        ++queueSize_;
    }

    BnBNode Dequeue() const
    {
        BnBNode node = std::move(queueArray_[queueFront_]);
        queueFront_  = (queueFront_ + 1) % queueCapacity_;
        --queueSize_;
        return node;
    }

    bool IsQueueEmpty() const { return queueSize_ == 0; }
};
