#include <pthread.h>
#include <curl/curl.h>
#include <libxml/HTMLparser.h>
#include <libxml/xpath.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <semaphore.h>
#include <unistd.h>
#include <termios.h>
#include <sys/types.h>
#include <sys/wait.h>

#define MAX_PRODUCTS 16
#define MAX_URL_LENGTH 256
#define MAX_XPATH_LENGTH 256
#define MAX_THREADS 4
#define MAX_NAME_LENGTH 20

#ifdef _WIN32
#define CLEAR "cls"
#else
#define CLEAR "clear"
#endif

// Global variables
int fd[2],n;
char buffer[10];
sem_t sem_producer;
pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex1 = PTHREAD_MUTEX_INITIALIZER;
int urls_to_process = 0;
int urls_processed = 0;
int producer_finished = 0;
char file[MAX_PRODUCTS][MAX_NAME_LENGTH + 5];

struct ThreadData;

struct CURLResponse {
    char *html;
    size_t size;
};

typedef struct {
    char websiteName[MAX_NAME_LENGTH];
    char url[MAX_URL_LENGTH];
    char productNameXPath[MAX_XPATH_LENGTH];
    char productPriceXPath[MAX_XPATH_LENGTH];
} ThreadData;

typedef struct {
    char *name;
    char *price;
} Product;

ThreadData threadData[MAX_PRODUCTS];
int threadDataIndex = 0;

void getPassword(char *password) {
    struct termios oldt, newt;
    printf("                PASSWORD:-");
    fflush(stdout);
    tcgetattr(STDIN_FILENO, &oldt);
    newt = oldt;
    newt.c_lflag &= ~(ECHO);
    tcsetattr(STDIN_FILENO, TCSANOW, &newt);
    scanf("%s", password);
    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
    printf("\n");
}

void *login(void *arg) {
    int attempts = 0;
    char uname[10], pword[10];
    const char *users[] = {"x", "y", "z"}; // change this accordingly
    const char *pass = "pass";

    do {
        system(CLEAR);
        printf("  \n\n\n\t\t*************************************************************\n\n");
        printf("  \t\t****** WELCOME TO WEB SCRAPING SYSTEM!!!PLEASE SIGN IN ******\n\n");
        printf("  \t\t*************************************************************\n\n");
        printf("                USERNAME:- ");
        scanf("%s", uname);
        getPassword(pword);

        int validUser = 0;
        for (int i = 0; i < sizeof(users) / sizeof(users[0]); ++i) {
            if (strcmp(uname, users[i]) == 0) {
                validUser = 1;
                break;
            }
        }

        if (validUser && strcmp(pword, pass) == 0) {
            printf("\n\n\n");
            printf("\t\t============================================================\n");
            printf("\t\t               WELCOME TO WEB SCRAPING SYSTEM!!!          \n");
            printf("\t\t                     LOGIN IS SUCCESSFUL                     \n");
            printf("\t\t============================================================\n");
            printf("\n\n\t\t               SYSTEM IS LOADING... PLEASE WAIT...\n\n");
            printf("\t\t============================================================\n");
            for (int i = 0; i < 3; i++) {
                printf(".");
                sleep(1);
            }
            break;
        } else {
            printf("\n        SORRY !!!!  LOGIN IS UNSUCCESSFUL");
            attempts++;
        }
    } while (attempts < 3);

    if (attempts >= 3) {
        printf("\nSorry, you have entered the wrong username and password for four times!!!\n");
        close(fd[0]);
        write(fd[1], "no", 3);
        exit(0);
    }
    system(CLEAR);
}

static size_t WriteHTMLCallback(void *contents, size_t size, size_t nmemb, void *userp) {
    size_t realsize = size * nmemb;
    struct CURLResponse *mem = (struct CURLResponse *)userp;
    char *ptr = realloc(mem->html, mem->size + realsize + 1);
    if (!ptr) {
        printf("Not enough memory available (realloc returned NULL)\n");
        return 0;
    }
    mem->html = ptr;
    memcpy(&(mem->html[mem->size]), contents, realsize);
    mem->size += realsize;
    mem->html[mem->size] = 0;
    return realsize;
}

