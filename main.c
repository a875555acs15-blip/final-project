/*
接收指令、判斷指令要交給誰處理
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "store.h"

//辨識指令並分派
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
/*
line=輸入的那一行
形式是 CMD and rest
ex PRICE P005 999
*/
int process_command(Store *store,char*line){

    char command[20];

    if (sscanf(line, "%19s", command) != 1) {
        return 0;
    }

    if (strcmp(command, "IMPORT") == 0) {
        handle_import(store, line);
    }

    else if (strcmp(command, "PRICE") == 0) {
        handle_price(store, line);
    }

    else if (strcmp(command, "PROMO") == 0) {
        handle_promo(store, line);
    }

    else if (strcmp(command, "CART") == 0) {
        handle_cart(store, line);
    }

    else if (strcmp(command, "ADD") == 0) {
        handle_add(store, line);
    }

    else if (strcmp(command, "CHECKOUT") == 0) {
        handle_checkout(store, line);
    }

    else if (strcmp(command, "QUERY") == 0) {
        handle_query(store, line);
    }

    else if (strcmp(command, "REPORT") == 0) {
        handle_report(store, line);
    }

    else if (strcmp(command, "SAVE") == 0) {
        handle_save(store, line);
    }

    else if (strcmp(command, "LOAD") == 0) {
        handle_load(store, line);
    }

    else if (strcmp(command, "QUIT") == 0) {
        printf("BYE\n");
        return 1;
    }
    else{
        printf("ERR UNKNOWN COMMAND\n");
    }

    return 0;
};

int main(void)
{
    Store store = {0};
    init_store(&store);

    char line[130];

    while (fgets(line, sizeof(line), stdin) != NULL) {
        if (process_command(&store, line)) {
            break;
        }
    }

    free_store(&store);
    return 0;
}
