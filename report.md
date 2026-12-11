# Final Project Report: Store Inventory and Multi-Batch Pricing System

## 0. Basic Information

| Item | Content |
| --- | --- |
| Name | 呂安桀 |
| Student ID | 115550101 |
| GitHub repo URL | https://github.com/a875555acs15-blip/final-project |
| Development environment | gcc.exe (MinGW-W64 i686-ucrt-posix-dwarf, built by Brecht Sanders, r3) 14.2.0 |
| Did you use AI? | Yes |

## 1. Program Structure


| File | Job | Main functions / contents |
| --- | --- | --- |
| `main.c` | 接收指令、判斷指令要交給誰處理 | process_command(Store *store,char*line) main() |
| `store.c` | 負責商店內部的資料操作與指令邏輯 | 7種指令PRICE、PROMO、CART、ADD、CHECKOUT、QUERY、REPORT|
| `file.c` | 負責檔案的讀取與寫入 | 3種指令IMPORT、SAVE、LOAD|
| `store.h` | 定義資料結構及函式宣告 | Batch、Product、Cart、CartItem、Promo、Store 等 |

收到一個指令時 main先用fgets讀取整行輸入
把讀到的字串輸入process_command(Store *store,char*line)
然後用sscanf確認指令的類型
依據得到的結果執行對應的函式
接著重複直到QUIT

## 2. Data Structures


```c

/* 進貨批次 */
typedef struct Batch {
    int id;
    int qty;
    int unit_cost;

    struct Batch *next;
} Batch;


/*  商品 */
typedef struct Product {
    char id[16];
    char name[32];
    int price;
    int has_price;//判斷商品是否已經設定售價
    struct Product *next;

    /*head 貨品的開端 ; tail 貨物的尾端 加新貨就可以直接加在最尾端*/
    Batch *batch_head;//指向最早進貨的 batch
    Batch *batch_tail;//指向最新進貨的 batch

} Product;


/* 購物車商品 */
typedef struct CartItem {
    char pid[16];
    int qty;

    struct CartItem *next;
} CartItem;

/* 購物車 */
typedef struct Cart {
    char id[16];

    CartItem *items;

    struct Cart *next;
} Cart;


/* 促銷設定 */
typedef struct Promo {
    int active;

    char A[16];
    int N;

    char B[16];
    int P;
} Promo;


/* 整間商店 */
typedef struct Store {
    Product *products;
    Cart *carts;

    Promo promo;

    int next_batch_id;//下一個要分配的 batch ID

    int revenue;//商品銷售收入
    int cogs;//銷售商品的成本
    int gift_cost;//gift的成本

    int product_count;
    int cart_count;
} Store;
```
![Product-Batch-Cart relationship diagram](structure.webp)

由於batch取貨邏輯就是從最早的取到最晚的
所以進貨時就把最新的batch放在對應product結尾
然後紀錄batch的頭尾 取貨就先從頭取
因此同一個 product 底下的 batch 會依照 FIFO的順序處理

因為拿貨實是從最前面的batch拿
所以當最前面的 batch 數量歸零時 先保存原本的 batch_head 再將 batch_head 更新為下一個 batch
最後 free 原本的 batch
如果刪除的是最後一個 batch
 batch_head & batch_tail 都設為 NULL。


當執行QUIT時使用free_store() free掉 dynamically allocated memory.
由於product還有link batch 所以刪掉product時要先依據product的順序刪掉各個product的batch
cart裡面有cartitem 所以刪掉cart時要先依據cart的順序 依序刪掉cart裡面的cartitem
最後free product 和 cart 本身
## 3. Key Logic



### 3.1 IMPORT

用 char buffer[130]; 一行一行的存import的東西
用 strstr(buffer, "###") 找到ID, name, quantity and unit cost的位置 然後分別存下id name qty unit cost
存商品名子就是存入char name[32];然後用strncpy 將name的範圍存進去
輸入的東西就是batch
每次建立新的 batch 時 使用 next_batch_id 分配新的 ID 之後將計數器往上增加
如果商品本來不存在 創新的商品 把name存進去
如果商品存在 就是加一個batch到商品的 linked list 尾端 然後更新batch_tail

### 3.2 CHECKOUT



先確認購物車內所有商品是否有售價以及庫存是否足夠
全部檢查通過後才開始change stock和totals
如果沒通過就不會改 stock 和totals