void *ProducerThread(void *arg) {
    FILE *file = fopen("urls1.txt", "r");
    if (!file) {
        perror("Failed to open urls1.txt");
        pthread_exit(NULL);
    }

    char buffer[MAX_URL_LENGTH + 2 * MAX_XPATH_LENGTH];
    printf("\t**************************************************************************\n");
    printf("\t\t\t\t\t DATA \t\t\t\n");
    printf("\t**************************************************************************\n");
    while (fgets(buffer, sizeof(buffer), file)) {
        buffer[strcspn(buffer, "\n")] = 0;
        char *name = strtok(buffer, ",");
        char *url = strtok(NULL, ",");
        char *productNameXPath = strtok(NULL, ",");
        char *productPriceXPath = strtok(NULL, ",");
        
        printf("\tName: %s\n", name);
        printf("\tURL: %s\n", url);
        printf("\tProduct Name XPath: %s\n", productNameXPath);
        printf("\tProduct Price XPath: %s\n", productPriceXPath);
        printf("\t---------------------------------------------------------------------------\n");
        
        pthread_mutex_lock(&mutex);
        if (threadDataIndex < MAX_PRODUCTS) {
            strcpy(threadData[threadDataIndex].websiteName, name);
            strcpy(threadData[threadDataIndex].url, url);
            strcpy(threadData[threadDataIndex].productNameXPath, productNameXPath);
            strcpy(threadData[threadDataIndex].productPriceXPath, productPriceXPath);
            threadDataIndex++;
            urls_to_process++;
        }
        pthread_mutex_unlock(&mutex);
    }

    fclose(file);
    pthread_mutex_lock(&mutex);
    producer_finished = 1;
    pthread_mutex_unlock(&mutex);
    for(int i=0;i<MAX_THREADS;i++)
        sem_post(&sem_producer);
    pthread_exit(NULL);
}

void *ScrapeURL(void *arg) {
    while (1) {
        sem_wait(&sem_producer);
        pthread_mutex_lock(&mutex);
        if (urls_processed == urls_to_process) {
            pthread_mutex_unlock(&mutex);
            return 0;
        }
        ThreadData data = threadData[--threadDataIndex];
        pthread_mutex_unlock(&mutex);
        
        CURL *curl_handle;
        CURLcode res;
        struct CURLResponse response;

        curl_handle = curl_easy_init();
        if (!curl_handle) {
            fprintf(stderr, "Curl initialization failed\n");
            pthread_exit(NULL);
        }

        response.html = malloc(1);
        response.size = 0;

        curl_easy_setopt(curl_handle, CURLOPT_URL, data.url);
        curl_easy_setopt(curl_handle, CURLOPT_WRITEFUNCTION, WriteHTMLCallback);
        curl_easy_setopt(curl_handle, CURLOPT_WRITEDATA, (void *)&response);
        curl_easy_setopt(curl_handle, CURLOPT_USERAGENT, "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/117.0.0.0 Safari/537.36");

        res = curl_easy_perform(curl_handle);
        if (res != CURLE_OK) {
            fprintf(stderr, "GET request failed: %s\n", curl_easy_strerror(res));
            pthread_exit(NULL);
        }

        htmlDocPtr doc = htmlReadMemory(response.html, (unsigned long)response.size, NULL, NULL, HTML_PARSE_NOERROR);
        Product products[MAX_PRODUCTS];
        int productCount = 0;

        xmlXPathContextPtr context = xmlXPathNewContext(doc);
        xmlXPathObjectPtr productHTMLElements = xmlXPathEvalExpression((xmlChar *)data.productNameXPath, context);
        xmlXPathObjectPtr priceHTMLElements = xmlXPathEvalExpression((xmlChar *)data.productPriceXPath, context);

        for (int i = 0; i < productHTMLElements->nodesetval->nodeNr; ++i) {
            xmlNodePtr productNode = productHTMLElements->nodesetval->nodeTab[i];
            xmlNodePtr priceNode = priceHTMLElements->nodesetval->nodeTab[i];
            char *productName = (char *)xmlNodeGetContent(productNode);
            char *productPrice = (char *)xmlNodeGetContent(priceNode);

            Product product;
            product.name = strdup(productName);
            product.price = strdup(productPrice);

            free(productName);
            free(productPrice);
            products[productCount] = product;
            productCount++;
        }

        xmlXPathFreeObject(productHTMLElements);
        xmlXPathFreeObject(priceHTMLElements);
        xmlXPathFreeContext(context);
        xmlFreeDoc(doc);
        curl_easy_cleanup(curl_handle);

        char filename[MAX_NAME_LENGTH + 5];
        strcpy(filename, data.websiteName);
        strcat(filename, ".csv");

        FILE *csvFile = fopen(filename, "w");
        if (csvFile == NULL) {
            perror("Failed to open the CSV output file!");
            pthread_exit(NULL);
        }
        fprintf(csvFile, "name,price\n");
        for (int i = 0; i < productCount; i++) {
            fprintf(csvFile, "%s,%s\n", products[i].name, products[i].price);
            free(products[i].name);
            free(products[i].price);
        }
        fclose(csvFile);

        pthread_mutex_lock(&mutex1);
        strcpy(file[urls_processed],filename);
        urls_processed++;
        pthread_mutex_unlock(&mutex1);
    }
    pthread_exit(NULL);
}

