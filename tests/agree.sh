#!/bin/sh
# Runs every lesson twice, once compiled by the real C++ compiler and once
# inside our own machine, and checks that they print the same thing.
bad=0
for f in lessons/*.cpp; do
  c++ -std=c++17 -w "$f" -o build/native && want=$(./build/native)
  got=$(./build/run "$f" 2>&1)
  if [ "$want" = "$got" ]; then printf '.'; else bad=1; printf '\n%s\n  g++:   %s\n  ours:  %s\n' "$f" "$want" "$got"; fi
done
[ $bad = 0 ] && echo " every lesson agrees with the real compiler"
exit $bad
