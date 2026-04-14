export module AlgorithmResult;

import DefinitelyNotAVector;

export struct AlgorithmResult
{
    int cost;
    DefinitelyNotAVector<int> path;
    bool timeout = false;  // Czy wynik przerwany z powodu limitu czasowego
};