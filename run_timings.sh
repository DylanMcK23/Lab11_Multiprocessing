# Dylan McKinney
# Cpe 2600-121 Lab 11
# run_timings.sh
# Usage: make && ./run_timings.sh
echo "processes, seconds" > results.csv
TIMEFORMAT=%R
for n in 1 2 5 10 20 50
do
    rm -f mandel*.jpg
    secs=$( { time ./mandelmovie -n $n > /dev/null; } 2>&1 )
    echo "$n,$secs" | tee -a results.csv
done