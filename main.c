#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <dirent.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <time.h>
#include <pthread.h>

#define STOCK_DIR "stock"
#define BUY_HISTORY "history_buy.txt"
#define RESTOCK_HISTORY "history_restock.txt"
#define MAX_PRODUCTS 100

pthread_mutex_t stock_mutex = PTHREAD_MUTEX_INITIALIZER;

typedef struct {
    int stt;
    char name[100];
    int qty;
} Product;

typedef struct {
    char buyer_name[100];
    int stt;
    char item_name[100];
    int buy_qty;
} TransactionData;


void get_current_time(char* buffer, int size) {
    time_t t = time(NULL);
    struct tm *tm = localtime(&t);
    strftime(buffer, size, "%Y-%m-%d %H:%M:%S", tm);
}

void init_system() {
    struct stat st = {0};
    if (stat(STOCK_DIR, &st) == -1) {
        mkdir(STOCK_DIR, 0700);
    }
}

int get_quantity(const char* item_name) {
    char path[256];
    snprintf(path, sizeof(path), "%s/%s.txt", STOCK_DIR, item_name);
    
    int fd = open(path, O_RDONLY);
    if (fd < 0) return -1;
    
    char buffer[32];
    ssize_t bytes_read = read(fd, buffer, sizeof(buffer) - 1);
    close(fd);
    
    if (bytes_read > 0) {
        buffer[bytes_read] = '\0';
        return atoi(buffer);
    }
    return 0;
}

void set_quantity(const char* item_name, int qty) {
    char path[256];
    snprintf(path, sizeof(path), "%s/%s.txt", STOCK_DIR, item_name);
    
    int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0) return;
    
    char buffer[32];
    int len = snprintf(buffer, sizeof(buffer), "%d", qty);
    write(fd, buffer, len);
    close(fd);
}

void log_history(const char* filename, const char* name, int stt, const char* item, int qty, const char* action) {
    int fd = open(filename, O_WRONLY | O_CREAT | O_APPEND, 0644);
    if (fd < 0) return;
    
    char time_str[64];
    get_current_time(time_str, sizeof(time_str));
    
    char log_entry[512];
    int len;
    if (stt > 0) {
        len = snprintf(log_entry, sizeof(log_entry), 
                       "[%s] User: %s | Action: %s | Product: [ID: %d] %s | Quantity: %d\n", 
                       time_str, name, action, stt, item, qty);
    } else {
        len = snprintf(log_entry, sizeof(log_entry), 
                       "[%s] User: %s | Action: %s | Product: %s | Quantity: %d\n", 
                       time_str, name, action, item, qty);
    }
    
    write(fd, log_entry, len);
    close(fd);
}

int load_products(Product products[]) {
    DIR *d = opendir(STOCK_DIR);
    struct dirent *dir;
    int count = 0;
    
    if (d) {
        while ((dir = readdir(d)) != NULL) {
            if (strstr(dir->d_name, ".txt")) {
                if (count >= MAX_PRODUCTS) break;
                
                char item_name[100];
                strncpy(item_name, dir->d_name, strlen(dir->d_name) - 4);
                item_name[strlen(dir->d_name) - 4] = '\0';
                
                products[count].stt = count + 1;
                strncpy(products[count].name, item_name, sizeof(products[count].name) - 1);
                products[count].qty = get_quantity(item_name);
                count++;
            }
        }
        closedir(d);
    }
    return count;
}

void display_products(Product products[], int count) {
    printf("\n--- CURRENT AVAILABLE PRODUCTS ---\n");
    if (count == 0) {
        printf(" (Stock is currently empty!)\n");
    } else {
        for (int i = 0; i < count; i++) {
            printf(" %d. %s : %d\n", products[i].stt, products[i].name, products[i].qty);
        }
    }
    printf("----------------------------------\n");
}

void add_new_product() {
    char item[100];
    int initial_qty;
    
    printf("Enter new product name (e.g., apple, orange): ");
    scanf("%s", item);
    
    if (get_quantity(item) != -1) {
        printf("Product '%s' already exists in stock!\n", item);
        return;
    }
    
    printf("Enter initial quantity: ");
    scanf("%d", &initial_qty);
    
    set_quantity(item, initial_qty);
    printf("Product '%s' created successfully!\n", item);
}

