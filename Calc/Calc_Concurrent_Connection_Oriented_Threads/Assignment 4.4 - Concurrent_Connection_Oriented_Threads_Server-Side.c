/*
 * Conceptual Algorithm - Concurrent Thread Pool Server (Connection-Oriented)
 
 * 1. Define task and thread pool structures for managing client connections and worker threads.
 * 2. Define threadpool_worker() function where each worker thread:
 *      - Waits for a task (client socket).
 *      - Executes handle_client() on it.
 *      - Loops to wait for the next task.
 * 3. Implement threadpool_create() to initialize thread pool resources, queue, mutex, and spawn worker threads.
 * 4. Implement threadpool_add_task() to safely enqueue a new client socket into the task queue.
 * 5. Implement threadpool_destroy() to gracefully shut down the thread pool and free all resources.
 * 6. In main():
 *      - Create, bind, and listen on the server TCP socket.
 *      - Create the thread pool.
 *      - Continuously accept new client connections.
 *      - Add each accepted socket as a task to the thread pool for processing.
 */


#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <pthread.h>
#include <ctype.h> // For isdigit (though not used in final calculation logic, good to have if needed)

#define PORT 8081
#define BUFFER_SIZE 1024

// --- Thread Pool Defines ---
#define THREAD_POOL_SIZE 4   // Number of worker threads in the pool
#define TASK_QUEUE_SIZE 100  // Maximum number of pending client connections in the queue

// --- Thread Pool Structures ---

// Structure for a task (client socket)
typedef struct {
    int client_socket;
} task_t;

// Structure for the thread pool
typedef struct {
    pthread_mutex_t lock;    // Mutex to protect access to the task queue
    pthread_cond_t notify;   // Condition variable for workers to wait for tasks
    pthread_t *threads;      // Array of worker thread IDs
    task_t *queue;           // Circular queue for client socket tasks
    int head;                // Index of the first task in the queue
    int tail;                // Index of the next available slot in the queue
    int count;               // Current number of tasks in the queue
    int shutdown;            // Flag to signal threads to shut down
    int started;             // Number of threads successfully started
    int max_threads;         // Maximum number of worker threads
    int max_queue;           // Maximum size of the task queue
} threadpool_t;

// --- Function Prototypes for Thread Pool (Implemented below main server functions) ---
void *threadpool_worker(void *arg);
threadpool_t *threadpool_create(int num_threads, int max_queue_size);
void threadpool_destroy(threadpool_t *pool, int graceful_shutdown);
int threadpool_add_task(threadpool_t *pool, int client_socket);

// --- Server Specific Functions ---

// Function to perform simple calculation
int calculate(const char *input) {
    int num1, num2;
    char operator;

    // Use sscanf to parse the input string in the format "num1 operator num2"
    if (sscanf(input, "%d %c %d", &num1, &operator, &num2) != 3) {
        return -1; // Invalid input format
    }

    switch (operator) {
        case '+': return num1 + num2;
        case '-': return num1 - num2;
        case '*': return num1 * num2;
        case '/': 
            if (num2 != 0) return num1 / num2;
            else return -2; // Division by zero
        default: return -1; // Invalid operator
    }
}

// Thread handler function: This is the actual task executed by worker threads
// It handles communication with a single client.
void *handle_client(void *client_socket_ptr) {
    // Cast the void pointer back to an int pointer and dereference it
    int sock = *(int *)client_socket_ptr;
    free(client_socket_ptr); // Free the allocated memory for the socket descriptor

    char buffer[BUFFER_SIZE];
    int valread;

    pthread_t thread_id = pthread_self(); // Get the ID of the current worker thread for logging
    printf("[THREAD %p] Handler assigned to client socket %d.\n", (void *)thread_id, sock);

    // Loop to continuously read from and write to the client
    while ((valread = read(sock, buffer, BUFFER_SIZE)) > 0) {
        buffer[valread] = '\0'; // Null-terminate the received data
        printf("[THREAD %p] Received from socket %d: %s\n", (void *)thread_id, sock, buffer);

        // Check if the client wants to exit
        if (strncmp(buffer, "exit", 4) == 0) {
            printf("[THREAD %p] Client disconnected from socket %d.\n", (void *)thread_id, sock);
            close(sock);    // Close the client socket
            return NULL;    // Important: return to allow worker thread to pick next task
        }

        // Perform the calculation
        int result = calculate(buffer);

        // Prepare the response based on the calculation result
        if (result == -1) {
            snprintf(buffer, BUFFER_SIZE, "Invalid input format. Please use 'num1 operator num2'.");
        } else if (result == -2) {
            snprintf(buffer, BUFFER_SIZE, "Error: Division by zero.");
        } else {
            snprintf(buffer, BUFFER_SIZE, "Result: %d", result);
        }

        // Send back the response to the client
        if (send(sock, buffer, strlen(buffer), 0) < 0) {
            perror("[THREAD] Send error");
            break; // Break on send error, effectively disconnecting from the client
        }
    }

    // Handle cases where read returns 0 (graceful disconnect) or -1 (error)
    if (valread == 0) {
        printf("[THREAD %p] Client disconnected gracefully from socket %d.\n", (void *)thread_id, sock);
    } else if (valread == -1) {
        perror("[THREAD] Read error");
    }

    close(sock); // Ensure the socket is closed upon task completion or error
    return NULL; // Task completed, worker thread will return to pool and await next task
}

