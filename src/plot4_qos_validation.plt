set terminal pdf enhanced font "Helvetica,12" size 5,4
set output "qos_slicing_validation.pdf"

# Grid and Style Setup
set grid xtics ytics ls 12 lc rgb "#dddddd" lt 1 lw 1
set tics nomirror
set key top left box lw 1 lc rgb "#aaaaaa" spacing 1.3 width 2

# Axis Titles and Styling
set title "5G QoS Slicing Latency Verification" font "Helvetica-Bold,14"
set xlabel "Individual Traffic Stream (Flow ID)" font "Helvetica,11"
set ylabel "Per-Flow Mean Latency (ms)" font "Helvetica,11"

# Ranges optimized to separate and frame your high-load flow latency metrics cleanly
set xrange [0:3]
set yrange [0:180]

# Filter criteria: If column 6 (Port) matches target, plot column 4 (Delay). Else discard (1/0)
plot "simulation_data.dat" using 1:($6==1234 ? $4 : 1/0) with points pt 7 ps 1.8 lc rgb "#228b22" title "URLLC Slice (Port 1234)", \
     "simulation_data.dat" using 1:($6==1235 ? $4 : 1/0) with points pt 7 ps 1.8 lc rgb "#ff8c00" title "Best-Effort Slice (Port 1235)"
