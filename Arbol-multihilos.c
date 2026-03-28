/*
Autores: 
    Aranda Marron Fernando 
    Nieto Montes Aldo 
    Cote Martinez Axel Fabian 
    Sosa Cibrian Sebastian 
Curso: Sistemas Operativos
Fecha de elaboracion: 15/03/2026
Descripcion: Este programa tiene el fin de acomodar un arbol en memoria y hacer una busqueda de nodos a traves de multiples hilos
*/

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <stdbool.h>

#define MAX_NODES 2000 

typedef struct Node {
    int id;
    struct Node** children;
    int num_children;
    int capacity;
} Node;

Node* all_nodes[MAX_NODES] = {NULL}; 
int target_node = -1;
int nodes_visited = 0;
pthread_mutex_t mutex_visited = PTHREAD_MUTEX_INITIALIZER;

// Prototipos
void cleanup_memory();
Node* create_node(int id);
void add_child(Node* parent, Node* child);
void* explore_node(void* arg);

int main() {
    atexit(cleanup_memory);

    all_nodes[0] = create_node(0);

    FILE* file = fopen("arbol.txt", "r");
    if (!file) {
        perror("Error al abrir el archivo 'arbol.txt'");
        exit(EXIT_FAILURE);
    }

    int parent_id;
    int current_node_id = 1;

    while (fscanf(file, "%d", &parent_id) == 1) {
        if (parent_id >= current_node_id || all_nodes[parent_id] == NULL) {
            fprintf(stderr, "Error: Referencia a nodo padre inexistente (%d) para el nodo %d.\n", parent_id, current_node_id);
            current_node_id++;
            continue; 
        }

        all_nodes[current_node_id] = create_node(current_node_id);
        add_child(all_nodes[parent_id], all_nodes[current_node_id]);
        current_node_id++;
    }
    fclose(file);

    printf("Ingrese un numero de nodo a buscar: ");
    if (scanf("%d", &target_node) != 1) {
        fprintf(stderr, "Entrada invalida.\n");
        exit(EXIT_FAILURE);
    }

    pthread_mutex_lock(&mutex_visited);
    nodes_visited++;
    if (target_node == 0) {
        printf("\nNodo %d encontrado en la raiz.\n", target_node);
        printf("Numero de nodos revisados: %d\n", nodes_visited);
        pthread_mutex_unlock(&mutex_visited);
        exit(EXIT_SUCCESS);
    }
    pthread_mutex_unlock(&mutex_visited);

    pthread_t root_thread;
    if (pthread_create(&root_thread, NULL, explore_node, (void*)all_nodes[0]) != 0) {
        perror("Error al crear el hilo principal.");
        exit(EXIT_FAILURE);
    }

    pthread_join(root_thread, NULL);

    printf("\nNo se encontro el nodo %d.\n", target_node);
    printf("Numero de nodos revisados: %d\n", nodes_visited);

    return 0; 
}

void* explore_node(void* arg) {
    Node* current = (Node*)arg; 
    int num_children = current->num_children;

    if (num_children == 0) {
        pthread_exit(NULL);
    }

    pthread_t* threads = malloc(num_children * sizeof(pthread_t));
    if (!threads) {
        perror("Error de memoria.");
        pthread_exit(NULL);
    }
    int threads_created = 0;

    for (int i = 0; i < num_children; i++) {
        Node* child = current->children[i];

        pthread_mutex_lock(&mutex_visited);
        nodes_visited++;
        bool found = (child->id == target_node);
        int visited_copy = nodes_visited; 
        pthread_mutex_unlock(&mutex_visited);

        if (found) {
            printf("\nSe encontro el nodo %d.\n", target_node);
            printf("Numero de nodos revisados: %d\n", visited_copy);
            free(threads); 
            exit(EXIT_SUCCESS); 
        }
    }

    for (int i = 0; i < num_children; i++) {
        Node* child = current->children[i];
        if (child->num_children > 0) { 
            if (pthread_create(&threads[threads_created], NULL, explore_node, (void*)child) == 0) {
                threads_created++;
            }
        }
    }

    for (int i = 0; i < threads_created; i++) {
        pthread_join(threads[i], NULL);
    }

    free(threads);
    pthread_exit(NULL);
}

Node* create_node(int id) {
    Node* new_node = (Node*)malloc(sizeof(Node));

    if(!new_node){
    perror("Error de memoria.");
    exit(EXIT_FAILURE);
    }

    new_node->id = id;
    new_node->num_children = 0;
    new_node->capacity = 2;
    new_node->children = (Node**)malloc(new_node->capacity * sizeof(Node*));
    return new_node;
}

void add_child(Node* parent, Node* child) {
    if (parent->num_children == parent->capacity) {
        parent->capacity *= 2;
        parent->children = (Node**)realloc(parent->children, parent->capacity * sizeof(Node*));
    }
    parent->children[parent->num_children] = child;
    parent->num_children++;
}

void cleanup_memory() {
    for (int i = 0; i < MAX_NODES; i++) {
        if (all_nodes[i] != NULL) {
            free(all_nodes[i]->children);
            free(all_nodes[i]);
        }
    }
}

