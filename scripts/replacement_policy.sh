#!/bin/bash
# all default settings

# move up a dir
cd ..

BIN="./cache-sim"

echo "========================================"
echo " TABLE 7: Replacement Policy"
echo "========================================"

echo ""
echo "--- Random ---"
$BIN $CACHE -r random 

echo ""
echo "---  FIFO ---"
$BIN $CACHE -r FIFO 

echo ""
echo "--- LRU ---"
$BIN $CACHE -r LRU


