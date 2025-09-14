//CALCULATOR APPLICATION USING CONCURRENT(Threads) CONNECTIONLESS(UDP) SERVER 
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <pthread.h>
#include <ctype.h>
#include <time.h>

#define PORT 8080
#define MAXLINE 1024
#define THREAD_POOL_SIZE 5   //used to handle multiple clients concurrently, how many threads can handle a dequeued task 
#define TASK_QUEUE_SIZE 10   //number of client requests that can be stored in the queue

// Structure to hold client request data
typedef struct {
    char buffer[MAXLINE];
    struct sockaddr_in cliaddr;
    socklen_t len;
} Task; 

Task task_queue[TASK_QUEUE_SIZE];
int queue_front = 0, queue_rear = 0, task_count = 0;
pthread_mutex_t queue_mutex = PTHREAD_MUTEX_INITIALIZER; //allows only one queue to be added to the queue 
pthread_cond_t task_available = PTHREAD_COND_INITIALIZER; 

int sockfd;

void trim(char *str) {  //trims whitespaces
    char *end;
    while(isspace((unsigned char)*str)) str++;
    if(*str == 0) return;
    end = str + strlen(str) - 1;
    while(end > str && isspace((unsigned char)*end)) end--;
    *(end+1) = 0;
} 

char* timestamp() { //assigns timestamp to the requests and the responses 
    static char buffer[64];
    time_t now = time(NULL);
    struct tm *tm_info = localtime(&now);
    strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", tm_info);
    return buffer;
}

double calculate(char op, double a, double b, int *valid) { //performs arithmetic calculations based on user input
    *valid = 1;
    switch(op) {
        case '+': return a + b;
        case '-': return a - b;
        case '*': return a * b;
        case '/': return b != 0 ? a / b : (*valid = 0, 0);
        default: *valid = 0; return 0;
    }
}
//helps avoid an overhead , else we'd be running on thread per client 
//allow worker threads to pick them up for free
//although this is the main thread the main thread and work thread might be accessing the task queue all at the same time , this one mi
// the main server thread might be adding and the worker_thread try to remove from the task queue leading to a race condition 
void enqueue_task(Task task) { // adds a task to the queue after client data is received before it is processed
    pthread_mutex_lock(&queue_mutex);//locks the queue so that no two threads modify it at ones, since this is the pool from where the threads will access the tasks 
    if (task_count < TASK_QUEUE_SIZE) {
        task_queue[queue_rear] = task; //adds a task to the rear of the queue 
        queue_rear = (queue_rear + 1) % TASK_QUEUE_SIZE;
        task_count++;
        pthread_cond_signal(&task_available); //notifies one waiting thread a task is available , the threads us ethis to wait for tasks
    } else {
        printf("[%s] Task queue full. Dropping request.\n", timestamp());
    }
    pthread_mutex_unlock(&queue_mutex);//releases the lock
}

Task dequeue_task() { // removes a task from the queue , like the thread picks them to process them 
    Task task;
    pthread_mutex_lock(&queue_mutex);//locks the queue to avoid raceconditions
    while (task_count == 0) {
        pthread_cond_wait(&task_available, &queue_mutex);// releases mutex and puts the thread to sleep until enqueue_task signals it
    }
    task = task_queue[queue_front];  //fetches the task at the front
    queue_front = (queue_front + 1) % TASK_QUEUE_SIZE;  //uses circular buffer
    task_count--;
    pthread_mutex_unlock(&queue_mutex);
    return task;
}

void* worker_thread(void* arg) {   //threads wait until there's task and pick it from task_queue using dequeue_task() 
    while (1) { 
        Task task = dequeue_task(); // until a task is added to the queue 
        trim(task.buffer);  // trims the data 
        printf("[%s] Processing: '%s'\n", timestamp(), task.buffer); //adds timestamp to the request

        double a, b;
        char op;
        int valid = 1;
        char response[100];
                                  //performs computations
        if (strcmp(task.buffer, "exit") == 0) {
            snprintf(response, sizeof(response), "Goodbye!");
        } else if (sscanf(task.buffer, "%lf %c %lf", &a, &op, &b) == 3) {
            double result = calculate(op, a, b, &valid);
            if (valid) {
                snprintf(response, sizeof(response), "Result: %.2lf", result);
            } else {
                snprintf(response, sizeof(response), "Error: Invalid operation or divide by zero");
            }
        } else {
            snprintf(response, sizeof(response), "Error: Invalid input");
        }

        // Simulate delay for long computation
        sleep(20);

        sendto(sockfd, response, strlen(response), 0, (struct sockaddr*)&task.cliaddr, task.len); // sends results to the client
        printf("[%s] Response sent: %s\n", timestamp(), response);
    }
}

int main() {
    struct sockaddr_in servaddr, cliaddr;
    char buffer[MAXLINE];

    if ((sockfd = socket(AF_INET, SOCK_DGRAM, 0)) < 0) { //sets up the server socket
        perror("socket creation failed");
        exit(EXIT_FAILURE);
    }

    memset(&servaddr, 0, sizeof(servaddr));
    servaddr.sin_family = AF_INET;
    servaddr.sin_addr.s_addr = INADDR_ANY;
    servaddr.sin_port = htons(PORT);

    if (bind(sockfd, (const struct sockaddr *)&servaddr, sizeof(servaddr)) < 0) { //binds it to a port
        perror("bind failed");
        exit(EXIT_FAILURE);
    }

    pthread_t threads[THREAD_POOL_SIZE];//creates worker threads and starts running them before clients connect
    for (int i = 0; i < THREAD_POOL_SIZE; i++) {
        pthread_create(&threads[i], NULL, worker_thread, NULL);
    }

    printf("[Server] Thread pool UDP server running on port %d...\n", PORT);

    while (1) {// allows server continously receive requests and puts them in the task queue 
        Task task;
        task.len = sizeof(task.cliaddr); //wraps the client data in the queue
        int n = recvfrom(sockfd, task.buffer, MAXLINE, 0, (struct sockaddr*)&task.cliaddr, &task.len);
        task.buffer[n] = '\0';
        enqueue_task(task); //add task to the queue for the worker thread to handle
    }

    close(sockfd);
    return 0;
}

