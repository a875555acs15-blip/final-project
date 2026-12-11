/*
負責商店內部的資料操作與指令邏輯
*/

//引入 source
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "store.h"


/*
store 的 function 的安排是 AI 安排的
但是9成的function內容是自己手寫的
所有的註解是我手寫的
*/





//商品大類 PRODUCT


//建立商品
Product *create_product(void){
    Product *p = NULL;
    p = malloc(sizeof(Product));

    if (!p) {
        return NULL;
    }
    p->price=0;
    p->has_price=0;
    p->batch_head=NULL;
    p->batch_tail=NULL;
    p->next=NULL;
    p->id[0] = '\0';
    p->name[0] = '\0';
    return p;
};

//加入商品
/*
加入商品的方式是將商品插在list的頭部
*/
void insert_product(Store *store, Product *p){
    if(store->products==NULL){
        store->products=p;
        store->product_count=1;
    }
    else{
        store->product_count++;
        p->next=store->products;
        store->products=p;
    }
};

//尋找商品
Product *find_product(Store *store, const char *id){
    if (store == NULL || id == NULL) {
        return NULL;
    }
    Product*head=store->products;
    while(head != NULL){
        if(strcmp(head->id,id)==0){
            return head;
        }
        head=head->next;
    }
    return NULL;

};









//購物籃&裡面的物品大類 CART & CART_ITEM

//建立cart
Cart *create_cart(void){
    Cart *c=malloc(sizeof(Cart));
    if (!c) {
        return NULL;
    }
    c->id[0] = '\0';
    c->items=NULL;
    c->next=NULL;
    return c;
};


//插入cart進store
/*
插入方式是將新的cart放在store的頭部
*/
void insert_cart(Store *store, Cart *c){
    if(store->carts==NULL){
        store->carts=c;
        store->cart_count=1;
    }
    else{
        store->cart_count++;
        c->next=store->carts;
        store->carts=c;
    }
};

//把 cart item 加到cart裡
/*
加入item的方式是將item插在cart item的頭部
and next = 原本的item
*/
void add_cart_item(Cart *c,const char *id,int qty){
    if (c == NULL || id == NULL) {
        return;
    }
    CartItem *item = c->items;
    //check if the item is already exist
    while(item!=NULL){
        CartItem* next=item->next;
        if(strcmp(item->pid, id)==0) {
            item->qty+=qty;
            return;
        }
        item=next;
    }
    item=malloc(sizeof(CartItem));
    if (item == NULL){
        return;
    }
    strcpy(item->pid, id);
    item->qty=qty;
    item->next=c->items;
    c->items=item;
};


//尋找購物車
Cart *find_cart(Store *store, const char *id){
    if (store == NULL || id == NULL){
        return NULL;
    }
    Cart *c=store->carts;
    while(c != NULL){
        if(strcmp(c->id,id)==0){
            return c;
        }
        c=c->next;
    }
    return NULL;
};
//尋找 cart item inside a cart
/*
計算promote時 找有沒有打折的商品
*/
CartItem *find_cart_item(Cart *c, const char *pid){
    if (c == NULL || pid == NULL){
        return NULL;
    }

    CartItem *item=c->items;
    while(item != NULL) {
        if(strcmp(item->pid,pid)==0){
            return item;
        }
        item=item->next;
    }
    return NULL;
};
//計算一個cart裡面有多少種item
/*
在結帳時要計算有多少個item要計算
*/
int get_cart_item_count(Cart *c){
    int count=0;
    CartItem *item=c->items;
    while(item!=NULL){
        count++;
        item=item->next;
    }
    return count;
};

//將cart 的全部item 全部刪除
/*
結帳時刪除購物車要用的
*/
void remove_cart_item(Cart*c){
    if (c == NULL){
        return;
    }
    CartItem *item=c->items;
    while(item!=NULL){
        CartItem*prev=item;
        item=item->next;
        free(prev);
    }
    c->items = NULL;
};