然後從product的batch_head開始拿貨
由於我batch的安排 batch已經是自動排好的

checkout執行時依照實際售價計算revenue
依據FIFO 取出的 batch unit_cost 計算 cogs
gift對應 batch 的 unit_cost 累加至 gift_cost

gift的部分 就是先算total 看要送多少gift
然後依次找有price&stock 的 product
找 product (price - oldest batch unit cost)最小值 =smallest
如果值是一樣的選比較小的pid
然後gift對應的pid的stock數量-1
gift選擇不是一次選出所有gift 而是每送出一件就重新搜尋一次
每送出一件 gift 後 就重新搜尋符合條件的商品
如果某個 batch 的數量歸零 移除該 batch 並繼續從下一個 batch 取貨
如果完全沒有stock 輸出GIFT_SHORT

### 3.3 SAVE and LOAD



我save 時 先按照 Product ID 排序 再依照每個 Product 的 batch linked list 順序寫入資料
因此可以保留每個商品底下 batch 的 FIFO 順序及原本的 batch ID
load 時 依照檔案中的順序重新建立 linked lists並保留原本的 batch ID。

由於load是直接覆蓋原有的資料 
所以成功開啟後 clear_store() 清除原本的商店資料 再依照檔案中的資料重建 linked lists

程式使用 fgets() 讀取完整的一行商品名稱 不是使用 %s 因此可以保留名稱中的空格


### 3.4 Error Handling


我的程式主要在各個指令的處理函式中檢查錯誤 在處理函式中就會產生檢測到錯誤的訊息

ERR NO_CART 因為 handle_add() 先檢查購物車 再檢查商品

只有先成功開啟檔案後 才會清除原本的資料並開始 load
所以如果load失敗不會改變data

## 4. Testing


```text

PASS P01
PASS P02
PASS P03
PASS P04
PASS P05
PASS P06
PASS P07
PASS P08
PASS P09
PASS P10

Result: 10 of 10 tests passed.
```

## 5. Problems and Fixes



### Problem 1: checkout的function少了

- **Problem:** 寫checkout時發現我的function不足以完善輸出
- **Cause:** function寫太少了
- **Fix:** 去額外寫一些function來填補checkout的要求
### Problem 2: inventory建立不起來

- **Problem:** 開始測試時發現我的inventory建立不起來
- **Cause:** 電腦裡的防毒程式把建立的inventory.exe丟進垃圾桶
- **Fix:** 暫時把他關掉
### Problem 3:report()輸出的錯誤

- **Problem:** 用report時輸出的id order 錯了
- **Cause:** strcmp() 沒加上>0 導致只要不等於0就會換位置 
- **Fix:** 補上>0

### Problem 4:找不到gcc

- **Problem:** 測試時發現找不到gcc compiler
- **Cause:** 我沒有設置環境變數 導致系統找不到compiler
- **Fix:** 補上gcc的環境變數

## 6. AI Usage


| Item | Content |
| --- | --- |
| AI tools used | ChatGPT |
| Overall amount |store 的 function 的安排大部分是 AI 安排的 但是9成的function內容是自己手寫的 所有的註解是我手寫的 我只有讓他安排一下我需要寫有哪些功能的function 然後寫完了之後就請他指出哪裡可能會有錯誤 然後嘗試自己修改   |

| # | What you used it for | What you adopted, changed or rejected | How you verified it |
| --- | --- | --- | --- |
| 1 | 安排各個function所需要的subfunction | 參考 AI 提供的 subfunction 架構 再依照實際需求自行修改及新增 function | 寫checkout時發現有少的功能 自己嘗試去create一個AI沒提過的功能 |
| 2 | 協助我設置電腦的環境變數 | 我發現要用cmd找compiler時要確認我環境變數有沒有設置好 | 之後上傳github時 系統說找不到git 我就去找我有沒有設置到正確的git的位置 |
| 3 | 確認我寫的function哪裡有錯誤 | 理解struct初始化方式 採用逐一初始化Promo的欄位 不是將整個Promo 結構當成指標設為 NULL | 在寫初始化商店時我promo那一欄不直接用store->promo=NULL 而是把 promo裡的東西一個一個初始化|
| 4 | 提供思路 | 學習在讀指令時用sscanf抓我要的東西 | 用同樣的邏輯在SAVE LOAD裡分離出我要的東西 |
