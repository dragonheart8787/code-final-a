#!/usr/bin/env bash
# 在指定大小的偽終端機（tmux）中實際執行程式，印出畫面。
# 用法：scripts/pty_check.sh <ecosystem 執行檔路徑>
set -u
BIN=$(realpath "$1")
CONF=$(mktemp)
echo 'set -g status off' > "$CONF"
T() { tmux -L ecosim_check -f "$CONF" "$@"; }

start() { # 寬 高
    T kill-server 2>/dev/null
    T new-session -d -x "$1" -y "$2" "'$BIN' 1; echo EXIT=\$?; sleep 30"
    sleep 0.5
    echo "----- terminal $(T display -p '#{pane_height} rows x #{pane_width} cols')"
}
keys() { T send-keys "$@"; sleep 0.6; }
enter_counts() { T send-keys -l "$1"; T send-keys Enter; sleep 0.3; }
screen() { echo "[$1]"; T capture-pane -p | awk '{printf "%2d|%s|\n", NR, $0}'; }
# 不印整張畫面，只印地圖的檢查結果
map_summary() {
    T capture-pane -p | awk 'NR<=24 { rows++; n=gsub(/\*/,"*"); total+=n; if (n==80) full++; if (NR==24) corner=substr($0,80,1) }
        END { printf "map rows=%d full rows=%d producers drawn=%d cell(23,79)=\"%s\"\n", rows, full, total, corner }'
}

echo "== 1. 26x80, status lines"
start 80 26; enter_counts "400 100"; sleep 1; keys Space
screen "paused"; keys n; echo "after n:"; T capture-pane -p | grep '^Turn'
keys i; echo "after i (ignored at 26 rows):"; T capture-pane -p | grep '^Turn'; keys q
T capture-pane -p | grep EXIT

echo "== 2. 24x80, full map of producers (bottom-right cell)"
start 80 24; enter_counts "1920 0"; sleep 1; map_summary
keys i; screen "after i"; keys i; echo "after i again:"; map_summary; keys q

echo "== 3. 26x80, full map of producers"
start 80 26; enter_counts "1920 0"; sleep 1; map_summary; T capture-pane -p | sed -n '25,26p'; keys q

echo "== 4. 24x80, ordinary run"
start 80 24; enter_counts "400 100"; sleep 1; keys Space; screen "paused map"; keys q

echo "== 5. extinction, restart, quit (24x80)"
start 80 24; enter_counts "0 5"; sleep 2; screen "result"
keys r; echo "after r, map consumers=$(T capture-pane -p | tr -cd C | wc -c)"; sleep 2; screen "result again"
keys q; T capture-pane -p | grep EXIT

echo "== 6. too small"
start 80 23; enter_counts "1 1"; sleep 0.5; screen "80x23"; keys q
start 79 24; enter_counts "1 1"; sleep 0.5; screen "79x24"; keys q

echo "== 7. bad input, then EOF"
start 80 24; enter_counts "4294967301 10"; enter_counts "abc"; keys C-d; screen "input"

T kill-server 2>/dev/null
rm -f "$CONF"
