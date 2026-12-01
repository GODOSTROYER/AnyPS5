#!/bin/bash
S=/tmp/claude-0/-home-user-anyps5/60ad523f-cd0f-5331-b77f-9ff5dd0c4d9d/scratchpad/scout
D=$S/nkwebkit; LIB=libSceNKWebKit
N=$1; HEAD=$2; MB=$3
mk() { # dir treeish
  local W=$1 T=$2
  if [ -f $W/p.json ]; then return; fi
  rm -rf $W.tmp.$$; mkdir -p $W.tmp.$$/t/core/libs/prx/$LIB
  ( cd /home/user/AnyPS5 && git archive $T 2>/dev/null | tar -x -C $W.tmp.$$/t/core/libs/prx/$LIB )
  ln -s $S/main/core/shader $W.tmp.$$/t/core/shader
  python3 -I $S/main/tools/progress.py --root $W.tmp.$$/t --module $LIB --json 2>/dev/null > $W.tmp.$$/p.json
  rm -rf $W; mv $W.tmp.$$ $W 2>/dev/null || true
}
BT=$(cd /home/user/AnyPS5 && git rev-parse -q --verify $MB:core/libs/prx/$LIB)
HT=$(cd /home/user/AnyPS5 && git rev-parse -q --verify $HEAD:core/libs/prx/$LIB)
mk $D/tcache/$BT $BT
mk $D/pr/$N $HT
python3 -I $D/claimcmp.py $S/prog_$LIB.json $D/pr/$N $D/tcache/$BT $N $MB
