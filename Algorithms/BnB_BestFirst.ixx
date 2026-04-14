module;

#include <limits>
#include <utility>
#include <chrono>

export module BnB_BestFirst;

import IAtspAlgorithm;
import TestData;
import AlgorithmResult;
import DefinitelyNotAVector;
import BnBNode;
import NN;

// Branch and Bound z przeszukiwaniem najlepszy-pierwszy (algorytm Little'a).
// Dziala na minimalnym kopcu
export class BnB_BestFirst : public IAtspAlgorithm
{
public:
    void SetUseInitialSolution(bool useInitial)
    {
        useInitialSolution_ = useInitial;
    }

    AlgorithmResult SolveProblem(const TestData& data) const override
    {
        AlgorithmResult result;
        result.cost    = 0;
        result.timeout = false;

        const int numberOfCities = data.size;
        if (numberOfCities < 2)
            return result;

        const int INFINITY_VALUE = std::numeric_limits<int>::max();
        auto startTime = std::chrono::steady_clock::now();

        int upperBound      = INFINITY_VALUE;
        int* bestTourPath   = nullptr;
        int  bestTourLength = 0;

        if (useInitialSolution_)
        {
            NN nearestNeighbour;
            AlgorithmResult nnResult = nearestNeighbour.SolveProblem(data);
            upperBound      = nnResult.cost;
            bestTourLength  = static_cast<int>(nnResult.path.size());
            bestTourPath    = new int[bestTourLength];
            for (int i = 0; i < bestTourLength; ++i)
                bestTourPath[i] = nnResult.path[i];
        }

        BnBNode rootNode;
        rootNode.allocateMatrix(numberOfCities);
        for (int row = 0; row < numberOfCities; ++row)
            for (int col = 0; col < numberOfCities; ++col)
                rootNode.at(row, col) = data.matrix[row][col];

        rootNode.lowerBound      = ReduceMatrix(rootNode, numberOfCities);
        rootNode.allocatePath(0);   // Brak wybranych krawędzi na starcie
        rootNode.treeLevel       = 0;
        rootNode.lastVisitedCity = 0;

        InitializeHeap(16);
        HeapPush(std::move(rootNode));

        while (!IsHeapEmpty())
        {
            auto now     = std::chrono::steady_clock::now();
            auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(now - startTime).count();
            if (elapsed >= TIME_LIMIT_SECONDS || heapSize_ > MAX_HEAP_NODES)
            {
                result.timeout = true;
                break;
            }

            BnBNode currentNode = heapArray_[0];
            HeapPop();

            if (currentNode.lowerBound >= upperBound) {
                continue;
            }

            if (currentNode.treeLevel == numberOfCities)
            {
                int* reconstructedTour = ReconstructTourFromEdges(
                    currentNode.visitedPath, currentNode.pathLength, numberOfCities);

                if (reconstructedTour != nullptr && currentNode.lowerBound < upperBound)
                {
                    upperBound      = currentNode.lowerBound;
                    delete[] bestTourPath;
                    bestTourLength  = numberOfCities + 1;
                    bestTourPath    = reconstructedTour;
                }
                else
                {
                    delete[] reconstructedTour;
                }
                continue;
            }

            if (currentNode.treeLevel == numberOfCities - 2 && currentNode.costMatrix != nullptr)
            {
                if (TrySolve2x2Subproblem(currentNode, numberOfCities, upperBound)) {
                    continue;
                }
            }

            auto [branchRow, branchCol] = SelectBranchingEdge(currentNode, numberOfCities);
            if (branchRow == -1) {
                continue;
            }

            CreateNodeWithEdge(currentNode, numberOfCities, branchRow, branchCol, upperBound);

            CreateNodeWithoutEdge(currentNode, numberOfCities, branchRow, branchCol, upperBound);
        }

        CleanupHeap();

        if (upperBound != INFINITY_VALUE && bestTourPath != nullptr)
        {
            result.cost = upperBound;
            result.path = DefinitelyNotAVector<int>(bestTourLength);
            for (int i = 0; i < bestTourLength; ++i)
                result.path[i] = bestTourPath[i];
        }
        delete[] bestTourPath;
        return result;
    }

