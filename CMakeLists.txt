cmake_minimum_required(VERSION 3.16)
project(CppTaskScheduler CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include_directories(include)

set(SCHEDULER_SOURCES
    src/execution/ThreadPool.cpp
    src/execution/RetryManager.cpp
    src/scheduler/SchedulerEngine.cpp
    src/scheduler/CronParser.cpp
    src/persistence/PersistenceManager.cpp
    src/utils/Validation.cpp
    src/api/JobController.cpp
)

add_executable(task_scheduler
    src/main.cpp
    ${SCHEDULER_SOURCES}
)

# Added pthread references required across standard Unix execution containers
target_link_libraries(task_scheduler PRIVATE pthread)
target_compile_options(task_scheduler PRIVATE -Wall -Wextra -Wpedantic)