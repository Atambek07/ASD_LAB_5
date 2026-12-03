cmake_minimum_required(VERSION 3.20)
project(LAB_5)

set(CMAKE_CXX_STANDARD 14)

# В каждом .cpp своя main(), поэтому одна цель на файл
foreach(t Lab5_Dynamic SR1_CircularList SR2_MergeLists SR3_EvenOddLists SR4_StringList SR5_SortList)
    add_executable(${t} ${t}.cpp)
endforeach()