void view_and_interact() {
    Product products[MAX_PRODUCTS];
    int count = load_products(products);
    
    display_products(products, count);
    if (count == 0) return;
    
    printf("\nWhat would you like to do next?\n");
    printf("1. Purchase product\n");
    printf("2. Restock (Add quantity)\n");
    printf("3. Leave / Back\n");
    printf("Your choice: ");
    
    int choice;
    scanf("%d", &choice);
    
    if (choice == 1 || choice == 2) {
        char name[100];
        int stt, qty;
        
        printf("Enter your full name: ");
        scanf(" %[^\n]", name);
        
        printf("Enter Product ID: ");
        scanf("%d", &stt);
        
        if (stt < 1 || stt > count) {
            printf("Error: Invalid Product ID!\n");
            return;
        }
        
        char* item_name = products[stt - 1].name;
        int current_qty = products[stt - 1].qty;
        
        printf("Enter quantity: ");
        scanf("%d", &qty);
        
        if (choice == 1) {             if (qty > current_qty) {
                printf("Error: Insufficient stock! (Only %d remaining)\n", current_qty);
            } else {
                set_quantity(item_name, current_qty - qty);
                log_history(BUY_HISTORY, name, stt, item_name, qty, "Purchase");
                printf("Purchase completed successfully!\n");
            }
        } else { 
            set_quantity(item_name, current_qty + qty);
            log_history(RESTOCK_HISTORY, name, stt, item_name, qty, "Restock");
            printf("Stock updated successfully!\n");
        }
    }
}

void view_history() {
    printf("\nSelect history log to view:\n");
    printf("1. Transaction History (Purchases)\n");
    printf("2. Restock History\n");
    printf("Your choice: ");
    
    int choice;
    scanf("%d", &choice);
    
    const char* file_to_read = (choice == 1) ? BUY_HISTORY : ((choice == 2) ? RESTOCK_HISTORY : NULL);
    if (!file_to_read) {
        printf("Invalid choice.\n");
        return;
    }
    
    int fd = open(file_to_read, O_RDONLY);
    if (fd < 0) {
        printf("No history records found.\n");
        return;
    }
    
    printf("\n--- HISTORY LOGS ---\n");
    char buffer[1024];
    ssize_t bytes_read;
    while ((bytes_read = read(fd, buffer, sizeof(buffer) - 1)) > 0) {
        buffer[bytes_read] = '\0';
        printf("%s", buffer);
    }
    close(fd);
}

void* thread_buy_item(void* arg) {
    TransactionData* data = (TransactionData*)arg;
    
    pthread_mutex_lock(&stock_mutex); 
    
    int current_qty = get_quantity(data->item_name);
    
    if (current_qty == -1) {
        printf("[Failed] %s purchase failed! Product '%s' does not exist.\n", data->buyer_name, data->item_name);
    }
    else if (current_qty >= data->buy_qty) {
        set_quantity(data->item_name, current_qty - data->buy_qty);
        log_history(BUY_HISTORY, data->buyer_name, data->stt, data->item_name, data->buy_qty, "Purchase (Multi-thread)");
        printf("[Success] %s bought %d unit(s) of '[ID: %d] %s'. Stock remaining: %d\n", 
               data->buyer_name, data->buy_qty, data->stt, data->item_name, current_qty - data->buy_qty);
    } else {
        printf("[Failed] %s cannot buy %d unit(s) of '[ID: %d] %s'. Stock remaining: %d.\n", 
               data->buyer_name, data->buy_qty, data->stt, data->item_name, current_qty);
    }
    
    pthread_mutex_unlock(&stock_mutex); 
    return NULL;
}

void simulate_multithread_buy() {
    Product products[MAX_PRODUCTS];
    int product_count = load_products(products);
    
    if (product_count == 0) {
        printf("Stock is empty. Simulation aborted!\n");
        return;
    }
    
    int num_customers;
    printf("\nEnter number of concurrent buyers: ");
    scanf("%d", &num_customers);
    
    if (num_customers <= 0) return;
    
    TransactionData* data_array = malloc(num_customers * sizeof(TransactionData));
    pthread_t* threads = malloc(num_customers * sizeof(pthread_t));
    
    for (int i = 0; i < num_customers; i++) {
        printf("\n--- Enter details for Buyer %d ---\n", i + 1);
        display_products(products, product_count);
        
        printf("Enter name for Buyer %d: ", i + 1);
        scanf(" %[^\n]", data_array[i].buyer_name);
        
        int stt;
        printf("Enter Product ID to purchase: ");
        scanf("%d", &stt);
        
        while (stt < 1 || stt > product_count) {
            printf("Invalid Product ID. Please try again: ");
            scanf("%d", &stt);
        }
        
        data_array[i].stt = stt;
        strncpy(data_array[i].item_name, products[stt - 1].name, sizeof(data_array[i].item_name) - 1);
        
        printf("Enter quantity to purchase: ");
        scanf("%d", &data_array[i].buy_qty);
    }
    
    printf("\n>>> STARTING CONCURRENT TRANSACTIONS <<<\n");
    for (int i = 0; i < num_customers; i++) {
        pthread_create(&threads[i], NULL, thread_buy_item, &data_array[i]);
    }
    
    for (int i = 0; i < num_customers; i++) {
        pthread_join(threads[i], NULL);
    }
    
    free(data_array);
    free(threads);
    printf("\n>>> MULTI-THREAD SIMULATION COMPLETED <<<\n");
}

