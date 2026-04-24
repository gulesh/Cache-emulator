#!/bin/bash
# Table 8 & 9: blocked mxm dim=480 f=32 — single-level vs multilevel

# move up a dir
cd ..

BIN="./cache-sim"
ARGS="-a mxm_block -d 480 -f 32 -c 32768 -n 8 -b 64 -r LRU"

echo "========================================"
echo " L1 Only"
echo "========================================"
$BIN $ARGS

echo ""
echo "========================================"
echo " L1 + L2"
echo "========================================"
$BIN $ARGS -m
