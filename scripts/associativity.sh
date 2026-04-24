#!/bin/bash
# Table 1: Associativity — blocked mxm, all other settings at defaults

# move up a dir
cd ..

make
rm -f results.txt

echo "========================================" | tee -a results.txt
echo "TABLE 1: ASSOCIATIVITY" | tee -a results.txt
echo "========================================" | tee -a results.txt

for n in 1 2 4 8 16; do
    echo "===== Associativity = $n =====" | tee -a results.txt
    ./cache-sim -n "$n" -a mxm_block | tee -a results.txt
    echo "" | tee -a results.txt
done