    static std::pair<int, int> SelectBranchingEdge(const BnBNode& node, int numberOfCities)
    {
        const int INFINITY_VALUE = std::numeric_limits<int>::max();
        int maxPenalty = -1;
        int bestRow    = -1;
        int bestCol    = -1;

        for (int row = 0; row < numberOfCities; ++row)
        {
            for (int col = 0; col < numberOfCities; ++col)
            {
                if (node.at(row, col) != 0)
                    continue;

                int rowMinimum = INFINITY_VALUE;
                for (int k = 0; k < numberOfCities; ++k)
                    if (k != col && node.at(row, k) != -1 && node.at(row, k) < rowMinimum)
                        rowMinimum = node.at(row, k);

                int colMinimum = INFINITY_VALUE;
                for (int k = 0; k < numberOfCities; ++k)
                    if (k != row && node.at(k, col) != -1 && node.at(k, col) < colMinimum)
                        colMinimum = node.at(k, col);

                int penalty = (rowMinimum == INFINITY_VALUE || colMinimum == INFINITY_VALUE)
                    ? INFINITY_VALUE
                    : rowMinimum + colMinimum;

                if (penalty > maxPenalty || (penalty == INFINITY_VALUE && maxPenalty != INFINITY_VALUE))
                {
                    maxPenalty = penalty;
                    bestRow    = row;
                    bestCol    = col;

                    if (penalty == INFINITY_VALUE)
                        return {bestRow, bestCol};
                }
            }
        }

        return {bestRow, bestCol};
    }

private:
    bool useInitialSolution_ = true;
    static constexpr int TIME_LIMIT_SECONDS = 300;
    static constexpr size_t MAX_HEAP_NODES = 10000000;

    void CreateNodeWithEdge(
        const BnBNode& parent, int numberOfCities,
        int edgeFrom, int edgeTo, int upperBound) const
    {
        BnBNode withEdge;
        withEdge.copyMatrixFrom(parent);

        for (int col = 0; col < numberOfCities; ++col)
        {
            withEdge.at(edgeFrom, col) = -1;
        }

        for (int row = 0; row < numberOfCities; ++row)
        {
            withEdge.at(row, edgeTo) = -1;
        }

        int chainEnd = edgeTo;
        for (int k = 0; k < parent.pathLength; k += 2)
        {
            if (parent.visitedPath[k] == chainEnd)
            {
                chainEnd = parent.visitedPath[k + 1];
                k = -2;
            }
        }

        int chainStart = edgeFrom;
        for (int k = 0; k < parent.pathLength; k += 2)
        {
            if (parent.visitedPath[k + 1] == chainStart)
            {
                chainStart = parent.visitedPath[k];
                k = -2;
            }
        }

        if (parent.treeLevel + 1 < numberOfCities - 1)
            withEdge.at(chainEnd, chainStart) = -1;

        int reductionCost    = ReduceMatrix(withEdge, numberOfCities);
        withEdge.lowerBound  = parent.lowerBound + reductionCost;

        withEdge.allocatePath(parent.pathLength + 2);
        for (int k = 0; k < parent.pathLength; ++k) {
            withEdge.visitedPath[k] = parent.visitedPath[k];
        }

        withEdge.visitedPath[parent.pathLength]     = edgeFrom;
        withEdge.visitedPath[parent.pathLength + 1] = edgeTo;

        withEdge.treeLevel       = parent.treeLevel + 1;
        withEdge.lastVisitedCity = 0;

        if (withEdge.lowerBound < upperBound) {
            HeapPush(std::move(withEdge));
        }
    }

    void CreateNodeWithoutEdge(
        const BnBNode& parent, int numberOfCities,
        int edgeFrom, int edgeTo, int upperBound) const
    {
        BnBNode withoutEdge;
        withoutEdge.copyMatrixFrom(parent);

        withoutEdge.at(edgeFrom, edgeTo) = -1;

        int reductionCost       = ReduceMatrix(withoutEdge, numberOfCities);
        withoutEdge.lowerBound  = parent.lowerBound + reductionCost;

        withoutEdge.allocatePath(parent.pathLength);
        for (int k = 0; k < parent.pathLength; ++k) {
            withoutEdge.visitedPath[k] = parent.visitedPath[k];
        }

        withoutEdge.treeLevel       = parent.treeLevel;
        withoutEdge.lastVisitedCity  = 0;

        if (withoutEdge.lowerBound < upperBound) {
            HeapPush(std::move(withoutEdge));
        }
    }

