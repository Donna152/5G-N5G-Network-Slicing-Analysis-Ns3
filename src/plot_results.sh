#!/bin/bash

# Grab the current folder where the user is standing
CURRENT_DIR=$(pwd)
DATA_FILE="$CURRENT_DIR/master_sweep.dat"

# Check if the data file actually exists before trying to plot
if [ ! -f "$DATA_FILE" ]; then
    echo "Error: master_sweep.dat not found in $CURRENT_DIR"
    echo "Please run your simulation sweep first to generate the data."
    exit 1
fi

echo "Generating all 5 performance plots from master_sweep.dat..."

# Define the paths to all 5 individual Gnuplot script files
PLT_FILE1="$CURRENT_DIR/plot1_capacity_saturation.plt"
PLT_FILE2="$CURRENT_DIR/plot2_breaking_point.plt"
PLT_FILE3="$CURRENT_DIR/plot3_throughput_vs_delay.plt"
PLT_FILE4="$CURRENT_DIR/plot4_qos_validation.plt"
PLT_FILE5="$CURRENT_DIR/plot5_system_loading.plt"

# Check and execute each Gnuplot script file sequentially
if [ -f "$PLT_FILE1" ]; then gnuplot "$PLT_FILE1"; else echo "Skipping: $PLT_FILE1 not found"; fi
if [ -f "$PLT_FILE2" ]; then gnuplot "$PLT_FILE2"; else echo "Skipping: $PLT_FILE2 not found"; fi
if [ -f "$PLT_FILE3" ]; then gnuplot "$PLT_FILE3"; else echo "Skipping: $PLT_FILE3 not found"; fi
if [ -f "$PLT_FILE4" ]; then gnuplot "$PLT_FILE4"; else echo "Skipping: $PLT_FILE4 not found"; fi
if [ -f "$PLT_FILE5" ]; then gnuplot "$PLT_FILE5"; else echo "Skipping: $PLT_FILE5 not found"; fi

echo "All available plots have been generated successfully in PDF format!"
