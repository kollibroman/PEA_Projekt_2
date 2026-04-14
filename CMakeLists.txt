cmake_minimum_required(VERSION 4.1)
project(Projekt_2)

set(CMAKE_GENERATOR "Ninja" CACHE INTERNAL "" FORCE)
set(CMAKE_CXX_STANDARD 26)
add_compile_options(-O3 -march=native -flto -fno-plt)
add_link_options(-flto -O3 -march=native)

add_executable(Projekt_2 main.cpp)

target_sources(Projekt_2 PUBLIC
        FILE_SET CXX_MODULES FILES
        Abstractions/IAtspAlgorithm.ixx
        Algorithms/NN.ixx
        Algorithms/RNN.ixx
        Algorithms/BF.ixx
        Algorithms/BFHeap.ixx
        Algorithms/RandomAlgorithm.ixx
        Algorithms/BnB_DFS.ixx
        Algorithms/BnB_BFS.ixx
        Algorithms/BnB_BestFirst.ixx
        Algorithms/BnB_Base.ixx
        Infrastructure/AlgorithmTester.ixx
        Abstractions/IDataProvider.ixx
        Data/RandomDataGenerator.ixx
        Data/FileDataProvider.ixx
        DefinitelyNotADataStructures/DefinitelyNotAVector.ixx
        Models/TestData.ixx
        Models/AlgorithmResult.ixx
        Models/BnBNode.ixx
        Infrastructure/Parser.ixx
        Infrastructure/CsvWriter.ixx
)

