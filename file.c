/*
負責讀取及寫入檔案
*/



//引入 source
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "store.h"
//qsort用的
static int compare_product(const void *a, const void *b) {
    //陣列元素本身是 Product * 所以需要用 Product ** 取出指標
    Product *pa = *(Product **)a;
    Product *pb = *(Product **)b;

    return strcmp(pa->id, pb->id);
}

//import
/*
有很多txt檔案 要把txt裡面的貨加進來
輸入的東西就是batch
如果本來不存在 創新的商品
如果存在 就是加一個batch到商品
貨品格式:
P001###Coffee Beans@@@2&&&100
P001###Coffee Beans@@@4&&&120
P002###Mug@@@4&&&150
<pid>###<p_name>@@@<qty>&&&<unit_cost>
*/
void handle_import(Store *store, char *line) {
    char command[20];
    char filename[100];
    if (sscanf(line, "%19s %99s", command, filename) != 2) {
        printf("ERR WRONG_INPUT\n");
        return;
    }
    FILE *fp = fopen(filename,"r");

    if (fp == NULL) {
        printf("ERR FILE_OPEN\n");
        return;
    }
    char buffer[130];
    int count = 0;
    while (fgets(buffer, sizeof(buffer), fp) != NULL) {
        char pid[16];
        char name[32];
        int qty,unit_cost;
        char *p1 = strstr(buffer, "###");
        char *p2 = strstr(buffer, "@@@");
        char *p3 = strstr(buffer, "&&&");
        strncpy(pid,buffer,p1-buffer);
        pid[p1 - buffer] = '\0';
        strncpy(name,p1+3,p2-p1-3);
        name[p2 - (p1 + 3)] = '\0';
        qty=atoi(p2+3);
        unit_cost=atoi(p3+3);
        Product *p = find_product(store, pid);

        if (p == NULL) {
            p=create_product();
            if (p == NULL) {
                fclose(fp);
                return;
            }
            strcpy(p->id, pid);
            strcpy(p->name, name);
            insert_product(store,p);
        }

        // 不論 product 原本是否存在 都要新增 batch
        add_batch(p, store->next_batch_id, qty, unit_cost);
        store->next_batch_id++;
        count++;

    }

    fclose(fp);
    printf("OK IMPORT %d\n", count);
}

//save存檔
/*
把這個store的東西存到filename裡
格式:
NEXT_BATCH <next batch>
PRODUCTS <product count>
<pid> <product_price>
<product name>
PROMO <0 or 1 yes or no>
<promo.a><n><b><p>
TOTALS <revenue> <cogs> <gift_cost>
BATCHES <batch_count>
<pid> <bid> <qty> <unit_cost>
*/
void handle_save(Store *store, char *line) {
    char command[20];
    char filename[100];

    if (sscanf(line, "%19s %99s", command, filename) != 2) {
        printf("ERR WRONG_INPUT\n");
        return;
    }

    FILE *fp = fopen(filename, "w");

    if (fp == NULL) {
        printf("ERR FILE_OPEN\n");
        return;
    }

    //暫存 Product 指標，供排序使用
    Product *products[100];
    int n = 0;

    for (Product *p = store->products; p != NULL; p = p->next) {
        products[n++] = p;
    }

    qsort(products, n, sizeof(Product *), compare_product);
    //next batch
    fprintf(fp, "NEXT_BATCH %d\n", store->next_batch_id);
    //products
    fprintf(fp, "PRODUCTS %d\n", n);

    for (int i = 0; i < n; i++) {
        Product *p = products[i];
        if(p->has_price){
           fprintf(fp, "%s %d\n", p->id,p->price);
        }
        else{
            fprintf(fp, "%s -1\n", p->id);
        }

        fprintf(fp, "%s\n", p->name);
    }

   //promo
    fprintf(fp, "PROMO %d\n", store->promo.active);

    if (store->promo.active) {
        fprintf(fp, "%s %d %s %d\n",store->promo.A,store->promo.N,store->promo.B,store->promo.P);
    }

   //total
    fprintf(fp, "TOTALS %d %d %d\n",store->revenue,store->cogs,store->gift_cost);

   //batch
    int batch_count = count_batches(store);

    fprintf(fp, "BATCHES %d\n", batch_count);

    for (int i = 0; i < n; i++) {
        Product *p = products[i];

        for (Batch *b = p->batch_head; b != NULL; b = b->next) {
            if (b->qty > 0) {
                fprintf(fp, "%s %d %d %d\n",p->id,b->id,b->qty,b->unit_cost);
            }
        }
    }

    fclose(fp);

    printf("OK SAVE\n");
};

