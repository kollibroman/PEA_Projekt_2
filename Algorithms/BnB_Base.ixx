module;

#include <limits>
#include <utility>
#include <chrono>

export module BnB_Base;

import IAtspAlgorithm;
import TestData;
import AlgorithmResult;
import DefinitelyNotAVector;
import BnBNode;
import NN;

export class BnB_Base : public IAtspAlgorithm
{
public:
    void SetUseInitialSolution(bool useInitial)
    {
        useInitialSolution_ = useInitial;
    }

protected:
    bool useInitialSolution_ = true;
    static constexpr int    TIME_LIMIT_SECONDS = 300;
    static constexpr size_t MAX_NODES          = 10000000;
    static constexpr int    INFINITY_VALUE     = std::numeric_limits<int>::max();

    static int ReduceMatrix(BnBNode& node, int numberOfCities)
    {
        int totalReduction = 0;

        for (int row = 0; row < numberOfCities; ++row)
        {
            int rowMin = INFINITY_VALUE;
            for (int col = 0; col < numberOfCities; ++col) {
                if (node.at(row, col) != -1 && node.at(row, col) < rowMin) {
                    rowMin = node.at(row, col);

                }
            }

            if (rowMin != INFINITY_VALUE && rowMin > 0)
            {
                totalReduction += rowMin;
                for (int col = 0; col < numberOfCities; ++col) {
                    if (node.at(row, col) != -1) {
                        node.at(row, col) -= rowMin;
                    }
                }
            }
        }

        for (int col = 0; col < numberOfCities; ++col)
        {
            int colMin = INFINITY_VALUE;
            for (int row = 0; row < numberOfCities; ++row) {
                if (node.at(row, col) != -1 && node.at(row, col) < colMin) {
                    colMin = node.at(row, col);
                }
            }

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

    // --- Tworzenie węzła korzenia ---
    static BnBNode CreateRootNode(const TestData& data)
    {
        int numberOfCities = data.size;
        BnBNode root;
        root.allocateMatrix(numberOfCities);
        for (int row = 0; row < numberOfCities; ++row)
            for (int col = 0; col < numberOfCities; ++col)
                root.at(row, col) = data.matrix[row][col];

        root.lowerBound      = ReduceMatrix(root, numberOfCities);
        root.allocatePath(1);
        root.visitedPath[0]  = 0;
        root.treeLevel       = 0;
        root.lastVisitedCity = 0;
        return root;
    }

    // --- Rozwiązanie początkowe z NN ---
    struct InitialSolution
    {
        int  upperBound;
        int* bestPath;
        int  bestPathLength;
    };

    InitialSolution GetInitialSolution(const TestData& data) const
    {
        InitialSolution sol;
        sol.upperBound     = INFINITY_VALUE;
        sol.bestPath       = nullptr;
        sol.bestPathLength = 0;

        if (useInitialSolution_)
        {
            NN nearestNeighbour;
            AlgorithmResult nnResult = nearestNeighbour.SolveProblem(data);
            sol.upperBound     = nnResult.cost;
            sol.bestPathLength = static_cast<int>(nnResult.path.size());
            sol.bestPath       = new int[sol.bestPathLength];
            for (int i = 0; i < sol.bestPathLength; ++i)
                sol.bestPath[i] = nnResult.path[i];
        }

        return sol;
    }

    // --- Sprawdzenie kompletnego rozwiązania ---
    // Oblicza rzeczywisty koszt trasy z oryginalnej macierzy.
    // Jeśli koszt < upperBound, aktualizuje upperBound i bestPath.
    static void TryUpdateBestSolution(
        const BnBNode& node,
        const TestData& data,
        int numberOfCities,
        int& upperBound,
        int*& bestTourPath,
        int& bestTourLength)
    {
        int totalCost   = 0;
        bool isValid    = true;

        for (int i = 0; i < node.pathLength; ++i)
        {
            int from = node.visitedPath[i];
            int to   = (i + 1 < node.pathLength) ? node.visitedPath[i + 1] : 0;
            int cost = data.matrix[from][to];
            if (cost == -1) { isValid = false; break; }
            totalCost += cost;
        }

        if (isValid && totalCost < upperBound)
        {
            upperBound = totalCost;
            delete[] bestTourPath;
            bestTourLength = numberOfCities + 1;
            bestTourPath   = new int[bestTourLength];
            for (int i = 0; i < numberOfCities; ++i)
                bestTourPath[i] = node.visitedPath[i];
            bestTourPath[numberOfCities] = 0;
        }
    }

    // --- Generowanie dzieci (rozgałęzienie po miastach) ---
    // Dla każdego nieodwiedzonego miasta tworzy węzeł dziecka.
    // Wywołuje callback(childNode) dla każdego dziecka z lb < upperBound.
    template<typename InsertCallback>
    static void GenerateChildren(
        const BnBNode& parent,
        int numberOfCities,
        int upperBound,
        InsertCallback insertIntoStructure)
    {
        for (int nextCity = 0; nextCity < numberOfCities; ++nextCity)
        {
            if (parent.isInPath(nextCity))
                continue;

            if (parent.at(parent.lastVisitedCity, nextCity) == -1)
                continue;

            BnBNode child;
            child.copyMatrixFrom(parent);

            int edgeCost = child.at(parent.lastVisitedCity, nextCity);

            for (int col = 0; col < numberOfCities; ++col)
                child.at(parent.lastVisitedCity, col) = -1;

            for (int row = 0; row < numberOfCities; ++row)
                child.at(row, nextCity) = -1;

            child.at(nextCity, 0) = -1;

            int reductionCost = ReduceMatrix(child, numberOfCities);
            child.lowerBound  = parent.lowerBound + edgeCost + reductionCost;

            if (child.lowerBound < upperBound)
            {
                child.allocatePath(parent.pathLength + 1);
                for (int i = 0; i < parent.pathLength; ++i)
                    child.visitedPath[i] = parent.visitedPath[i];
                child.visitedPath[parent.pathLength] = nextCity;

                child.treeLevel       = parent.treeLevel + 1;
                child.lastVisitedCity = nextCity;

                insertIntoStructure(std::move(child));
            }
        }
    }

    // --- Budowanie wyniku ---
    static AlgorithmResult BuildResult(
        int upperBound,
        int* bestTourPath,
        int bestTourLength,
        bool timedOut)
    {
        AlgorithmResult result;
        result.cost    = 0;
        result.timeout = timedOut;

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
};