// --- Thread Pool Implementations ---

// Worker thread function: continuously fetches tasks from the queue and executes them
void *threadpool_worker(void *arg) {
    threadpool_t *pool = (threadpool_t *)arg;
    task_t task;
    pthread_t self_id = pthread_self(); // Get the ID of the current worker thread

    while (1) {
        pthread_mutex_lock(&(pool->lock)); // Acquire lock to access the shared queue

        // Wait for a task to be available or for a shutdown signal
        while (pool->count == 0 && !pool->shutdown) {
            pthread_cond_wait(&(pool->notify), &(pool->lock));
        }

        // Check for shutdown condition after being woken up.
        // If shutdown is signaled AND the queue is empty, the thread can exit.
        if (pool->shutdown && pool->count == 0) {
            pthread_mutex_unlock(&(pool->lock)); // Release lock before exiting
            printf("[THREAD %p] Shutting down.\n", (void *)self_id);
            pthread_exit(NULL); // Terminate the worker thread
        }

        // Dequeue a task from the circular queue
        task = pool->queue[pool->head];
        pool->head = (pool->head + 1) % pool->max_queue;
        pool->count--;

        pthread_mutex_unlock(&(pool->lock)); // Release lock as task is dequeued

        // Execute the task (call handle_client with the client socket)
        // We need to pass a pointer to the client_socket integer, as handle_client expects void*
        int *sock_ptr = malloc(sizeof(int));
        if (sock_ptr == NULL) {
            perror("Failed to allocate memory for socket descriptor in worker");
            close(task.client_socket); // Close the socket if we can't process it
            continue; // Try to get the next task
        }
        *sock_ptr = task.client_socket;
        handle_client(sock_ptr); // The handle_client function will free sock_ptr
    }
    // This part should ideally not be reached
    return NULL;
}

// Creates and initializes the thread pool
threadpool_t *threadpool_create(int num_threads, int max_queue_size) {
    threadpool_t *pool;
    int i;

    if (num_threads <= 0 || max_queue_size <= 0) {
        fprintf(stderr, "Invalid thread pool parameters: num_threads=%d, max_queue_size=%d. Must be positive.\n", num_threads, max_queue_size);
        return NULL;
    }

    pool = (threadpool_t *)malloc(sizeof(threadpool_t));
    if (pool == NULL) {
        perror("Failed to allocate threadpool_t structure");
        return NULL;
    }

    // Initialize pool members
    pool->max_threads = num_threads;
    pool->max_queue = max_queue_size;
    pool->head = 0;
    pool->tail = 0;
    pool->count = 0;
    pool->shutdown = 0;
    pool->started = 0;

    // Allocate memory for worker threads and the task queue
    pool->threads = (pthread_t *)malloc(sizeof(pthread_t) * num_threads);
    pool->queue = (task_t *)malloc(sizeof(task_t) * max_queue_size);

    if ((pool->threads == NULL) || (pool->queue == NULL)) {
        perror("Failed to allocate memory for threads or queue");
        free(pool->threads); // Safe to call free on NULL
        free(pool->queue);
        free(pool);
        return NULL;
    }

    // Initialize mutex and condition variable
    if (pthread_mutex_init(&(pool->lock), NULL) != 0 ||
        pthread_cond_init(&(pool->notify), NULL) != 0) {
        perror("Failed to initialize mutex or condition variable");
        free(pool->threads);
        free(pool->queue);
        free(pool);
        return NULL;
    }

    // Create worker threads
    for (i = 0; i < num_threads; i++) {
        if (pthread_create(&(pool->threads[i]), NULL, threadpool_worker, (void *)pool) != 0) {
            perror("Failed to create worker thread");
            // If a thread fails to create, clean up already created threads and resources
            threadpool_destroy(pool, 0); // 0 means don't wait for tasks to finish before destroying
            return NULL;
        }
        pool->started++; // Increment count of successfully started threads
    }

    return pool;
}