    bool TrySolve2x2Subproblem(
        const BnBNode& node, int numberOfCities, int upperBound) const
    {
        const int INFINITY_VALUE = std::numeric_limits<int>::max();

        int activeRows[2], activeCols[2];
        int rowCount = 0, colCount = 0;

        for (int row = 0; row < numberOfCities && rowCount < 2; ++row) {
            for (int col = 0; col < numberOfCities; ++col)
                if (node.at(row, col) != -1)
                {
                    activeRows[rowCount++] = row;
                    break;
                }
        }

        for (int col = 0; col < numberOfCities && colCount < 2; ++col) {
            for (int row = 0; row < numberOfCities; ++row)
                if (node.at(row, col) != -1)
                {
                    activeCols[colCount++] = col;
                    break;
                }
        }

        if (rowCount != 2 || colCount != 2)
            return false;

        int costOptionA = INFINITY_VALUE;
        int a00 = node.at(activeRows[0], activeCols[0]);
        int a11 = node.at(activeRows[1], activeCols[1]);
        if (a00 != -1 && a11 != -1)
            costOptionA = a00 + a11;

        int costOptionB = INFINITY_VALUE;
        int a01 = node.at(activeRows[0], activeCols[1]);
        int a10 = node.at(activeRows[1], activeCols[0]);
        if (a01 != -1 && a10 != -1)
            costOptionB = a01 + a10;

        if (costOptionA == INFINITY_VALUE && costOptionB == INFINITY_VALUE)
            return false;

        BnBNode completeNode;
        completeNode.treeLevel       = numberOfCities;
        completeNode.lastVisitedCity = 0;
        completeNode.allocatePath(node.pathLength + 4);

        for (int k = 0; k < node.pathLength; ++k)
            completeNode.visitedPath[k] = node.visitedPath[k];

        if (costOptionA <= costOptionB && costOptionA != INFINITY_VALUE)
        {
            completeNode.lowerBound = node.lowerBound + costOptionA;
            completeNode.visitedPath[node.pathLength]     = activeRows[0];
            completeNode.visitedPath[node.pathLength + 1] = activeCols[0];
            completeNode.visitedPath[node.pathLength + 2] = activeRows[1];
            completeNode.visitedPath[node.pathLength + 3] = activeCols[1];
        }
        else
        {
            completeNode.lowerBound = node.lowerBound + costOptionB;
            completeNode.visitedPath[node.pathLength]     = activeRows[0];
            completeNode.visitedPath[node.pathLength + 1] = activeCols[1];
            completeNode.visitedPath[node.pathLength + 2] = activeRows[1];
            completeNode.visitedPath[node.pathLength + 3] = activeCols[0];
        }

        if (completeNode.lowerBound < upperBound)
            HeapPush(std::move(completeNode));

        return true;
    }


    static int* ReconstructTourFromEdges(const int* edgePairs, int edgeCount, int numberOfCities)
    {
        int* nextCity = new int[numberOfCities];
        for (int i = 0; i < numberOfCities; ++i)
            nextCity[i] = -1;

        for (int k = 0; k + 1 < edgeCount; k += 2)
        {
            int from = edgePairs[k];
            int to   = edgePairs[k + 1];
            if (from >= 0 && from < numberOfCities && to >= 0 && to < numberOfCities)
                nextCity[from] = to;
        }

        int* tour = new int[numberOfCities + 1];
        tour[0]   = 0;
        int current = 0;

        for (int step = 0; step < numberOfCities; ++step)
        {
            int next = nextCity[current];
            if (next == -1)
            {
                delete[] nextCity;
                delete[] tour;
                return nullptr;
            }

            tour[step + 1] = next;

            if (next == 0)
            {
                delete[] nextCity;
                if (step == numberOfCities - 1) {
                    return tour;
                }
                delete[] tour;
                return nullptr;
            }

            current = next;
        }

        delete[] nextCity;
        delete[] tour;
        return nullptr;
    }

