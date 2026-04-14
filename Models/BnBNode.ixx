module;

#include <utility>

export module BnBNode;

// Węzeł drzewa przeszukiwań Branch and Bound.
// Macierz kosztów przechowywana jako flat array int[N*N].
// Dostęp do elementu (wiersz, kolumna) przez metodę at().
export struct BnBNode
{
    int* costMatrix       = nullptr;   // Zredukowana macierz kosztów [N*N]
    int  cityCount        = 0;         // Rozmiar macierzy (N)
    int* visitedPath      = nullptr;   // Ścieżka odwiedzonych miast
    int  pathLength       = 0;         // Liczba miast w ścieżce
    int  lowerBound       = 0;         // Dolne ograniczenie kosztu
    int  treeLevel        = 0;         // Głębokość w drzewie (liczba wybranych krawędzi)
    int  lastVisitedCity  = 0;         // Ostatnio odwiedzone miasto

    // --- Konstruktory i destruktor ---

    BnBNode() = default;

    ~BnBNode()
    {
        delete[] costMatrix;
        delete[] visitedPath;
    }

    BnBNode(const BnBNode& other)
        : cityCount(other.cityCount),
          pathLength(other.pathLength),
          lowerBound(other.lowerBound),
          treeLevel(other.treeLevel),
          lastVisitedCity(other.lastVisitedCity)
    {
        if (other.costMatrix != nullptr && cityCount > 0)
        {
            int totalCells = cityCount * cityCount;
            costMatrix = new int[totalCells];
            for (int i = 0; i < totalCells; ++i)
                costMatrix[i] = other.costMatrix[i];
        }

        if (other.visitedPath != nullptr && pathLength > 0)
        {
            visitedPath = new int[pathLength];
            for (int i = 0; i < pathLength; ++i)
                visitedPath[i] = other.visitedPath[i];
        }
    }

    BnBNode(BnBNode&& other) noexcept
        : costMatrix(other.costMatrix),
          cityCount(other.cityCount),
          visitedPath(other.visitedPath),
          pathLength(other.pathLength),
          lowerBound(other.lowerBound),
          treeLevel(other.treeLevel),
          lastVisitedCity(other.lastVisitedCity)
    {
        other.costMatrix  = nullptr;
        other.visitedPath = nullptr;
        other.cityCount   = 0;
        other.pathLength  = 0;
    }

    BnBNode& operator=(const BnBNode& other)
    {
        if (this == &other)
            return *this;

        delete[] costMatrix;
        delete[] visitedPath;
        costMatrix  = nullptr;
        visitedPath = nullptr;

        cityCount       = other.cityCount;
        pathLength      = other.pathLength;
        lowerBound      = other.lowerBound;
        treeLevel       = other.treeLevel;
        lastVisitedCity = other.lastVisitedCity;

        if (other.costMatrix != nullptr && cityCount > 0)
        {
            int totalCells = cityCount * cityCount;
            costMatrix = new int[totalCells];
            for (int i = 0; i < totalCells; ++i)
                costMatrix[i] = other.costMatrix[i];
        }

        if (other.visitedPath != nullptr && pathLength > 0)
        {
            visitedPath = new int[pathLength];
            for (int i = 0; i < pathLength; ++i)
                visitedPath[i] = other.visitedPath[i];
        }

        return *this;
    }

    BnBNode& operator=(BnBNode&& other) noexcept
    {
        if (this == &other)
            return *this;

        delete[] costMatrix;
        delete[] visitedPath;

        costMatrix      = other.costMatrix;
        cityCount       = other.cityCount;
        visitedPath     = other.visitedPath;
        pathLength      = other.pathLength;
        lowerBound      = other.lowerBound;
        treeLevel       = other.treeLevel;
        lastVisitedCity = other.lastVisitedCity;

        other.costMatrix  = nullptr;
        other.visitedPath = nullptr;
        other.cityCount   = 0;
        other.pathLength  = 0;

        return *this;
    }

    // --- Operatory porównania (dla min-heap) ---

    bool operator<(const BnBNode& other) const { return lowerBound < other.lowerBound; }
    bool operator>(const BnBNode& other) const { return lowerBound > other.lowerBound; }

    // --- Dostęp do macierzy ---

    int& at(int row, int col)             { return costMatrix[row * cityCount + col]; }
    int  at(int row, int col) const       { return costMatrix[row * cityCount + col]; }

    // --- Alokacja ---

    void allocateMatrix(int numberOfCities)
    {
        delete[] costMatrix;
        cityCount  = numberOfCities;
        costMatrix = new int[numberOfCities * numberOfCities];
    }

    void allocatePath(int length)
    {
        delete[] visitedPath;
        pathLength  = length;
        visitedPath = (length > 0) ? new int[length] : nullptr;
    }

    // --- Pomocnicze ---

    bool isInPath(int city) const
    {
        for (int i = 0; i < pathLength; ++i)
            if (visitedPath[i] == city)
                return true;
        return false;
    }

    void copyMatrixFrom(const BnBNode& source)
    {
        allocateMatrix(source.cityCount);
        int totalCells = cityCount * cityCount;
        for (int i = 0; i < totalCells; ++i)
            costMatrix[i] = source.costMatrix[i];
    }
};
