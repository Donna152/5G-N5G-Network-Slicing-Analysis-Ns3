# Set terminal output to a high-quality vector PDF
set terminal pdf dashed enhanced font "Helvetica,12" size 5,4
set output "capacity_saturation_profile.pdf"

# Grid and Style Setup
set grid xtics ytics ls 12 lc rgb "#dddddd" lt 1 lw 1
set tics nomirror
set key top left box lw 1 lc rgb "#aaaaaa"

# Axis Titles and Scaling
set title "5G Cell Site Capacity Saturation Curve" font "Helvetica-Bold,14"
set xlabel "Total System Offered Load (Mbps)" font "Helvetica,11"
set ylabel "Total System Carried Throughput (Mbps)" font "Helvetica,11"

# Symmetrical ranges allow the 1:1 reference line to sit at a perfect 45-degree angle
set xrange [0:500]
set yrange [0:500]

# Plot line (Column 1 vs Column 2)
plot "master_sweep.dat" using 1:2 with linespoints lw 2.5 lc rgb "#0066cc" pt 7 ps 1.2 title "Measured Carried Throughput", \
     x with lines dt 2 lw 1.5 lc rgb "#999999" title "Ideal 1:1 Reference Line"
