#!/bin/bash

# List of arguments
argsEnergy=(5 10 50 100 500 1000 2000 1000 3000 4000 5000 6000 7000 8000 9000)
argsMode=("xy")

# Path to the ROOT script
root_script="script/plot_graph_varVsHit_electron.C"

# Loop through the arguments and run the ROOT script
for argE in "${argsEnergy[@]}"; do
    for argM in "${argsMode[@]}"; do
        echo "Running job with Energy: $argE MeV and mode: $argM\n"
        root -b -q "${root_script}(${argE}, \"${argM}\")"
    done
done
