#!/bin/bash
S=/tmp/claude-0/-home-user-anyps5/60ad523f-cd0f-5331-b77f-9ff5dd0c4d9d/scratchpad/scout
D=$S/libc-services
N=$1; LIB=$2
W=$D/pr/$LIB/$N; rm -rf $W; mkdir -p $W/h/core/libs/prx $W/b/core/libs/prx
MB=$(cd /home/user/AnyPS5 && git merge-base origin/main refs/prs/$N)
( cd /home/user/AnyPS5 && git archive refs/prs/$N core/libs/prx/$LIB 2>/dev/null | tar -x -C $W/h )
( cd /home/user/AnyPS5 && git archive $MB core/libs/prx/$LIB 2>/dev/null | tar -x -C $W/b )
ln -s $S/main/core/shader $W/h/core/shader; ln -s $S/main/core/shader $W/b/core/shader
python3 -I -B $S/main/tools/progress.py --root $W/h --module $LIB --json 2>/dev/null > $W/h.json
python3 -I -B $S/main/tools/progress.py --root $W/b --module $LIB --json 2>/dev/null > $W/b.json
echo $MB > $W/mb
python3 -I -B $D/claimcmp.py $D/prog_$LIB.json $W $N $LIB
rm -rf $W/h $W/b
