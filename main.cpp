#include <iostream>
#include <fstream>
#include <string>
#include <iomanip>

import BFHeap;
import NN;
import RNN;
import RandomAlgorithm;
import BnB_DFS;
import BnB_BFS;
import BnB_BestFirst;
import IAtspAlgorithm;
import AlgorithmTester;
import RandomDataGenerator;
import FileDataProvider;
import TestData;
import AlgorithmResult;
import DefinitelyNotAVector;

static const int TEST_SIZES[] = {12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22};
static constexpr int NUM_SIZES = 11;
static constexpr int NUM_INST = 10;

void RunSingle(int type, const TestData& data)
{
    std::string useInit;
    std::cout << "Uzyc rozwiazania poczatkowego NN? (tak/nie): ";
    std::cin >> useInit;
    bool useNN = (useInit == "tak" || useInit == "t" || useInit == "T");

    if (type == 0) { BnB_DFS a; a.SetUseInitialSolution(useNN); AlgorithmTester::RunBnBSingleResult(a, data); }
    else if (type == 1) { BnB_BFS a; a.SetUseInitialSolution(useNN); AlgorithmTester::RunBnBSingleResult(a, data); }
    else { BnB_BestFirst a; a.SetUseInitialSolution(useNN); AlgorithmTester::RunBnBSingleResult(a, data); }
}

void RunTimeExperiment()
{
    std::ofstream csv("bnb_times.csv");
    if (!csv) { std::cout << "Blad otwarcia bnb_times.csv\n"; return; }
    csv << "Algorithm,N,Avg_Time_ms,Timeout_pct\n";

    const char* names[] = {"BnB_DFS", "BnB_BFS", "BnB_BestFirst"};

    for (int a = 0; a < 3; ++a)
    {
        std::cout << "\n--- " << names[a] << " ---\n";

        for (int si = 0; si < NUM_SIZES; ++si)
        {
            int n = TEST_SIZES[si];
            std::cout << "  N=" << n << " ... ";

            AlgorithmTester::BnBTimeResult res;
            if (a == 0) { BnB_DFS alg; alg.SetUseInitialSolution(true); res = AlgorithmTester::TestBnBExecutionTime(alg, n, NUM_INST); }
            else if (a == 1) { BnB_BFS alg; alg.SetUseInitialSolution(true); res = AlgorithmTester::TestBnBExecutionTime(alg, n, NUM_INST); }
            else { BnB_BestFirst alg; alg.SetUseInitialSolution(true); res = AlgorithmTester::TestBnBExecutionTime(alg, n, NUM_INST); }

            std::cout << std::fixed << std::setprecision(3) << res.averageTimeMs
                      << " ms | " << std::setprecision(1) << res.timeoutPercent << "% timeout\n";

            csv << names[a] << "," << n << ","
                << std::fixed << std::setprecision(3) << res.averageTimeMs << ","
                << std::setprecision(1) << res.timeoutPercent << "\n";
            csv.flush();

            if (res.allTimedOut)
            {
                std::cout << "  100% timeout, pomijam wieksze N\n";
                break;
            }
        }
    }
    std::cout << "\nZapisano: bnb_times.csv\n";
}

