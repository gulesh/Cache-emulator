#!/bin/bash
# Table 3: Cache Size — blocked mxm, all other settings at defaults

# move up a dir
cd ..

make

echo "========================================" | tee -a results.txt
echo "TABLE 3: CACHE SIZE" | tee -a results.txt
echo "========================================" | tee -a results.txt

for c in 4096 8192 16384 32768 65536 131072 262144 524288; do
    echo "===== Cache Size = $c =====" | tee -a results.txt
    ./cache-sim -c "$c" -a mxm_block | tee -a results.txt
    echo "" | tee -a results.txt
done
