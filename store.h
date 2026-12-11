/*
定義資料結構，並讓不同 .c 檔案能互相使用函式
*/
#ifndef STORE_H
#define STORE_H
/*
WHAT STRUCT NEED TO DO
1:product
(name,id,price,future will add command that add product)
(why no qty? it only ask batch quantity and if 1 batch qty is 0,
  free that batch, so no need add qty at product)

2:batch
(like product but add qty,with different unit cost)
(when calculate value&cost need use the batch's cost)

3:cart
(2 parts, 1 is the cart itself, another is whats inside cart)
(id of cart, id of product, qty of product)
(the cart->cartitem record the first item inside the cart
 and will use linked list to record whats inside the cart)

4:cart item
(the thing inside the cart)
(need record the id of the item and need function to find the product)
(record the qty and calculate is it sufficient in the stock)


5:promote
(if the quantity of A
is at least N, B is sold at P% of its price)


6:store
(general things like knowing how many cart or batch
 and gifting system, total income)





*/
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
    int has_price;
    struct Product *next;

    /*head 貨品的開端 ; tail 貨物的尾端 加新貨就可以直接加在最尾端*/
    Batch *batch_head;
    Batch *batch_tail;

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

    int next_batch_id;

    int revenue;//營收
    int cogs;//成本
    int gift_cost;//gift花費

    int product_count;
    int cart_count;
} Store;


/* Store initialization and memory management */
void init_store(Store *store);
void clear_store(Store *store);
void free_store(Store *store);

/* Product operations */
Product *create_product(void);
void insert_product(Store *store, Product *p);
Product *find_product(Store *store, const char *id);
void free_product(Product *p);

/* Batch operations */
void add_batch(Product *p, int id, int qty, int unit_cost);
void remove_first_batch(Product *p);
int get_stock(Product *p);
int take_stock(Product *p, int qty);
int count_batches(Store *store);
int get_stock_value(Product *p);

/* Cart operations */
Cart *create_cart(void);
void insert_cart(Store *store, Cart *c);
Cart *find_cart(Store *store, const char *id);
void add_cart_item(Cart *c, const char *id, int qty);
CartItem *find_cart_item(Cart *c, const char *pid);
int get_cart_item_count(Cart *c);
void sort_cart_items(Cart *car);
void remove_cart(Store *store, Cart *c);

/* Command handlers */
void handle_price(Store *store, char *line);
void handle_cart(Store *store, char *line);
void handle_add(Store *store, char *line);
void handle_query(Store *store, char *line);
void handle_promo(Store *store, char *line);
void handle_checkout(Store *store, char *line);
void handle_report(Store *store, char *line);

/* File operations */
void handle_import(Store *store, char *line);
void handle_save(Store *store, char *line);
void handle_load(Store *store, char *line);
#endif
