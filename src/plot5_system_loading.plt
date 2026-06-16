set terminal pdf enhanced font "Helvetica,12" size 5,4
set output "system_loading_profile.pdf"

# Grid and Style Setup
set grid xtics ytics ls 12 lc rgb "#dddddd" lt 1 lw 1
set tics nomirror

# Enable the right-hand side (Y2) axis tics
set y2tics

# Position the legend box so it stays out of the way of data lines
set key top left box lw 1 lc rgb "#aaaaaa"

# Axis Titles and Scaling
set title "Aggregate 5G Core System Loading Profile" font "Helvetica-Bold,14"
set xlabel "Total System Offered Load (Mbps)" font "Helvetica,11"

# Left Y-Axis for Throughput
set ylabel "Total System Carried Throughput (Mbps)" font "Helvetica,11"
# Right Y-Axis for Delay
set y2label "Mean System-Wide Delay (ms)" font "Helvetica,11"

# X-axis spans your full sweep range
set xrange [0:500]

# Left Y-Axis range optimized for your 230.74 Mbps throughput ceiling
set yrange [0:250]

# Right Y-Axis range optimized for your 81.24 ms maximum delay spike
set y2range [0:100]

# THE MAPPING: 
# Throughput uses the default axes (x1y1). 
# Delay is explicitly assigned to the right axis (x1y2) using 'axes x1y2'.
plot "master_sweep.dat" using 1:2 axes x1y1 with linespoints lw 2 lc rgb "#008080" pt 11 ps 1.2 title "Throughput (Mbps)", \
     "master_sweep.dat" using 1:3 axes x1y2 with linespoints lw 2 lc rgb "#d95f02" pt 4 ps 1.2 title "Delay (ms)"
