#!/bin/bash
# times every sample input at 1, 2, 4 and 8 processes, with and without the morton ordering,
# and writes the results to results/times.csv.
# usage: bash run_sweep.sh [input dir, default ~/workspace/input] [runs per config, default 3]
# needs make first.

INPUT_DIR=${1:-$HOME/workspace/input}
RUNS=${2:-3}
STEPS=50
THETA=0.5
DT=0.005
OUT=results/times.csv
TMP=/tmp/nbody_sweep_out.txt

mkdir -p results
echo "input,bodies,procs,morton,run,seconds" > $OUT

for f in $INPUT_DIR/*.txt; do
    name=`basename $f`
    bodies=`head -1 $f | tr -d '[:space:]'`
    for p in 1 2 4 8; do
        for z in 0 1; do
            if [ $z -eq 1 ]; then flag=-z; else flag=; fi
            for r in `seq $RUNS`; do
                secs=`mpirun -n $p ./nbody -i $f -o $TMP -s $STEPS -t $THETA -d $DT $flag`
                echo "$name,$bodies,$p,$z,$r,$secs" >> $OUT
            done
        done
        echo "$name -n $p"
    done
done

rm -f $TMP
echo "wrote $OUT"
