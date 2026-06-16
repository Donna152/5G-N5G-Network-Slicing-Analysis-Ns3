# Set terminal output to a high-quality vector PDF
set terminal pdf enhanced font "Helvetica,12" size 5,4
set output "throughput_vs_delay_curve.pdf"

# Grid and Style Setup
set grid xtics ytics ls 12 lc rgb "#dddddd" lt 1 lw 1
set tics nomirror
# Positioned top-left so the text stays clear of the curve rising on the right
set key top left box lw 1 lc rgb "#aaaaaa"

# Axis Titles and Scaling (Mathematical Standard: Delay f(Throughput))
set title "5G Cell Site Delay vs. Throughput Performance" font "Helvetica-Bold,14"
set xlabel "Total System Carried Throughput (Mbps)" font "Helvetica,11"
set ylabel "Mean System-Wide Delay (ms)" font "Helvetica,11"

# X-axis updated to 300 to fully contain your 230.74 Mbps saturation plateau
set xrange [0:300]
set yrange [0:100]

# THE MATHEMATICAL MAPPING: Column 2 (Throughput) is X, Column 3 (Delay) is Y
plot "master_sweep.dat" using 2:3 with linespoints lw 2.5 lc rgb "#800080" pt 9 ps 1.2 title "Delay-Throughput Profile"
