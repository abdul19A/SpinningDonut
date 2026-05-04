n=3
a=0

for i in $(seq 1 $n)
do   
    START=$(date +%s.%N)
    ./main.exe -t
    END=$(date +%s.%N)

    DURATION=$(echo "$END - $START" | bc)
    a=$(echo "$a + $DURATION" | bc)

    echo "attempt $i: $DURATION s"
done

AVG=$(echo "$a / $n" | bc -l)

echo "Donut execution took $AVG seconds on average"