//刪除某個購物車
/*
when use it?
when a cart is 結帳 and this cart need gone
*/
void remove_cart(Store *store, Cart *c){
    if (store == NULL || c == NULL){
        return;
    }
    Cart *prev=store->carts;
    if(prev == NULL){
        return;
    }
    if(prev==c){
        store->carts=c->next;
        remove_cart_item(c);
        free(c);
        store->cart_count--;
    }
    else{
        while(prev->next!=c &&prev->next != NULL){
            prev=prev->next;
        }
        if(prev->next == NULL){
            return;
        }
        prev->next=c->next;
        remove_cart_item(c);
        free(c);
        store->cart_count--;
    }

};

//把cart裡的item依據ascii排序
/*
在checkout時
cart裡的item要依據ascii排序
*/
void sort_cart_items(Cart *car) {
    if (car == NULL || car->items == NULL) {
        return;
    }

    int swapped;

    do {
        swapped = 0;
        CartItem *p = car->items;

        while (p->next != NULL) {
            if (strcmp(p->pid, p->next->pid) > 0) {

                // 交換 pid
                char temp_pid[16];
                strcpy(temp_pid, p->pid);
                strcpy(p->pid, p->next->pid);
                strcpy(p->next->pid, temp_pid);

                // 交換 qty
                int temp_qty = p->qty;
                p->qty = p->next->qty;
                p->next->qty = temp_qty;

                swapped = 1;
            }

            p = p->next;
        }

    } while (swapped);
}









//商品的batch大類


//新增 Batch
void add_batch(Product *p, int id, int qty, int unit_cost){
    Batch *last = p->batch_tail;
    if(last==NULL){
        last=malloc(sizeof(Batch));
        if(last == NULL) {
            return;
        }
        p->batch_head=last;
    }
    else{
        last->next=malloc(sizeof(Batch));
        if(last->next == NULL) {
            return;
        }
        last=last->next;
    }
    last->next=NULL;
    last->id=id;
    last->qty=qty;
    last->unit_cost=unit_cost;
    p->batch_tail=last;
};

//刪除第一批進的貨的數據
/*
when use it?
when first batch qty is 0 so delete it
*/
void remove_first_batch(Product *p){
    //防止 product 是空的或 batch 是空的
    if(p==NULL||p->batch_head==NULL){
        return;
    }
    Batch *first=p->batch_head;
    p->batch_head=first->next;
    if(first==p->batch_tail){
        p->batch_tail=NULL;
    }
    free(first);
};

//拿走商品的數量 and calculate total value
///會返回總價值
/*
checkout時計算拿走商品的價值
*/
int take_stock(Product *p, int qty){
    int total=0;
    int unit=0;
    while(qty > p->batch_head->qty){
        unit=p->batch_head->unit_cost;
        total+=unit*p->batch_head->qty;
        qty-=p->batch_head->qty;
        remove_first_batch(p);
    }
    unit=p->batch_head->unit_cost;
    total+=unit*qty;
    p->batch_head->qty-=qty;
    if(p->batch_head->qty==0){
        remove_first_batch(p);
    }
    return total;
};

//目前所有 Batch 的庫存總和
/*
checkout時 用來確認數量夠不夠
還有 Query Report  時 要print stock=<stock>
*/
int get_stock(Product *p){
    if(p->batch_head==NULL){
        return 0;
    }
    int total=0;
    Batch *target=p->batch_head;

    while(target!=p->batch_tail){
        total+=target->qty;
        target=target->next;
    }
    total+=target->qty;
    return total;

}
//計算product的total stock value
/*
在計算report時 <pid> stock=<stock> value=<value>
*/

int get_stock_value(Product*p){
    if(p->batch_head==NULL){
        return 0;
    }
    int total=0;
    Batch *target=p->batch_head;

    while(target!=p->batch_tail){
        total+=target->qty*target->unit_cost;
        target=target->next;
    }
    total+=target->qty*target->unit_cost;
    return total;


}

//計算有多少batch
/*
執行save時要輸出 BATCHES <batch_count>
*/
int count_batches(Store *store) {
    int count = 0;

    for (Product *p = store->products; p != NULL; p = p->next) {
        for (Batch *b = p->batch_head; b != NULL; b = b->next) {
            count++;
        }
    }

    return count;
}


//刪除大類

