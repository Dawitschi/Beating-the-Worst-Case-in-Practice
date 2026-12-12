
set(EXECUTABLE_FILES
    run.cpp
    convert_to_edgelist.cpp
    graph_generator.cpp
        algorithms/run_dominance.cpp
    run_dominance_with_diff_var.cpp
        algorithms/bbfs.cpp
        measurements/run_locality.cpp
)

foreach (file ${EXECUTABLE_FILES})
    get_filename_component(executable ${file} NAME_WE)
    add_executable(${executable} ${file})
    target_link_libraries(${executable} PRIVATE framework cli11)
endforeach ()

# Graph-only CSV generation for the R analysis.
add_executable(graph_properties measurements/graph_properties.cpp)
target_link_libraries(graph_properties PRIVATE framework)

add_executable(degrees degrees.cpp)
target_link_libraries(degrees PRIVATE framework)