    mutable BnBNode* heapArray_    = nullptr;
    mutable size_t   heapSize_     = 0;
    mutable size_t   heapCapacity_ = 0;

    void InitializeHeap(size_t initialCapacity) const
    {
        heapArray_    = new BnBNode[initialCapacity];
        heapCapacity_ = initialCapacity;
        heapSize_     = 0;
    }

    void CleanupHeap() const
    {
        delete[] heapArray_;
        heapArray_    = nullptr;
        heapSize_     = 0;
        heapCapacity_ = 0;
    }

    void HeapifyUp(size_t index) const
    {
        while (index > 0)
        {
            size_t parentIndex = (index - 1) / 2;
            if (heapArray_[index].lowerBound < heapArray_[parentIndex].lowerBound)
            {
                std::swap(heapArray_[index], heapArray_[parentIndex]);
                index = parentIndex;
            }
            else
                break;
        }
    }

    void HeapifyDown(size_t index) const
    {
        while (true)
        {
            size_t smallest  = index;
            size_t leftChild  = 2 * index + 1;
            size_t rightChild = 2 * index + 2;

            if (leftChild < heapSize_ &&
                heapArray_[leftChild].lowerBound < heapArray_[smallest].lowerBound)
                smallest = leftChild;

            if (rightChild < heapSize_ &&
                heapArray_[rightChild].lowerBound < heapArray_[smallest].lowerBound)
                smallest = rightChild;

            if (smallest != index)
            {
                std::swap(heapArray_[index], heapArray_[smallest]);
                index = smallest;
            }
            else
                break;
        }
    }

    void HeapPush(BnBNode&& node) const
    {
        if (heapSize_ == heapCapacity_)
        {
            size_t newCapacity = (heapCapacity_ == 0) ? 16 : heapCapacity_ * 2;
            BnBNode* newArray  = new BnBNode[newCapacity];
            for (size_t i = 0; i < heapSize_; ++i)
                newArray[i] = std::move(heapArray_[i]);
            delete[] heapArray_;
            heapArray_    = newArray;
            heapCapacity_ = newCapacity;
        }

        heapArray_[heapSize_] = std::move(node);
        HeapifyUp(heapSize_);
        ++heapSize_;
    }

    void HeapPop() const
    {
        if (heapSize_ > 0)
        {
            heapArray_[0] = std::move(heapArray_[heapSize_ - 1]);
            --heapSize_;
            if (heapSize_ > 0)
                HeapifyDown(0);
        }
    }

    bool IsHeapEmpty() const { return heapSize_ == 0; }

    static int ReduceMatrix(BnBNode& node, int numberOfCities)
    {
        int totalReduction = 0;
        const int INFINITY_VALUE = std::numeric_limits<int>::max();

        for (int row = 0; row < numberOfCities; ++row)
        {
            int rowMin = INFINITY_VALUE;
            for (int col = 0; col < numberOfCities; ++col)
                if (node.at(row, col) != -1 && node.at(row, col) < rowMin)
                    rowMin = node.at(row, col);

            if (rowMin != INFINITY_VALUE && rowMin > 0)
            {
                totalReduction += rowMin;
                for (int col = 0; col < numberOfCities; ++col)
                    if (node.at(row, col) != -1)
                        node.at(row, col) -= rowMin;
            }
        }

        for (int col = 0; col < numberOfCities; ++col)
        {
            int colMin = INFINITY_VALUE;
            for (int row = 0; row < numberOfCities; ++row)
                if (node.at(row, col) != -1 && node.at(row, col) < colMin)
                    colMin = node.at(row, col);

            if (colMin != INFINITY_VALUE && colMin > 0)
            {
                totalReduction += colMin;
                for (int row = 0; row < numberOfCities; ++row)
                    if (node.at(row, col) != -1)
                        node.at(row, col) -= colMin;
            }
        }

        return totalReduction;
    }
};
