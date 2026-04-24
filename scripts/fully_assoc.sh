#!/bin/bash
# Table 3: Matrix Multiply Problem Size Analysis -- Fully Associative

# move up a dir
cd ..

BIN="./cache-sim"
CACHE="-c 65536 -b 64 -n 1024 -r LRU"

echo "========================================"
echo " TABLE 6: Fully Associative (assoc=1024)"
echo "========================================"

echo ""
echo "--- dim=480  mxm (regular) ---"
$BIN $CACHE -a mxm -d 480

echo ""
echo "--- dim=480  mxm_block  f=32 ---"
$BIN $CACHE -a mxm_block -d 480 -f 32

echo ""
echo "--- dim=488  mxm (regular) ---"
$BIN $CACHE -a mxm -d 488

echo ""
echo "--- dim=488  mxm_block  f=8 ---"
$BIN $CACHE -a mxm_block -d 488 -f 8

echo ""
echo "--- dim=512  mxm (regular) ---"
$BIN $CACHE -a mxm -d 512

echo ""
echo "--- dim=512  mxm_block  f=32 ---"
$BIN $CACHE -a mxm_block -d 512 -f 32
