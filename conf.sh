#!/bin/bash
B=$1; M=$2
for r in $(git for-each-ref --format='%(refname)' refs/upr); do
  n=${r##*/}
  ob=$(git merge-tree --write-tree --name-only --no-messages $r $M 2>/dev/null | tail -n +2 | grep -c 'libSceNKWebKit/\(Export.cpp\|include/InventoryExports.hpp\|include/LegacyExports.hpp\)')
  t=$(git merge-tree --write-tree $r $B 2>/dev/null | head -1)
  nb=$(git merge-tree --write-tree --name-only --no-messages $r $B 2>/dev/null | tail -n +2 | grep -c 'libSceNKWebKit/\(Export.cpp\|include/InventoryExports.hpp\|include/LegacyExports.hpp\)')
  tm=$(git merge-tree --write-tree $r $M 2>/dev/null | head -1)
  cb=0; cm=0
  for f in core/libs/prx/libSceNKWebKit/Export.cpp core/libs/prx/libSceNKWebKit/include/InventoryExports.hpp core/libs/prx/libSceNKWebKit/include/LegacyExports.hpp; do
    cb=$((cb + $(git show $t:$f 2>/dev/null | grep -c '^<<<<<<<'))); cm=$((cm + $(git show $tm:$f 2>/dev/null | grep -c '^<<<<<<<')))
  done
  echo "$n $cm $cb"
done
