cmake_minimum_required(VERSION 3.31)
project(MyTinyShell)

set(CMAKE_CXX_STANDARD 20)

# 1. Tạo file thực thi cho chương trình Shell chính (Chỉ gồm main.cpp)
add_executable(MyTinyShell main.cpp)

# 2. Tạo file thực thi riêng cho lệnh đếm từ 1 đến 10 (Sẽ ra file count1to10.exe)
add_executable(count1to10 count1to10.cpp)

# 3. Tạo file thực thi số 3 để test code của bạn
add_executable(TestApp test.cpp)