//load讀檔
/*
把這個filename的東西複製到到store裡
先把store的東西全部刪乾淨再複製資料
格式:
NEXT_BATCH <next batch>
PRODUCTS <product count>
<pid> <product_price>
<product name>
PROMO <0 or 1 yes or no>
<promo.a><n><b><p>
TOTALS <revenue> <cogs> <gift_cost>
BATCHES <batch_count>
<pid> <bid> <qty> <unit_cost>
*/
void handle_load(Store *store, char *line) {
    char command[20];
    char filename[100];

    if (sscanf(line, "%19s %99s", command, filename) != 2) {
        printf("ERR WRONG_INPUT\n");
        return;
    }

    FILE *fp = fopen(filename, "r");

    if (fp == NULL) {
        printf("ERR FILE_OPEN\n");
        return;
    }

    // LOAD 後 清除原本資料
    clear_store(store);
    //buffer 一次讀一行
    char buffer[130];

    int next_batch_id;
    int product_count;
    int promo_active;
    int batch_count;

    // next batch
    fgets(buffer, sizeof(buffer), fp);
    sscanf(buffer, "NEXT_BATCH %d", &next_batch_id);
    store->next_batch_id = next_batch_id;

    // products
    fgets(buffer, sizeof(buffer), fp);
    sscanf(buffer, "PRODUCTS %d", &product_count);

    for (int i = 0; i < product_count; i++) {
        char pid[16];
        char name[130];
        int price;

        // 讀取 pid 和 price
        fgets(buffer, sizeof(buffer), fp);
        sscanf(buffer, "%15s %d", pid, &price);

        // 讀取完整商品名稱
        fgets(name, sizeof(name), fp);
        name[strcspn(name, "\r\n")] = '\0';
        // \r\n 應對可能有不同版本的換行符號

        Product *p = create_product();

        strcpy(p->id, pid);
        strcpy(p->name, name);

        if (price == -1) {
            p->has_price = 0;
            p->price = 0;
        }
        else {
            p->has_price = 1;
            p->price = price;
        }

        insert_product(store, p);
    }

    // promo
    fgets(buffer, sizeof(buffer), fp);
    sscanf(buffer, "PROMO %d", &promo_active);

    store->promo.active = promo_active;

    if (promo_active) {
        fgets(buffer, sizeof(buffer), fp);

        sscanf(buffer, "%15s %d %15s %d",store->promo.A,&store->promo.N,store->promo.B,&store->promo.P);
    }

    // totals
    fgets(buffer, sizeof(buffer), fp);

    sscanf(buffer, "TOTALS %d %d %d",&store->revenue,&store->cogs,&store->gift_cost);

    // batch
    fgets(buffer, sizeof(buffer), fp);
    sscanf(buffer, "BATCHES %d", &batch_count);

    for (int i = 0; i < batch_count; i++) {
        char pid[16];
        int id, qty, unit_cost;

        fgets(buffer, sizeof(buffer), fp);

        sscanf(buffer, "%15s %d %d %d", pid, &id, &qty, &unit_cost);

        Product *p = find_product(store, pid);

        add_batch(p, id, qty, unit_cost);
    }

    fclose(fp);

    printf("OK LOAD\n");
}












