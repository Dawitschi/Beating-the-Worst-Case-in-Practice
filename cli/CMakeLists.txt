
set(EXECUTABLE_FILES
    run.cpp
    convert_to_edgelist.cpp
    graph_generator.cpp
        algorithms/run_dominance.cpp
        algorithms/run_dominance_with_diff_var.cpp
        algorithms/bbfs.cpp
        algorithms/run_ifub.cpp
        measurements/run_locality.cpp
        measurements/run_girg_exp.cpp
)

foreach (file ${EXECUTABLE_FILES})
    get_filename_component(executable ${file} NAME_WE)
    add_executable(${executable} ${file})
    target_link_libraries(${executable} PRIVATE framework cli11)
endforeach ()

find_package(Threads REQUIRED)
target_link_libraries(run_ifub PRIVATE Threads::Threads)

add_executable(degrees measurements/degrees.cpp)
target_link_libraries(degrees PRIVATE framework cli11)