//釋放product的記憶體
/*
when use?
整個 store 要清除商品資料時使用 程式結束或 load 替換原本資料時
*/
void free_product(Product *p){
    if (p == NULL){
        return;
    }
    Batch*b=p->batch_head;
    Batch*next;
    while(b!=NULL){
        next=b->next;
        free(b);
        b=next;
    }
    free(p);
};
//釋放cart的記憶體
/*
when use it?
when clear shop and need clear ALL cart
*/
void free_cart(Cart *c){
    if (c == NULL){
        return;
    }
    CartItem *item = c->items;
    CartItem *next;

    while (item != NULL){
        next = item->next;
        free(item);
        item = next;
    }

    free(c);
}
//初始化商店
/*
開新檔 商店的一切都是空的
在後面clear_store時用的模板
*/
void init_store(Store *store){
    if (store == NULL) {
       return;
    }
    store->carts=NULL;
    store->cart_count=0;
    store->cogs=0;
    store->gift_cost=0;
    store->next_batch_id=1;
    store->products=NULL;
    store->product_count=0;
    store->promo.active = 0;
    store->promo.A[0] = '\0';
    store->promo.B[0] = '\0';
    store->promo.N = 0;
    store->promo.P = 0;
    store->revenue=0;


};


//輕空商店
/*
when use?
when LOAD new store stats and don't need old stats
人話: 讀檔 (注意未保存進度將丟失)

*/
void clear_store(Store *store){
    if (store == NULL){
        return;
    }

    while(store->products!=NULL){
        Product *next=store->products->next;
        free_product(store->products);
        store->products=next;
    }
    while(store->carts!=NULL){
        Cart *next=store->carts->next;
        free_cart(store->carts);
        store->carts=next;
    }
    init_store(store);

};
//刪掉商店
/*
when use?
QUIT program normally end
*/
void free_store(Store *store){
    if (store == NULL){
        return;
    }

    while(store->products!=NULL){
        Product *next=store->products->next;
        free_product(store->products);
        store->products=next;
    }
    while(store->carts!=NULL){
        Cart *next=store->carts->next;
        free_cart(store->carts);
        store->carts=next;
    }

};


/*
11種指令
- PRICE
- PROMO
- CART
- ADD
- CHECKOUT
- QUERY
- REPORT
- IMPORT
- SAVE
- LOAD
- QUIT
*/

//指令大類
//指令市區
/*
指令使用時用sscanf讀指令後的東西 (如果輸入的內容錯就 printf("ERR WRONG_INPUT\n"); )
*/



//設定某個商品的價格
/*
注意價格上下限 且把有價格的tag打上去
*/
void handle_price(Store *store,char*line){
    char command[20];
    char id[16];
    int price;
    if(sscanf(line, "%19s %15s %d", command, id, &price)!=3){
        printf("ERR WRONG_INPUT\n");
        return;
    }
    if (price < 1 || price > 10000) {
        printf("ERR PRICE_OVER_BOUNDARY\n");
        return;
    }
    Product *target=find_product(store,id);
    if(target==NULL){
        printf("ERR NO_PRODUCT\n");
        return;
    }
    target->price=price;
    printf("OK PRICE %s %d\n",id,price);
    target->has_price=1;

};

//促銷活動
/*
如果有活動 promo.active 要=1
記下(A N)requirement
(B P)對應的折價
*/
void handle_promo(Store *store, char *line) {
    char command[20];
    char A[16], B[16];
    int N, P;

    if (sscanf(line, "%19s %15s %d %15s %d",command, A, &N, B, &P) != 5) {
        printf("ERR WRONG_INPUT\n");
        return;
    }

    strcpy(store->promo.A, A);
    store->promo.N = N;
    strcpy(store->promo.B, B);
    store->promo.P = P;
    store->promo.active = 1;

    printf("OK PROMO\n");
}

//新增cart
/*
要自定義cart的id
*/
void handle_cart(Store *store,char*line){
    char command[20];
    char cid[16];
    if(sscanf(line, "%19s %15s", command, cid)!=2){
        printf("ERR WRONG_INPUT\n");
        return;
    }
    if (find_cart(store, cid) != NULL) {
        printf("ERR CART_ALREADY_EXIST\n");
        return;
    }

    Cart*car=create_cart();
    if (car == NULL) {
        printf("ERR FAILED_CREATE_CART\n");
        return;
    }
    strcpy(car->id,cid);
    insert_cart(store,car);
    printf("OK CART %s\n",cid);


};

