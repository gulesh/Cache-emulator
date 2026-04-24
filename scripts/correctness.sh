#!/bin/bash
# Usage: ./run_correctness.sh [-p] [-m]

# move up a dir
cd ..

PRINT=""
if [[ "$1" == "-p" ]]; then
    PRINT="-p"
fi

MULTI=""
if [[ "$2" == "-m" ]]; then
    MULTI="-m"
fi

BINARY="./cache-sim"
ARGS="-c 4096 -b 64 -n 2 -r LRU -d 9"

echo "========================================"
echo "  daxpy"
echo "========================================"
$BINARY $ARGS -a daxpy $PRINT $MULTI

echo ""
echo "========================================"
echo "  mxm"
echo "========================================"
$BINARY $ARGS -a mxm $PRINT $MULTI

echo ""
echo "========================================"
echo "  mxm_block  (f=3)"
echo "========================================"
$BINARY $ARGS -a mxm_block -f 3 $PRINT $MULTI
