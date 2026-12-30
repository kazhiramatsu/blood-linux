#!/bin/bash
# programs.sh TEST BUSYBOX: whole programs by translated code while pages move and the stack lies in many places, against one instruction at a time.
# That takes a processor that knows the guest's instructions. It writes the results to RECORD if that is set; another one reads them from REPLAY.
T=$1; B=$2; bad=0; n=0; record=$RECORD; replay=$REPLAY; unset RECORD REPLAY; [ -z "$record" ] || : > "$record"
jobs=$(($(getconf _NPROCESSORS_ONLN) * 3 / 4)); [ $jobs -ge 4 ] || jobs=4
S1='sh|-c|i=0; while [ $i -lt 9 ]; do i=$((i+1)); x="$x$i"; done; echo $x; f() { echo "$1$2"; }; f a b; case abc in a*) echo star;; esac; printf "%s-%d\n" x 42; set -- a b c; echo $# ${x#1} ${x%9}'
S2='awk|BEGIN{for(i=0;i<30;i++){s+=sin(i)*i; a[i%7]=s "x"}; for (k in a) print k, a[k]; print length(a), sprintf("%5.2f/%-5s/", 3.14159, "ab"), substr("hello",2,3), toupper("abc")}'
# The same guard number in two processes must never authorize stale code.
ONLY=g KEEP=guard.kept "$T" && ONLY=g TAKE=guard.kept "$T" || exit 1
# A complete header followed by a short file must fall back to translation.
for bytes in 1024 32768; do
  head -c "$bytes" guard.kept > short.kept || exit 1
  ONLY=g TAKE=short.kept "$T" || { echo "saved code: short file ($bytes bytes) failed"; exit 1; }
done
rm -f guard.kept short.kept
seq 300 > in.txt
limit() { perl -e 'alarm shift; exec @ARGV' "$@"; } # macOS has no `timeout`.
# A short budget must still reach the exit at the back of a long translation.
ONLY=b limit 8 "$T" || { echo "budget: long translation failed"; exit 1; }
for P in "$S1" "$S2" 'sort|-r' 'sha256sum' 'cksum'; do
  if [ -n "$replay" ]; then want=$(sed -n "$((n/258+1))p" "$replay"); else want=$(REF=1 ONLY=p RUN="$B|$P" $T < in.txt 2>/dev/null | cksum); fi
  [ -z "$record" ] || echo "$want" >> "$record"
  [ "$want" = "4294967295 0" ] && { echo "no output from the emulation of ${P:0:9}"; exit 1; }
  one() { o=$(FLUSH=$3 ONLY=p SLICE=$((97+$1%5*40)) SHIFT=$1 NEAR=$(($1%7)) HIGH=$(($1*7919%60000000)) RUN="$B|$2" limit 9 $T < in.txt 2>/dev/null | cksum); [ "$o" = "$want" ] || echo "differs: $1 ${2:0:9}: $o not $want"; }
  export -f one limit; export T B want
  r=$(seq 0 255 | xargs -P $jobs -I{} bash -c 'one "$1" "$2" 1' _ {} "$P")
  # And with the translated code that another run of the same program has left in a file, which then needs none of its own.
  for how in KEEP TAKE; do
    o=$(LINUX_COUNTS=1 env $how=code.kept ONLY=p RUN="$B|$P" $T < in.txt 2>kept.txt | cksum); translated=$(sed -n 's/^cpu: .*translated \([0-9]*\),.*/\1/p' kept.txt)
    [ "$o" = "$want" ] || r="$r
differs with $how: ${P:0:9}: $o not $want"
    if [ $how = KEEP ]; then all=$translated; elif [ $((translated * 4)) -gt "$all" ]; then r="$r
code from a file is not used: ${P:0:9} translated $translated blocks, $all without it"; fi
  done
  [ -z "$r" ] || { echo "$r" | head -3; bad=$((bad+$(echo "$r" | wc -l))); }; n=$((n+258))
done
echo "programs: $n runs with moving pages, $bad differ from the emulation"
[ $bad = 0 ]