void manage_delete_products() {
    Product products[MAX_PRODUCTS];
    int total = load_products(products);
    
    display_products(products, total);
    if (total == 0) return;

    printf("\n--- PRODUCT DELETION MANAGEMENT ---\n");
    printf("1. Delete specific products by ID (Keep at least 1)\n");
    printf("2. Delete ALL products\n");
    printf("3. Back\n");
    printf("Your choice: ");
    
    int choice;
    if (scanf("%d", &choice) != 1) {
        while(getchar() != '\n');
        return;
    }
    
    if (choice == 1) {
        if (total <= 1) {
            printf("\nError: Stock currently has only 1 product. At least 1 must remain. Choose 'Delete ALL' if you wish to clear completely!\n");
            return;
        }
        
        int max_del = total - 1;
        printf("\nCurrently %d products available. You can delete between 1 and %d products.\n", total, max_del);
        
        int num_to_delete;
        printf("Enter NUMBER of products to delete: ");
        scanf("%d", &num_to_delete);
        
        if (num_to_delete < 1 || num_to_delete > max_del) {
            printf("Error: Invalid quantity! (Must be between 1 and %d)\n", max_del);
            return;
        }
        
        int stt_list[100];
        for (int i = 0; i < num_to_delete; i++) {
            printf("Enter Product ID for item #%d to delete: ", i + 1);
            scanf("%d", &stt_list[i]);
            
            if (stt_list[i] < 1 || stt_list[i] > total) {
                printf("Product ID %d is invalid! Operation canceled.\n", stt_list[i]);
                return;
            }
        }
        
        pthread_mutex_lock(&stock_mutex);
        int success_count = 0;
        
        for (int i = 0; i < num_to_delete; i++) {
            int stt = stt_list[i];
            char* item_name = products[stt - 1].name;
            
            char path[256];
            snprintf(path, sizeof(path), "%s/%s.txt", STOCK_DIR, item_name);
            
            if (unlink(path) == 0) {
                printf(" - Successfully deleted: [ID: %d] %s\n", stt, item_name);
                log_history(RESTOCK_HISTORY, "Admin", stt, item_name, 0, "Delete Product");
                success_count++;
            } else {
                printf(" - Error: Failed to delete [ID: %d] %s\n", stt, item_name);
            }
        }
        
        pthread_mutex_unlock(&stock_mutex);
        printf("\nDeletion completed for %d/%d requested products.\n", success_count, num_to_delete);
        
    } 
    else if (choice == 2) {
        char confirm;
        printf("\nWARNING: Are you sure you want to delete ALL items in stock? (y/n): ");
        scanf(" %c", &confirm);
        
        if (confirm != 'y' && confirm != 'Y') {
            printf("Stock clearing canceled.\n");
            return;
        }

        pthread_mutex_lock(&stock_mutex);
        DIR *d = opendir(STOCK_DIR);
        struct dirent *dir;
        char path[256];
        int count = 0;

        if (d) {
            while ((dir = readdir(d)) != NULL) {
                if (strstr(dir->d_name, ".txt")) {
                    snprintf(path, sizeof(path), "%s/%s", STOCK_DIR, dir->d_name);
                    if (unlink(path) == 0) {
                        count++;
                    }
                }
            }
            closedir(d);
            log_history(RESTOCK_HISTORY, "Admin", 0, "All Products", 0, "Clear Stock");
            printf("Successfully deleted %d items from stock!\n", count);
        }
        pthread_mutex_unlock(&stock_mutex);
    }
}

int main() {
    init_system();
    int choice;
    
    while (1) {
        printf("\n============================================\n");
        printf("         STORE MANAGEMENT SYSTEM\n");
        printf("============================================\n");
        printf("1. Add new product to stock\n");
        printf("2. View products, Purchase, Restock\n");
        printf("3. View transaction / restock history\n");
        printf("4. Multi-thread simulation (Concurrent buyers)\n");
        printf("5. Product deletion management (Partial / All)\n");
        printf("6. Exit\n");
        printf("============================================\n");
        printf("Enter your choice: ");
        
        if (scanf("%d", &choice) != 1) {
            while(getchar() != '\n');
            continue;
        }
        
        switch (choice) {
            case 1: add_new_product(); break;
            case 2: view_and_interact(); break;
            case 3: view_history(); break;
            case 4: simulate_multithread_buy(); break;
            case 5: manage_delete_products(); break;
            case 6: 
                printf("Goodbye!\n");
                exit(0);
            default:
                printf("Invalid choice, please try again!\n");
        }
    }
    return 0;
}