//綁商品放到應對的購物籃
/*
相同的商品分兩次拿要計算在同一個qty裡
只看拿的種類 不看夠不夠
且qty有上限1000
*/
void handle_add(Store *store,char*line){
    char command[20];
    char cid[16];
    char pid[16];
    int qty;
    if(sscanf(line, "%19s %15s %15s %d", command, cid,pid,&qty)!=4){
        printf("ERR WRONG_INPUT\n");
        return;
    }
    Cart*car=find_cart(store,cid);
    if(car==NULL){
        printf("ERR NO_CART\n");
        return;
    }
    Product *product = find_product(store, pid);

    if (product == NULL) {
        printf("ERR NO_PRODUCT\n");
        return;
    }

    CartItem *item = find_cart_item(car, pid);


    int total = qty;
    if (item != NULL) {
        total += item->qty;
    }

    if (total > 1000) {
        printf("ERR CARTITEM_QUANTITY_OVER_BOUNDARY\n");
        return;
    }

    add_cart_item(car, pid, qty);

    printf("OK ADD %s %s %d\n", cid, pid, total);
    };

//結帳
/*
流程:
1:看cart存不存在
2:看cart是不是空的
3:排序結帳的商品
4:check商品夠不夠 有沒有設定價格
(由於能丟到cart代表商品存在)
5:開始計算價格
6:有沒有promote並記下符不符合promote的要求
7:開始計算每種商品拿了多少 計算商品的價值subtotal
(如果有promote 且符合requirements->打折)
8:從stock上刪掉對應的數量
9:確認送gift
(一個一個送 看有沒有貨 如果完全沒貨 輸出GIFT_SHORT)
(如果一開始就沒貨或是沒有要gift 要print GIFT none)
10:計算profit
EX:無論如何 只要function結束就要remove cart 即使要輸出ERROR
*/
void handle_checkout(Store*store,char*line){
    char command[20];
    char cid[16];
    if(sscanf(line, "%19s %15s", command,cid)!=2){
        printf("ERR WRONG_INPUT\n");
        return;
    }
    Cart*car=NULL;
    car=find_cart(store,cid);
    if(car==NULL){
        printf("ERR NO_CART\n");
        return;
    }
    if (car->items == NULL) {
        printf("RECEIPT %s\n", cid);
        printf("TOTAL 0\n");
        printf("COST 0\n");
        printf("GIFT none\n");
        printf("PROFIT 0\n");
        remove_cart(store, car);
        return;
    }
    //排序商品
    sort_cart_items(car);
     //item cart裡的item
    CartItem*item=car->items;
    int item_type_count=get_cart_item_count(car);
    //prod 對應的product
    Product*prod=find_product(store,item->pid);
    //計算會不會有ERROR
    for(int i=0;i<item_type_count;i++){
        prod=find_product(store,item->pid);
        if(prod->has_price==0){
            printf("ERR NO_PRICE\n");
            remove_cart(store,car);
            return;
        }
        if (get_stock(prod) < item->qty) {
            printf("ERR INSUFFICIENT %s\n",item->pid);
            remove_cart(store,car);
            return;
        }
        item=item->next;

    }
    printf("RECEIPT %s\n",cid);
    item=car->items;

    prod=find_product(store,item->pid);
    Product*promoed=NULL;
    //看有沒有promo
    if (store->promo.active) {
        Product *require = find_product(store, store->promo.A);

        if (require != NULL) {
            item = find_cart_item(car, require->id);

            if (item != NULL && item->qty >= store->promo.N) {
                promoed = find_product(store, store->promo.B);
            }
        }
    }

    //計算total
    int total=0;
    item = car->items;
    while(item!=NULL){
        prod=find_product(store,item->pid);
        int subtotal=0;
        int P=100;
        if(promoed==prod){
            P=store->promo.P;
        }
        subtotal = (prod->price * item->qty * P + 50) / 100;
        printf("  %s x%d @%d ",prod->id,item->qty,prod->price);
        if(promoed==prod){
            printf("*%d%% = %d\n",P,subtotal);
        }
        else{
            printf("= %d\n",subtotal);
        }
        total+=subtotal;
        item=item->next;

    }
    printf("TOTAL %d\n",total);

    //扣庫存and計算COST
    //item cart裡的item
    //prod 對應的product
    int cost=0;
    item=car->items;
    while(item!=NULL){
        prod=find_product(store,item->pid);
        cost+=take_stock(prod,item->qty);
        item=item->next;
    }
    printf("COST %d\n",cost);
    store->revenue += total;
    store->cogs += cost;

    //gift

    prod=store->products;
    Product*lowest=prod;
    int gift_count=total/1000;
    int gift_cost=0;
    int gifted=0;
    while(gift_count){
        prod=store->products;
        lowest=NULL;
        while(prod!=NULL){
            if (prod->has_price && prod->batch_head != NULL){
                if(lowest == NULL ||
                prod->price - prod->batch_head->unit_cost <
                lowest->price - lowest->batch_head->unit_cost ||
                (prod->price - prod->batch_head->unit_cost ==
                 lowest->price - lowest->batch_head->unit_cost &&
                 strcmp(prod->id, lowest->id) < 0)){
                    lowest=prod;
                }
            }

            prod=prod->next;
        }
        if(lowest==NULL){

            break;
        }
        printf("GIFT %s @%d\n",lowest->id,lowest->batch_head->unit_cost);
        gift_count--;
        gifted++;
        gift_cost+=take_stock(lowest,1);


    }
    if(gifted==0){
        printf("GIFT none\n");
    }
    if(gift_count){
        printf("GIFT_SHORT %d\n",gift_count);
    }

    //profit
    int profit=total-cost-gift_cost;
    printf("PROFIT %d\n",profit);
    store->gift_cost += gift_cost;
    remove_cart(store, car);


};


