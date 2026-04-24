#!/bin/bash
# Table 2: Block Size — blocked mxm, all other settings at defaults

# move up a dir
cd ..

make

echo "========================================" | tee -a results.txt
echo "TABLE 2: BLOCK SIZE" | tee -a results.txt
echo "========================================" | tee -a results.txt

for b in 8 16 32 64 128 256 512 1024; do
    echo "===== Block Size = $b =====" | tee -a results.txt
    ./cache-sim -b "$b" -a mxm_block | tee -a results.txt
    echo "" | tee -a results.txt
done
