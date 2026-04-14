module;

#include <chrono>
#include <iostream>
#include <iomanip>
#include <string>

export module AlgorithmTester;

import IAtspAlgorithm;
import TestData;
import AlgorithmResult;
import IDataProvider;
import RandomDataGenerator;
import DefinitelyNotAVector;
import CsvWriter;

export namespace AlgorithmTester
{
    void RunAndPrintSingleResult(const IAtspAlgorithm& algorithm, 
                                 const TestData& data)
    {
        std::cout << "\n=== SZCZEGOLOWY WYNIK ALGORYTMU ===\n";
        
        auto start = std::chrono::high_resolution_clock::now();
        AlgorithmResult result = algorithm.SolveProblem(data);
        auto end = std::chrono::high_resolution_clock::now();
        
        std::chrono::duration<double, std::milli> duration = end - start;
        
        std::cout << "Rozmiar problemu (N): " << data.size << "\n";
        std::cout << "Czas wykonania:       " << std::fixed << std::setprecision(3) << duration.count() << " ms\n";
        std::cout << "Calkowity koszt:      " << result.cost << "\n";
        
        std::cout << "Znaleziona sciezka:   ";
        
        size_t path_length = result.path.size(); 
        
        for (size_t i = 0; i < path_length; ++i)
        {
            std::cout << result.path[i];
            if (i < path_length - 1)
            {
                std::cout << " -> ";
            }
        }
        std::cout << "\n===================================\n\n";
    }

    void DisplayMatrix(const TestData& data)
    {
        std::cout << "\n=== MACIERZ KOSZTOW (N = " << data.size << ") ===\n";
        for (int i = 0; i < data.size; ++i)
        {
            for (int j = 0; j < data.size; ++j)
            {
                std::cout << std::setw(4) << data.matrix[i][j] << " ";
            }
            std::cout << "\n";
        }
        std::cout << "===================================\n";
    }

    struct BnBTimeResult
    {
        double averageTimeMs;
        double timeoutPercent;
        bool allTimedOut;
    };

    BnBTimeResult TestBnBExecutionTime(
        const IAtspAlgorithm& algorithm,
        int problemSize,
        int numberOfInstances)
    {
        double totalTimeMs = 0.0;
        int timeoutCount   = 0;

        for (int i = 0; i < numberOfInstances; ++i)
        {
            RandomDataGenerator generator(problemSize);
            TestData data = generator.GetRequiredData();

            auto start = std::chrono::high_resolution_clock::now();
            AlgorithmResult result = algorithm.SolveProblem(data);
            auto end   = std::chrono::high_resolution_clock::now();

            totalTimeMs += std::chrono::duration<double, std::milli>(end - start).count();
            if (result.timeout)
                ++timeoutCount;
        }

        BnBTimeResult out;
        out.averageTimeMs  = totalTimeMs / numberOfInstances;
        out.timeoutPercent = static_cast<double>(timeoutCount) / numberOfInstances * 100.0;
        out.allTimedOut    = (timeoutCount == numberOfInstances);
        return out;
    }

    struct BnBComparisonResult
    {
        double avgTimeWithNN;
        double avgTimeWithoutNN;
        double speedup;
        bool allTimedOut;
    };

    BnBComparisonResult TestBnBInitialSolutionImpact(
        const IAtspAlgorithm& algorithmWithNN,
        const IAtspAlgorithm& algorithmWithoutNN,
        int problemSize,
        int numberOfInstances)
    {
        double totalWith    = 0.0;
        double totalWithout = 0.0;
        int toWith = 0, toWithout = 0;

        for (int i = 0; i < numberOfInstances; ++i)
        {
            RandomDataGenerator generator(problemSize);
            TestData data = generator.GetRequiredData();

            auto t0 = std::chrono::high_resolution_clock::now();
            AlgorithmResult r1 = algorithmWithNN.SolveProblem(data);
            auto t1 = std::chrono::high_resolution_clock::now();
            totalWith += std::chrono::duration<double, std::milli>(t1 - t0).count();
            if (r1.timeout) ++toWith;

            t0 = std::chrono::high_resolution_clock::now();
            AlgorithmResult r2 = algorithmWithoutNN.SolveProblem(data);
            t1 = std::chrono::high_resolution_clock::now();
            totalWithout += std::chrono::duration<double, std::milli>(t1 - t0).count();
            if (r2.timeout) ++toWithout;
        }

        BnBComparisonResult out;
        out.avgTimeWithNN    = totalWith / numberOfInstances;
        out.avgTimeWithoutNN = totalWithout / numberOfInstances;
        out.speedup          = (out.avgTimeWithNN > 0) ? out.avgTimeWithoutNN / out.avgTimeWithNN : 0;
        out.allTimedOut      = (toWith == numberOfInstances && toWithout == numberOfInstances);
        return out;
    }

    void RunBnBSingleResult(const IAtspAlgorithm& algorithm, const TestData& data)
    {
        auto start = std::chrono::high_resolution_clock::now();
        AlgorithmResult result = algorithm.SolveProblem(data);
        auto end = std::chrono::high_resolution_clock::now();

        double ms = std::chrono::duration<double, std::milli>(end - start).count();

        std::cout << "N: " << data.size
                  << " | Czas: " << std::fixed << std::setprecision(3) << ms << " ms"
                  << " | Koszt: " << result.cost
                  << " | Timeout: " << (result.timeout ? "TAK" : "NIE")
                  << "\nSciezka: ";

        for (size_t i = 0; i < result.path.size(); ++i)
        {
            if (i > 0) std::cout << " -> ";
            std::cout << result.path[i];
        }
        std::cout << "\n\n";
    }
}