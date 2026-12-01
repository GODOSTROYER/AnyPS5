#!/bin/bash
n=$1
cd /home/user/AnyPS5
mb=$(git merge-base origin/main refs/prs/$n 2>/dev/null)
h=$(git rev-parse -q --verify refs/prs/$n:core/libs/prx/libSceNKWebKit 2>/dev/null)
b=$(git rev-parse -q --verify $mb:core/libs/prx/libSceNKWebKit 2>/dev/null)
echo "$n $mb $h $b"
