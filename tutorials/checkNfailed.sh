#!/bin/bash
# Summary of the jobs that failed in runAllN / runN.sh
#
# Usage (from the tutorials directory, or giving it):
#   bash checkNfailed [TUTORIALS_DIR]
#
# For each exercise with Nout.EXERCISE.SEED files it prints the number of seeds run and failed.
# The failed seeds are read from Nfailed.EXERCISE (written by runN.sh). If that file does not exist
# (exercise run with an old runN.sh) the Nout files are scanned directly (exit code is not available there:
# only fatal G4Exceptions are detected) and the exercise is marked "old".
# Exit status: 0 if no job failed, 1 otherwise.

TUTODIR=${1:-$(cd "$(dirname "$0")" && pwd)}
for nf in "$TUTODIR"/*/*/Nout.*; do
    [ -e "$nf" ] || continue
    echo "$(dirname "$nf")"
done | sort -u | while read exdir; do
    for ex in $(ls "$exdir" | sed -n 's/^Nout\.\(.*\)\.[0-9][0-9]*$/\1/p' | sort -u); do
	nseeds=$(ls "$exdir"/Nout.$ex.[0-9]* 2>/dev/null | wc -l)
	rel=${exdir#$TUTODIR/}
	if [ -f "$exdir/Nfailed.$ex" ]; then
	    nbad=$(wc -l < "$exdir/Nfailed.$ex")
	    tag=""
	    msgs=$(cat "$exdir/Nfailed.$ex")
	else
	    msgs=""
	    nbad=0
	    for f in "$exdir"/Nout.$ex.[0-9]*; do
		if grep -q "\*\*\* Fatal Exception \*\*\*" "$f"; then
		    nbad=$((nbad+1))
		    msgs="$msgs"$'\n'"seed ${f##*.}: fatal G4Exception"
		fi
	    done
	    tag="  (old run: no Nfailed file)"
	fi
	if [ "$nbad" -gt 0 ]; then st="FAILED"; else st="ok"; fi
	printf "%-6s %-50s %2d/%-2d failed%s\n" "$st" "$rel/$ex" "$nbad" "$nseeds" "$tag"
	[ "$nbad" -gt 0 ] && echo "$msgs" | sed '/^$/d; s/^/         /' | cut -c1-200
    done
done | tee /tmp/checkNfailed.$$

if grep -q "^FAILED" /tmp/checkNfailed.$$; then rc=1; else rc=0; fi
n=$(grep -c "^\(ok\|FAILED\)" /tmp/checkNfailed.$$)
nf=$(grep -c "^FAILED" /tmp/checkNfailed.$$)
no=$(grep -c "old run" /tmp/checkNfailed.$$)
[ "$n" -gt 0 ] && echo "TOTAL: $n exercises, $nf with failed jobs, $no checked only for fatal G4Exceptions (old run)"
[ -s /tmp/checkNfailed.$$ ] || echo "No Nout.* files found in $TUTODIR"
rm -f /tmp/checkNfailed.$$
exit $rc