float range;
int global_i=0;

void *filter_data(void *arg) {
    pthread_mutex_lock(&mutex);
    if(global_i==0){
        printf("Enter Price Range: ");
        scanf("%f",&range);
        global_i++;
    } 
    pthread_mutex_unlock(&mutex);

    int start = *((int *)arg);
    int end = start + (urls_processed / MAX_THREADS);
    for (int j = start; j < end; j++) {
        printf("\t**************************************************************************\n\n");
        printf("\t\t\tfile name: %s is opening\n", file[j]);
        printf("\t**************************************************************************\n\n");
        FILE *csvFile = fopen(file[j], "r");
        if (csvFile == NULL) {
            perror("Failed to open the CSV file!");
            continue;
        }
        char line[256];
        fgets(line, sizeof(line), csvFile);
        
        pthread_mutex_lock(&mutex);
        while (fgets(line, sizeof(line), csvFile)) {
            char *name = strtok(line, ",£");
            char *price_str = strtok(NULL, ",£");
            float price = atof(price_str);
            if (price <= range) {
                printf("\tProduct: %s,\t Price: %.2f\n", name, price);
            }
        } 
        printf("\t**************************************************************************\n\n");
        fclose(csvFile);
        pthread_mutex_unlock(&mutex); 
    }
    return NULL;
}

float lowest=INT_MAX;
char product_name[20];

void *lowest_data(void *arg) {
    int start = *((int *)arg);
    int end = start + (urls_processed / MAX_THREADS);
    for (int j = start; j < end; j++) {
        FILE *csvFile = fopen(file[j], "r");
        if (csvFile == NULL) {
            perror("Failed to open the CSV file!");
            continue;
        }
        char line[256];
        fgets(line, sizeof(line), csvFile);
        while (fgets(line, sizeof(line), csvFile)) {
            char *name = strtok(line, ",£");
            char *price_str = strtok(NULL, ",£");
            float price = atof(price_str);
            pthread_mutex_lock(&mutex);
            if (price < lowest) {
                lowest = price;
                strcpy(product_name, name);
            }
            pthread_mutex_unlock(&mutex);
        }
        fclose(csvFile);
    }
    return NULL;
}

float highest=0;

void *highest_data(void *arg) {
    int start = *((int *)arg);
    int end = start + (urls_processed / MAX_THREADS);
    for (int j = start; j < end; j++) {
        FILE *csvFile = fopen(file[j], "r");
        if (csvFile == NULL) {
            perror("Failed to open the CSV file!");
            continue;
        }
        char line[256];
        fgets(line, sizeof(line), csvFile);
        while (fgets(line, sizeof(line), csvFile)) {
            char *name = strtok(line, ",£");
            char *price_str = strtok(NULL, ",£");
            float price = atof(price_str);
            pthread_mutex_lock(&mutex);
            if (price > highest) {
                highest = price;
                strcpy(product_name, name);
            }
            pthread_mutex_unlock(&mutex);
        }
        fclose(csvFile);
    }
    return NULL;
}

