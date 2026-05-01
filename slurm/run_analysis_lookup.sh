#!/bin/bash

# List of arguments
particle=("e-")
# particle=("e-" "gamma" "mu-", "pi-", "neutron",)
argsEnergy=(5 10 50 100 500 1000 2000 1000 3000 4000 5000 6000 7000 8000 9000 10000 11000)
argsMode=("xy")

# Path to the ROOT script
root_script="script/plot_graph_varVsHit.C"

# Loop through the arguments and run the ROOT script
for argP in "${particle[@]}"; do
    for argE in "${argsEnergy[@]}"; do
        echo "Running job with particle: $argP and Energy: $argE MeV."
        root -q -b "${root_script}(\"${argP}\",${argE})"
    done
done