//確認商品的stats
/*
要輸出商品id name price stock
還有商品batch的id qty cost
(如果沒price 輸出none)
*/
void handle_query(Store*store,char*line){
    char command[20];
    char pid[16];
    if(sscanf(line, "%19s %15s", command,pid)!=2){
        printf("ERR WRONG_INPUT\n");
        return;
    }
    Product*item=find_product(store,pid);
    if(item==NULL){
        printf("ERR NO_PRODUCT\n");
        return;
    }
    char name[32]={'\0'};
    strcpy(name,item->name);
    int stock=get_stock(item);
    if (item->has_price) {
        int price=item->price;
        printf("QUERY %s %s price=%d stock=%d\n",pid,name,price,stock);
    }
    else {

        printf("QUERY %s %s price=none stock=%d\n",pid,name,stock);
    }
    Batch*bid=item->batch_head;
    while (bid != NULL) {
        printf("  #%d qty=%d cost=%d\n",bid->id,bid->qty,bid->unit_cost);
        bid=bid->next;
    }

}

//輸出整間店的stats
/*
有什麼product print id stock value
(product輸出要依照ID order 且stock=0不需輸出)
輸出revenue(收入) cogs(進貨支出) giftcost(禮物花費) profit(淨收入)
*/
void handle_report(Store*store,char*line){
    char command[20];

    if(sscanf(line, "%19s ", command)!=1){
        printf("ERR WRONG_INPUT\n");
        return;
    }
    printf("REPORT\n");
    //product output inorder
    Product *products[100];
    int n = 0;

    for (Product *p = store->products; p != NULL; p = p->next) {
        products[n++] = p;
    }
    for(int i=0;i<n;i++){
        Product**smallest=NULL;
        for(int j=0;j<n;j++){
            if(products[j]!=NULL && (smallest==NULL || (strcmp((*smallest)->id,products[j]->id)> 0)) ){
                smallest=&products[j];
            }
        }
        if (smallest == NULL) {
            break;
        }
        if(get_stock((*smallest))>0){
            printf("  %s stock=%d value=%d\n",(*smallest)->id,get_stock(*smallest),get_stock_value(*smallest));
        }
        *smallest=NULL;
    }


    printf("REVENUE %d\n",store->revenue);
    printf("COGS %d\n",store->cogs);
    printf("GIFTCOST %d\n",store->gift_cost);
    printf("PROFIT %d\n",store->revenue-store->cogs-store->gift_cost);

}



