module;

#include <limits>
#include <utility>
#include <chrono>

export module BnB_DFS;

import BnB_Base;
import TestData;
import AlgorithmResult;
import BnBNode;

// Branch and Bound z przeszukiwaniem w głąb (Depth-First Search).
// Stos (tablica LIFO z dynamiczną realokacją).
export class BnB_DFS : public BnB_Base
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

        InitializeStack(16);
        StackPush(std::move(root));

        bool timedOut = false;

        while (!IsStackEmpty())
        {
            auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(
                std::chrono::steady_clock::now() - startTime).count();

            if (elapsed >= TIME_LIMIT_SECONDS || stackSize_ > MAX_NODES)
            {
                timedOut = true;
                break;
            }

            BnBNode current = std::move(stackArray_[stackSize_ - 1]);
            --stackSize_;

            if (current.lowerBound >= sol.upperBound)
                continue;

            if (current.treeLevel == numberOfCities - 1)
            {
                TryUpdateBestSolution(current, data, numberOfCities,
                                      sol.upperBound, sol.bestPath, sol.bestPathLength);
                continue;
            }

            GenerateChildren(current, numberOfCities, sol.upperBound,
                [this](BnBNode&& child) { StackPush(std::move(child)); });
        }

        CleanupStack();
        return BuildResult(sol.upperBound, sol.bestPath, sol.bestPathLength, timedOut);
    }

private:
    mutable BnBNode* stackArray_    = nullptr;
    mutable size_t   stackSize_     = 0;
    mutable size_t   stackCapacity_ = 0;

    void InitializeStack(size_t capacity) const
    {
        stackArray_    = new BnBNode[capacity];
        stackCapacity_ = capacity;
        stackSize_     = 0;
    }

    void CleanupStack() const
    {
        delete[] stackArray_;
        stackArray_ = nullptr;
        stackSize_ = stackCapacity_ = 0;
    }

    void StackPush(BnBNode&& node) const
    {
        if (stackSize_ == stackCapacity_)
        {
            size_t newCap  = (stackCapacity_ == 0) ? 16 : stackCapacity_ * 2;
            BnBNode* newArr = new BnBNode[newCap];
            for (size_t i = 0; i < stackSize_; ++i)
                newArr[i] = std::move(stackArray_[i]);
            delete[] stackArray_;
            stackArray_    = newArr;
            stackCapacity_ = newCap;
        }
        stackArray_[stackSize_++] = std::move(node);
    }

    bool IsStackEmpty() const { return stackSize_ == 0; }
};
