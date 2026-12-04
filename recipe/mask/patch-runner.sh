# patch-runner.sh FILE AT NEW RECIPE: puts the Mask's question (ask-mask.h) into a script runner's source:
# the header right after its first #include "...", and the line NEW just before the line holding AT (where
# the runner starts reading the script it was given). \t in AT and NEW means a tab.
# Stops the cook if AT isn't found exactly once, so a newer runner can't quietly lose the check.
f=$1; at=$2; add=$3; r=$4
n=$(awk -v at="$at" 'index($0, at) { n++ } END { print n + 0 }' "$f")
[ "$n" = 1 ] || { echo "The Mask's check: the line '$at' is in $f $n times (needs 1)"; exit 1; }
awk -v at="$at" -v add="$add" -v h="#include \"$r/mask/ask-mask.h\"" '
    !inc && /^#include "/ { print; print h; inc = 1; next }
    index($0, at) { print add }
    { print }' "$f" > "$f.new" && mv "$f.new" "$f"
echo "The Mask's check is in $f"
