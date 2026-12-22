# 小小生態系（Project A，接手組員版本）

> **本分支（`dev/fix-from-teammate`）是獨立於 `dev/classic` 的另一條開發路線，兩者沒有共同歷史。**
>
> - 來源 repo：<https://github.com/anne051925-create/ecosystem-simulation>
> - 原作者：Yun en（依原始 commit 的作者欄位）
> - 接手起點 commit：`04bc9e6b80914591ddcbc1882534af755cfd5b3e`
> - 原始程式 commit：`f93166ae31b9c85e8843b71ef53eb2a669640dcd`

以下是原作者的說明。

## 小小生態系

生產者、消費者與分解者的互動模擬。網頁版包含族群統計、動態折線圖、瀕危提示、基本版與分解者擴充版，以及可切換的持續模擬模式。

## 開啟網頁版

下載本專案後，用瀏覽器開啟 `index.html` 即可，不需要安裝套件。重新整理頁面會重設模擬。

畫面中的實驗控制台可以調整初始數量、切換模擬版本、暫停、單步和調整速度。持續模擬模式會在族群歸零時自動補充，這項功能是額外設計，不是作業的基本規則。

## C 語言終端機版本

`ecosystem.c` 是使用 ncurses 的基本版，與網頁擴充版功能不同。macOS 或已安裝 ncurses 的 Linux 可以執行：

```sh
cc -std=c11 -Wall -Wextra ecosystem.c -lncurses -o ecosystem
./ecosystem
```

輸入例如 `100 20`，分別代表生產者與消費者初始數量。按空白鍵暫停或繼續，暫停時按 `n` 前進一回合，按 `q` 離開。
