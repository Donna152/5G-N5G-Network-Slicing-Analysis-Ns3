#!/bin/bash

# 1. Grab the current terminal folder
CURRENT_WORKING_DIR=$(pwd)
NS3_DIR="$HOME/ns-3.46"

# 2. Initialize the file with headers
cat << 'EOF' > "$CURRENT_WORKING_DIR/master_sweep.dat"
# 5G NR Parameter Sweep: System-Wide Performance Metrics
# Columns:
# 1: Total_Offered_Load(Mbps) 
# 2: Mean_System_Throughput(Mbps) 
# 3: Mean_System_Delay(ms)
# -----------------------------------------------------------
EOF

echo "Starting Automated 5G Slicing Parameter Sweep..."
echo "Target output file: $CURRENT_WORKING_DIR/master_sweep.dat"

# Move to the ns-3 directory to run simulations
cd "$NS3_DIR" || exit

# 3. Array of targets mapping: Total_Load -> Target_Lambda_Value
# Based on the baseline ratio where 112.64 Mbps system load maps to lambda=10000
loads=( "22.528000" "56.320000" "112.640000" "225.280000" "450.560000" )
lambdas=( "2000"     "5000"     "10000"     "20000"     "40000"     )

# 4. Loop through the indices of the evaluation data points
for i in "${!loads[@]}"
do
    load="${loads[$i]}"
    lambda="${lambdas[$i]}"

    echo "========================================================"
    echo "RUNNING SIMULATION FOR OFFERED LOAD: $load Mbps (Lambda: $lambda)"
    echo "========================================================"
    
    # 5. Execute using the correct options accepted by your C++ script
    ./ns3 run "scratch/5g-network-slicing-simulation --lambdaUll=$lambda --lambdaBe=$lambda" 2>&1 | tee 5g_simulation_results.txt
    
    # 6. Advanced AWK calculation to compute System Averages from individual flows
    metrics=$(awk '
        /Throughput:/ { sum_tp += $2 }
        /Mean delay:/ { sum_delay += $3; count++ }
        END { 
            if (count > 0) 
                printf "%.6f %.6f", sum_tp, (sum_delay / count);
            else 
                printf "0.000000 0.000000";
        }
    ' 5g_simulation_results.txt)

    # Split the calculated metrics into variables
    throughput=$(echo "$metrics" | cut -d' ' -f1)
    delay=$(echo "$metrics" | cut -d' ' -f2)
    
    # Clean up temp log
    rm -f 5g_simulation_results.txt
    
    # 7. Append the formatted row into the current directory file
    printf "%-15s %-28s %-15s\n" "$load" "$throughput" "$delay" >> "$CURRENT_WORKING_DIR/master_sweep.dat"
    
    echo ""
    echo "Appended to matrix: Load=$load | Total System Throughput=$throughput | Avg System Delay=$delay"
    echo ""
done

echo "--------------------------------------------------------"
echo "Sweep Complete! master_sweep.dat generated successfully at: $CURRENT_WORKING_DIR/master_sweep.dat"
