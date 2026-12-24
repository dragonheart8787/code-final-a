#!/usr/bin/env bash
# 在指定大小的偽終端機（tmux）中實際執行程式，印出畫面。
# 用法：scripts/pty_check.sh <ecosystem 執行檔路徑>
set -u
BIN=$(realpath "$1")
CONF=$(mktemp)
echo 'set -g status off' > "$CONF"
T() { tmux -L ecosim_check -f "$CONF" "$@"; }

start() { # 寬 高
    T kill-server 2>/dev/null; sleep 0.3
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

# 啟動後立刻暫停，再單步到指定回合（回合數從資訊面板讀，只用於 24 列）。
pause_at() { # 回合
    T send-keys Space; sleep 0.4; keys i
    local turn
    turn=$(T capture-pane -p | awk '/^Turn:/{print $2}')
    keys i
    while [ "$turn" -lt "$1" ]; do T send-keys n; sleep 0.1; turn=$((turn + 1)); done
    sleep 0.5
}
drawn() { T capture-pane -p | head -24 | tr -cd "$1" | wc -c; }
color_codes() { T capture-pane -p -e | grep -o $'\e\\[3[0-7]m' | sort -u | wc -l; }

echo "== 8. 24x80, new symbols at turn 15"
start 80 24; enter_counts "400 100"; pause_at 15
screen "turn 15"
echo "drawn: *=$(drawn '*') C=$(drawn C) !=$(drawn '!') @=$(drawn @)  color codes=$(color_codes)"
keys i; screen "info panel"; keys q

echo "== 9. 24x80, terminal without colors (TERM=vt100)"
T kill-server 2>/dev/null; sleep 0.3
T new-session -d -x 80 -y 24 "TERM=vt100 '$BIN' 1; sleep 30"; sleep 0.5
enter_counts "400 100"; pause_at 15
echo "drawn: *=$(drawn '*') C=$(drawn C) !=$(drawn '!') @=$(drawn @)  color codes=$(color_codes)"
keys q

echo "== 10. add keys (24x80)"
start 80 24; enter_counts "1 0"; T send-keys Space; sleep 0.4
keys i; T capture-pane -p | grep -E '^(Turn|Producers|Consumers)'; keys i
keys p; keys p; keys c
keys i; echo "after p p c:"; T capture-pane -p | grep -E '^(Turn|Producers|Consumers)'; keys q

echo "== 11. full map: add is ignored (24x80)"
start 80 24; enter_counts "960 960"; T send-keys Space; sleep 0.4
keys i; T capture-pane -p | grep -E '^(Turn|Producers|Consumers)'; keys i
echo "map occupied cells=$(( $(drawn '*') + $(drawn C) + $(drawn '!') + $(drawn @) ))"
start 80 24; enter_counts "1920 0"; T send-keys Space; sleep 0.4
keys p; screen "after p on a full map"; keys i; map_summary; keys q

echo "== 12. 26x80, key line and MAP FULL"
start 80 26; enter_counts "1920 0"; T send-keys Space; sleep 0.4
keys c; T capture-pane -p | sed -n '25,26p'; keys q

T kill-server 2>/dev/null; sleep 0.3
rm -f "$CONF"