// Destroys the thread pool, joining all worker threads and cleaning up resources
void threadpool_destroy(threadpool_t *pool, int graceful_shutdown) {
    int i;

    if (pool == NULL) {
        return;
    }

    // Acquire lock, set shutdown flag, and broadcast to wake up all waiting threads
    pthread_mutex_lock(&(pool->lock));
    pool->shutdown = 1; // Signal threads to shut down
    pthread_mutex_unlock(&(pool->lock));

    pthread_cond_broadcast(&(pool->notify)); // Wake up all waiting threads

    // Join all worker threads (wait for them to finish their current task and exit)
    for (i = 0; i < pool->started; i++) {
        pthread_join(pool->threads[i], NULL);
    }

    // Destroy synchronization primitives
    pthread_mutex_destroy(&(pool->lock));
    pthread_cond_destroy(&(pool->notify));

    // Free allocated memory
    free(pool->threads);
    free(pool->queue);
    free(pool);
    printf("Thread pool destroyed.\n");
}

// Adds a new task (client socket) to the thread pool queue
int threadpool_add_task(threadpool_t *pool, int client_socket) {
    pthread_mutex_lock(&(pool->lock)); // Acquire lock to access the queue

    // Check if the pool is shutting down
    if (pool->shutdown) {
        pthread_mutex_unlock(&(pool->lock));
        fprintf(stderr, "Cannot add task, thread pool is shutting down.\n");
        return -1; // Pool is shutting down
    }

    // Check if the queue is full
    if (pool->count == pool->max_queue) {
        // Queue is full, return an error. A real-world pool might block here
        // or use a condition variable to wait for space to become available.
        pthread_mutex_unlock(&(pool->lock));
        fprintf(stderr, "Task queue is full. Dropping connection for socket %d.\n", client_socket);
        return -2; // Queue full
    }

    // Add task to the circular queue
    pool->queue[pool->tail].client_socket = client_socket;
    pool->tail = (pool->tail + 1) % pool->max_queue;
    pool->count++;

    pthread_cond_signal(&(pool->notify)); // Signal one worker thread that a new task is available

    pthread_mutex_unlock(&(pool->lock)); // Release lock
    return 0;
}

// --- Main Server Function ---

int main() {
    int server_fd, new_socket;
    struct sockaddr_in address;
    int addrlen = sizeof(address);
    threadpool_t *pool = NULL;

    // 1. Create server socket
    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd == 0) {
        perror("Socket failed");
        exit(EXIT_FAILURE);
    }

    // Set socket options to reuse address (useful for rapid restarts)
    int opt = 1;
    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt))) {
        perror("setsockopt failed");
        close(server_fd);
        exit(EXIT_FAILURE);
    }

    address.sin_family = AF_INET;         // IPv4
    address.sin_addr.s_addr = INADDR_ANY; // Listen on all available network interfaces
    address.sin_port = htons(PORT);       // Convert port number to network byte order

    // 2. Bind the socket to the specified IP and port
    if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) < 0) {
        perror("Bind failed");
        close(server_fd);
        exit(EXIT_FAILURE);
    }

    // 3. Listen for incoming connections
    if (listen(server_fd, 5) < 0) { // 5 is the backlog queue size (max pending connections)
        perror("Listen failed");
        close(server_fd);
        exit(EXIT_FAILURE);
    }

    printf("Server listening on port %d...\n", PORT);

    // 4. Create the thread pool
    pool = threadpool_create(THREAD_POOL_SIZE, TASK_QUEUE_SIZE);
    if (pool == NULL) {
        fprintf(stderr, "Failed to create thread pool. Exiting server.\n");
        close(server_fd);
        exit(EXIT_FAILURE);
    }
    printf("Thread pool created with %d threads and queue size %d.\n", THREAD_POOL_SIZE, TASK_QUEUE_SIZE);

    // 5. Main server loop: accept new connections and add them to the thread pool
    while (1) {
        new_socket = accept(server_fd, (struct sockaddr *)&address, (socklen_t*)&addrlen);
        if (new_socket < 0) {
            perror("Accept failed");
            // In a real server, you might add a short sleep here to prevent a busy-wait loop
            // on continuous accept errors.
            continue; // Continue to try accepting new connections
        }

        printf("New client connected! IP: %s, Port: %d. Socket FD: %d\n", inet_ntoa(address.sin_addr), ntohs(address.sin_port), new_socket);

        // Add the new client socket to the thread pool's task queue
        if (threadpool_add_task(pool, new_socket) != 0) {
            // If adding the task fails (e.g., queue is full), close the socket immediately
            fprintf(stderr, "Failed to add client socket %d to thread pool. Closing connection.\n", new_socket);
            close(new_socket);
        }
    }

    // This part of the code is typically not reached in a perpetually running server,
    // unless a signal handler is implemented to gracefully shut down the server.
    threadpool_destroy(pool, 1); // Clean up the thread pool gracefully
    close(server_fd); // Close the server listening socket

    return 0;
}