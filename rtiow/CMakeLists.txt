add_executable(raytracing raytracing.cpp)
find_package(Threads REQUIRED)
target_link_libraries(raytracing PRIVATE pnmstream Threads::Threads)
