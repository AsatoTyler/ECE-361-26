#!/bin/sh
set -u

PASS=0
FAIL=0

run_case() {
    name="$1"
    scenario="$2"
    flag="$3"
    expected="$4"

    if [ -n "$flag" ]; then
        ./aquarium "$scenario" "$flag" > /tmp/aquarium_out.txt
    else
        ./aquarium "$scenario" > /tmp/aquarium_out.txt
    fi

    if diff -u "$expected" /tmp/aquarium_out.txt > /dev/null; then
        echo "PASS: $name"
        PASS=$((PASS + 1))
    else
        echo "FAIL: $name"
        diff -u "$expected" /tmp/aquarium_out.txt
        FAIL=$((FAIL + 1))
    fi
}

run_case "1a. normal_day_night (trace)"  scenarios/normal_day_night.txt ""         scenarios/normal_day_night.expected
run_case "1b. normal_day_night (report)" scenarios/normal_day_night.txt "--report" scenarios/normal_day_night_report.expected
run_case "2a. feed_and_wc (trace)"       scenarios/feed_and_wc.txt      ""         scenarios/feed_and_wc.expected
run_case "2b. feed_and_wc (report)"      scenarios/feed_and_wc.txt      "--report" scenarios/feed_and_wc_report.expected
run_case "3.  thresholds (trace)"        scenarios/thresholds.txt       ""         scenarios/thresholds.expected
run_case "4a. alarm_and_report (trace)"  scenarios/alarm_and_report.txt ""         scenarios/alarm_and_report.expected
run_case "4b. alarm_and_report (report)" scenarios/alarm_and_report.txt "--report" scenarios/alarm_and_report_report.expected
run_case "5.  unexpected_input (trace)"  scenarios/unexpected_input.txt ""         scenarios/unexpected_input.expected
run_case "6.  report_long (report)"      scenarios/report_long.txt      "--report" scenarios/report_long_report.expected
run_case "7.  midnight (trace)"          scenarios/midnight.txt         ""         scenarios/midnight.expected

rm -f /tmp/aquarium_out.txt
echo "Scenario tests: $PASS passed, $FAIL failed"
[ "$FAIL" -eq 0 ]