void *display_data(void *arg) {
    int start = *((int *)arg);
    int end = start + (urls_processed / MAX_THREADS);
    for (int j = start; j < end; j++) {
        FILE *csvFile = fopen(file[j], "r");
        if (csvFile == NULL) {
            perror("Failed to open the CSV file!");
            continue;
        }
        pthread_mutex_lock(&mutex);
        char line[256];
        fgets(line, sizeof(line), csvFile);
        printf("\n\t**************************************************************************\n");
        printf("\t\t\t\t WEBSITE NAME : %s \n",file[j]);
        printf("\t**************************************************************************\n");
        printf("\tPRODUCT NAME \t PRODUCT PRICE\t\t\n");
        printf("\t**************************************************************************\n");
        while (fgets(line, sizeof(line), csvFile)) {
            char *name = strtok(line, ",£");
            char *price_str = strtok(NULL, ",£");
            printf("\tProduct: %s,\t Price: %s", name, price_str);
        } 
        printf("\t**************************************************************************\n\n");
        fclose(csvFile);
        pthread_mutex_unlock(&mutex); 
    }
    return NULL;
}

int main() {
    system(CLEAR);
    pid_t pid;
    pipe(fd);

    pid=fork();
    if(pid==0){
        pthread_t loginThread;
        if (pthread_create(&loginThread, NULL, login, NULL)) {
            fprintf(stderr, "Error creating producer thread\n");
            return 1;
        }
        pthread_join(loginThread,NULL);
    }else if(pid>0){
        wait(NULL);
        close(fd[1]);
        n = read(fd[0], buffer, 10);
        if(strcmp(buffer,"no")==0){
            exit(0);
        }
        printf("buffer %s\n",buffer);
        curl_global_init(CURL_GLOBAL_ALL);
        sem_init(&sem_producer, 0, 0);
        pthread_t producerThread, consumerThreads[MAX_THREADS], Threads[MAX_THREADS];

        if (pthread_create(&producerThread, NULL, ProducerThread, NULL)) {
            fprintf(stderr, "Error creating producer thread\n");
            return 1;
        }

        for (int i = 0; i < MAX_THREADS; i++) {
            if (pthread_create(&consumerThreads[i], NULL, ScrapeURL, NULL)) {
                fprintf(stderr, "Error creating consumer thread %d\n", i);
                return 1;
            }
        }

        if (pthread_join(producerThread, NULL)) {
            fprintf(stderr, "Error joining producer thread\n");
            return 1;
        }else{
            printf("producer thread join\n");
        }

        for (int i = 0; i < MAX_THREADS; i++) {
            sem_post(&sem_producer);
        }

        for (int i = 0; i < MAX_THREADS; i++) {
            if (pthread_join(consumerThreads[i], NULL)) {
                fprintf(stderr, "Error joining consumer thread %d\n", i);
                return 1;
            }else{
                printf("consumer thread %d join\n",i);
            }
        }
        
        int choice;
        do{ 
            printf("\n\n");
            printf("\t\t\t\t\tWEB SCRAPING");
            printf("\n\n\n");
            printf("\t\t************************************************************\n");
            printf("\t\t**    1-DISPLAY MAXIMUM RANGE PRODUCT                     **\n");
            printf("\t\t**    2-LOWEST PRICE PRODUCT                              **\n");
            printf("\t\t**    3-HIGHEST PRICE PRODUCT                             **\n");
            printf("\t\t**    4-DISPLAY PRODUCT                                   **\n");
            printf("\t\t**    0-EXIT                                              **\n");			
            printf("\t\t************************************************************\n");
            printf("\t\t\tEnter Choice: ");
            scanf("%d",&choice);
            
            switch(choice){
                case 1:{
                    global_i=0;
                    for (int i = 0; i < MAX_THREADS; i++) {
                        int *start_index = malloc(sizeof(int));
                        if (start_index == NULL) {
                            fprintf(stderr, "Error allocating memory for thread argument\n");
                            return 1;
                        }
                        *start_index = i;
                        if (pthread_create(&Threads[i], NULL, filter_data, start_index)) {
                            fprintf(stderr, "Error creating filter thread %d\n", i);
                            return 1;
                        }
                    }
                    for (int i = 0; i < MAX_THREADS; i++) {
                        if (pthread_join(Threads[i], NULL)) {
                            fprintf(stderr, "Error joining consumer thread %d\n", i);
                            return 1;
                        }
                    }
                } break;
                
                case 2:{
                    system(CLEAR);
                    for (int i = 0; i < MAX_THREADS; i++) {
                        int *start_index = malloc(sizeof(int));
                        if (start_index == NULL) {
                            fprintf(stderr, "Error allocating memory for thread argument\n");
                            return 1;
                        }
                        *start_index = i;
                        if (pthread_create(&Threads[i], NULL, lowest_data, start_index)) {
                            fprintf(stderr, "Error creating filter thread %d\n", i);
                            return 1;
                        }
                    }
                    for (int i = 0; i < MAX_THREADS; i++) {
                        if (pthread_join(Threads[i], NULL)) {
                            fprintf(stderr, "Error joining consumer thread %d\n", i);
                            return 1;
                        }
                    }
                    printf("\n\n\t**************************************************************************\n");
                    printf("\t\t\tLOWEST PRODUCT\t\t\n");
                    printf("\t**************************************************************************\n");
                    printf("\tProduct: %s,\t Price: %.2f\n", product_name, lowest);
                    printf("\t**************************************************************************\n\n");
                } break;
                
                case 3:{
                    system(CLEAR);
                    for (int i = 0; i < MAX_THREADS; i++) {
                        int *start_index = malloc(sizeof(int));
                        if (start_index == NULL) {
                            fprintf(stderr, "Error allocating memory for thread argument\n");
                            return 1;
                        }
                        *start_index = i;
                        if (pthread_create(&Threads[i], NULL, highest_data, start_index)) {
                            fprintf(stderr, "Error creating filter thread %d\n", i);
                            return 1;
                        }
                    }
                    for (int i = 0; i < MAX_THREADS; i++) {
                        if (pthread_join(Threads[i], NULL)) {
                            fprintf(stderr, "Error joining consumer thread %d\n", i);
                            return 1;
                        }
                    }
                    printf("\n\n\t**************************************************************************\n");
                    printf("\t\t\tHIGHEST PRODUCT\t\t\n");
                    printf("\t**************************************************************************\n");
                    printf("\tProduct: %s,\t Price: %.2f\n", product_name, highest);
                    printf("\t**************************************************************************\n\n");
                } break;
                
                case 4:{
                    system(CLEAR);
                    for (int i = 0; i < MAX_THREADS; i++) {
                        int *start_index = malloc(sizeof(int));
                        if (start_index == NULL) {
                            fprintf(stderr, "Error allocating memory for thread argument\n");
                            return 1;
                        }
                        *start_index = i;
                        if (pthread_create(&Threads[i], NULL, display_data, start_index)) {
                            fprintf(stderr, "Error creating filter thread %d\n", i);
                            return 1;
                        }
                    }
                    for (int i = 0; i < MAX_THREADS; i++) {
                        if (pthread_join(Threads[i], NULL)) {
                            fprintf(stderr, "Error joining consumer thread %d\n", i);
                            return 1;
                        }
                    }
                } break;
                
                case 0: break;
                default: printf("\t\t\tEnter Valid Choice!!\n");
            }
        } while(choice!=0);
        
        printf("\n\t\t\tTHANK YOU FOR USING THIS PROGRAM!!");
        for(int i=0;i<3;i++){
            printf(".");
            sleep(1);
        }
        system(CLEAR);
        printf("\n\n\n\n\n");
        printf("\t\t\t************************\n");
        printf("\t\t\t**    23K-2080        **\n");
        printf("\t\t\t**    23P-0658        **\n");
        printf("\t\t\t**    23K-2024        **\n");			
		printf("\t\t\t**    23K-2037        **\n");					
        printf("\t\t\t************************\n");
        curl_global_cleanup();
        sem_destroy(&sem_producer);
    }
    return 0;
}
