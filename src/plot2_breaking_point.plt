set terminal pdf enhanced font "Helvetica,12" size 5,4
set output "network_breaking_point.pdf"

# Grid and Style Setup
set grid xtics ytics ls 12 lc rgb "#dddddd" lt 1 lw 1
set tics nomirror
# Positioned in the top-left to avoid colliding with the exponential spike on the right
set key top left box lw 1 lc rgb "#aaaaaa"

# Axis Titles and Scaling
set title "System Latency & Network Breaking Point" font "Helvetica-Bold,14"
set xlabel "Total System Offered Load (Mbps)" font "Helvetica,11"
set ylabel "Mean System-Wide Delay (ms)" font "Helvetica,11"

# Ranges are perfectly matched to your data limits (Max Load: 450.56 Mbps, Max Delay: 81.24 ms)
set xrange [0:500]
set yrange [0:100]

# Plot line (Column 1 vs Column 3)
plot "master_sweep.dat" using 1:3 with linespoints lw 2.5 lc rgb "#cc0000" pt 5 ps 1.2 title "System-Wide Average Delay"