void RunInitialSolutionExperiment()
{
    std::ofstream csv("bnb_initial_solution.csv");
    if (!csv) { std::cout << "Blad otwarcia bnb_initial_solution.csv\n"; return; }
    csv << "Algorithm,N,Avg_Time_With_NN_ms,Avg_Time_Without_NN_ms,Speedup\n";

    const char* names[] = {"BnB_DFS", "BnB_BFS", "BnB_BestFirst"};

    for (int a = 0; a < 3; ++a)
    {
        std::cout << "\n--- " << names[a] << " ---\n";

        for (int si = 0; si < NUM_SIZES; ++si)
        {
            int n = TEST_SIZES[si];
            std::cout << "  N=" << n << " ... ";

            AlgorithmTester::BnBComparisonResult res;
            if (a == 0)
            {
                BnB_DFS withNN, withoutNN;
                withNN.SetUseInitialSolution(true);
                withoutNN.SetUseInitialSolution(false);
                res = AlgorithmTester::TestBnBInitialSolutionImpact(withNN, withoutNN, n, NUM_INST);
            }
            else if (a == 1)
            {
                BnB_BFS withNN, withoutNN;
                withNN.SetUseInitialSolution(true);
                withoutNN.SetUseInitialSolution(false);
                res = AlgorithmTester::TestBnBInitialSolutionImpact(withNN, withoutNN, n, NUM_INST);
            }
            else
            {
                BnB_BestFirst withNN, withoutNN;
                withNN.SetUseInitialSolution(true);
                withoutNN.SetUseInitialSolution(false);
                res = AlgorithmTester::TestBnBInitialSolutionImpact(withNN, withoutNN, n, NUM_INST);
            }

            std::cout << std::fixed << std::setprecision(3)
                      << "z NN: " << res.avgTimeWithNN << " ms | bez NN: " << res.avgTimeWithoutNN
                      << " ms | " << std::setprecision(2) << res.speedup << "x\n";

            csv << names[a] << "," << n << ","
                << std::fixed << std::setprecision(3) << res.avgTimeWithNN << ","
                << res.avgTimeWithoutNN << ","
                << std::setprecision(2) << res.speedup << "\n";
            csv.flush();

            if (res.allTimedOut)
            {
                std::cout << "  100% timeout, pomijam wieksze N\n";
                break;
            }
        }
    }
    std::cout << "\nZapisano: bnb_initial_solution.csv\n";
}

int main()
{
    TestData current_data;
    int choice;

    do
    {
        std::cout << "\n========== MENU (ATSP B&B) ==========\n"
                  << "1. Wczytaj dane z pliku\n"
                  << "2. Wygeneruj dane losowe\n"
                  << "3. Wyswietl macierz\n"
                  << "4. B&B DFS\n"
                  << "5. B&B BFS\n"
                  << "6. B&B Best-First (Little)\n"
                  << "7. Eksperymenty czasowe -> bnb_times.csv\n"
                  << "8. Wplyw rozw. poczatkowego -> bnb_initial_solution.csv\n"
                  << "0. Wyjscie\n"
                  << "=====================================\n"
                  << "Wybor: ";

        if (!(std::cin >> choice))
        {
            std::cin.clear();
            std::string dummy;
            std::cin >> dummy;
            choice = -1;
        }

        switch (choice)
        {
        case 1: {
            std::string path;
            std::cout << "Sciezka: ";
            std::cin >> path;
            FileDataProvider fdp(path);
            current_data = fdp.GetRequiredData();
            if (current_data.size > 0) std::cout << "OK (N=" << current_data.size << ")\n";
            else std::cout << "Blad wczytywania.\n";
            break;
        }
        case 2: {
            int n, lo, hi;
            std::cout << "N: "; std::cin >> n;
            std::cout << "Min waga: "; std::cin >> lo;
            std::cout << "Max waga: "; std::cin >> hi;
            RandomDataGenerator rdg(n, lo, hi);
            current_data = rdg.GetRequiredData();
            std::cout << "Wygenerowano " << n << "x" << n << "\n";
            break;
        }
        case 3:
            if (current_data.size > 0) AlgorithmTester::DisplayMatrix(current_data);
            else std::cout << "Brak danych.\n";
            break;
        case 4:
            if (current_data.size > 0) RunSingle(0, current_data);
            else std::cout << "Brak danych.\n";
            break;
        case 5:
            if (current_data.size > 0) RunSingle(1, current_data);
            else std::cout << "Brak danych.\n";
            break;
        case 6:
            if (current_data.size > 0) RunSingle(2, current_data);
            else std::cout << "Brak danych.\n";
            break;
        case 7:
            RunTimeExperiment();
            break;
        case 8:
            RunInitialSolutionExperiment();
            break;
        case 0:
            std::cout << "Koniec.\n";
            break;
        default:
            std::cout << "Bledny wybor.\n";
        }
    } while (choice != 0);

    return 0;
}
