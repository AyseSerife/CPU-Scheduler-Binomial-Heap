//150123061 Ayşe Şerife SEVER --- Project 2
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>

int e_max; // global variable for maximum execution time
double current_time = 0; // global variable for current time in simulation
double context_switch_delay = 0.1; // global variable for context switch time
int quantum_num = 10; // global variable for quantum time
typedef struct process
{
    char ID[5];
    int original_ei;
    int remaining_ei;
    int tarr;
    double priority; // priority = c(ei)*remaining_ei 
    double waiting_time;
    double last_queue_entry_time;
} process_node;

typedef struct BTnode // binomial tree node
{
    int degree;
    process_node data;
    struct BTnode *parent;
    struct BTnode *child;
    struct BTnode *sibling;
} BTnode;

typedef struct BinomialHeap
{
    BTnode *head;
} BinomialHeap;

typedef struct LinkedList 
{
    process_node *data;
    struct LinkedList *next;
} LinkedList;

//function prototypes
BTnode* BH_Delete_Min(BinomialHeap *H);
BTnode* BH_Find_Min(BinomialHeap *Head);
BTnode* merge_root_lists(BTnode *h1, BTnode *h2);
BTnode* new_BTnode(char ID[], int ei, int tarr);
BTnode* reverse_children(BTnode *child_head);
BinomialHeap* BH_Create();
BinomialHeap* BH_Insert(BinomialHeap *H1, BTnode *x);
BinomialHeap* BH_Merge(BinomialHeap *h1, BinomialHeap *h2);
double calculate_priority(double emax, double original_ei, double remaining_ei, int is_first);
int append(LinkedList **head, process_node *data);
int is_higher_priority(BTnode *a, BTnode *b);
int min(int a, int b);
LinkedList* copy_list(LinkedList *head);
process_node* create_process(char ID[], int ei, int tarr);
void get_BT_k(BTnode *y, BTnode *z);
void print_heap_to_file(FILE *f, BTnode *node);

int main(){
    double AWT[10];
    FILE *file = fopen("input.txt","r"); // 1-> ID | 2-> ei execution time | 3-> tarr arrival time

    if(file == NULL)
    {
        printf("File openning eror!");
        exit(1);
    }

    char temp_ID[5];
    int temp_ei, temp_tarr; // temporary variables for reading file
    e_max = 0;
    LinkedList *process_list = NULL;
    int process_count = 0;

    while(fscanf(file,"%s %d %d", temp_ID, &temp_ei, &temp_tarr) == 3)
    {
        process_node *new_process = create_process(temp_ID, temp_ei, temp_tarr); // create new process node with read data
        if(temp_ei > e_max) { // find maximum execution time
            e_max = temp_ei;
        }
        append(&process_list, new_process);
        process_count++;
    }
    fclose(file);

    for (int q = 1; q <= quantum_num; q++){ // quantum values from 1 to quantum_num
        //genererate output file for each quantum value
        char file_name[20]; // output file name
        snprintf(file_name, sizeof(file_name), "output_%d.txt", q); // create file name with quantum value
        FILE *output_file = fopen(file_name, "w");
        if (output_file == NULL) {
            printf("Error opening output file!\n");
            return 1;
        }
        fprintf(output_file, "%-8s %-8s %s\n", "Time", "CPU", "Heap Content {ID: Priority}");
        fprintf(output_file, "------------------------------------------------\n");

        int completed_processes = 0;
        BinomialHeap *process_heap = BH_Create();
        BTnode *CPU_process = NULL; // currently running process on the CPU_process
        current_time = 0;
        LinkedList *current_index = copy_list(process_list); // kopyalanan liste üzerinde işlem yapılacak

        double awt = 0;
        int slice_time = 0;

        while (completed_processes < process_count) // while not all processes are completed 
        {
            // check for arriving processes at current time
            while(current_index != NULL && current_index->data->tarr <= current_time){ // adding arriving processes to the heap - checking tarr
                BTnode *new_node = new_BTnode(current_index->data->ID, current_index->data->original_ei, current_index->data->tarr);
                new_node->data.priority = calculate_priority(e_max, new_node->data.original_ei, new_node->data.remaining_ei,1); // 1 for first insertion
                new_node->data.last_queue_entry_time = current_index->data->tarr;
                process_heap = BH_Insert(process_heap, new_node);// add into the heap    
                current_index = current_index->next; // for iteration
            }
            
            if(CPU_process == NULL){ // cpu empty 
                if(process_heap->head == NULL){
                    if (current_index != NULL){ // if there are still processes to arrive
                        fprintf(output_file, "%.1f\t\tIDLE\tEMPTY\n", current_time); // log idle state
                        current_time += 1.0;
                    }else{
                        break; // all processes are done
                    }
                    continue; // go to next iteration of while
                }

                BTnode *removed_node = BH_Delete_Min(process_heap); // get the min node
                CPU_process = removed_node; // cpu is now running this process
                CPU_process->data.waiting_time += (current_time - CPU_process->data.last_queue_entry_time); // update waiting time

                slice_time = min(q, CPU_process->data.remaining_ei);
                
                for(int t = 0; t < slice_time; t++) { // for each time unit in the quantum or remaining execution time
                    fprintf(output_file, "%-8.1f %-8s ", current_time, CPU_process->data.ID); // log current time and CPU process ID
                    
                    if(process_heap->head == NULL) {
                        fprintf(output_file, "EMPTY");
                    } else { // print heap content
                        BTnode *temp_scanner = process_heap->head;
                        while(temp_scanner != NULL) {
                             fprintf(output_file, "{%s: %.2f} ", temp_scanner->data.ID, temp_scanner->data.priority);
                             print_heap_to_file(output_file, temp_scanner->child);
                             temp_scanner = temp_scanner->sibling;
                        }
                    }
                    fprintf(output_file, "\n");
                    // Simulate one time unit of CPU processing
                    current_time += 1.0;
                    CPU_process->data.remaining_ei--;

                    // Check for newly arriving processes during this time unit for adding the file
                    while(current_index != NULL && (double)current_index->data->tarr <= current_time){
                        BTnode *new_node = new_BTnode(current_index->data->ID, current_index->data->original_ei, current_index->data->tarr);
                        new_node->data.priority = calculate_priority(e_max, new_node->data.original_ei, new_node->data.remaining_ei, 1);
                        new_node->data.last_queue_entry_time = (double)current_index->data->tarr;
                        process_heap = BH_Insert(process_heap, new_node);    
                        current_index = current_index->next;
                    }
                }

                if(CPU_process->data.remaining_ei <= 0){ // process completed
                    current_time += context_switch_delay; // adding context switch delay 

                    awt += CPU_process->data.waiting_time;
                    free(CPU_process); // free memory of completed process
                    completed_processes++;
                    CPU_process = NULL;
                }else{ // process preempted
                    if(process_heap->head != NULL) { // if there are processes in the heap
                        current_time += context_switch_delay; // adding context switch delay
                    }
                    CPU_process->data.tarr = current_time;
                    CPU_process->data.last_queue_entry_time = current_time;
                    CPU_process->data.priority = calculate_priority(e_max, CPU_process->data.original_ei, CPU_process->data.remaining_ei, 0); // 0 for re-insertion
                    
                    CPU_process->degree = 0;      // Reset degree
                    CPU_process->child = NULL;    // Reset child
                    CPU_process->sibling = NULL;  // Reset sibling
                    CPU_process->parent = NULL;   // Reset parent

                    process_heap = BH_Insert(process_heap, CPU_process); // re-insert into heap
                    CPU_process = NULL; // CPU is now free
                }
            }
        }
        if (process_count > 0) // calculate average waiting time
            AWT[q-1] = awt / process_count;
        else 
            AWT[q-1] = 0; // avoid division by zero

        while(current_index != NULL) { // free copied linked list
            LinkedList *temp = current_index;
            current_index = current_index->next;
            free(temp->data);
            free(temp);
        }
        fclose(output_file);
    } // end of quantum loop
    // find best quantum value based on minimum AWT
    double min_awt = 9999999;
    int awt_index_count = 0;
    int best_q[quantum_num];

    for (int i = 0; i < quantum_num; i++){ // find min awt
        if(AWT[i] < min_awt){
            min_awt = AWT[i]; // new min found
            awt_index_count = 0; // reset count
            best_q[awt_index_count] = i + 1; // q values start from 1
            awt_index_count++;
        }else if (min_awt == AWT[i]){ // same min value found
            best_q[awt_index_count] = i + 1; // q values start from 1
            awt_index_count++;
        }
    }

   if (awt_index_count >= 1){ // read and print best quantum file(s) according to min awt
        for (int i = 0; i < awt_index_count; i++){ // for each best quantum value
            printf("\n--- Best Quantum Value Found: q = %d (AWT: %.2f) ---\n", best_q[i], min_awt);

            char fname[20];
            snprintf(fname, sizeof(fname), "output_%d.txt", best_q[i]); 
            FILE *best_file = fopen(fname, "r"); // open best quantum file
            
            if (best_file) {
                char ch;
                // read and print file content to console char by char
                while ((ch = fgetc(best_file)) != EOF) {
                    putchar(ch);
                }
                fclose(best_file);
            }
        } 
    }
    
    for (int i = 1; i <= quantum_num; i++) {
        char fname_to_delete[20];
        snprintf(fname_to_delete, sizeof(fname_to_delete), "output_%d.txt", i);

        if (remove(fname_to_delete) != 0) {
            printf("Warning: Could not delete %s\n", fname_to_delete);
        }
    }
    return 0;
}

process_node *create_process(char ID[], int ei, int tarr){
    process_node *new_process = (process_node*)malloc(sizeof(process_node));
    if(new_process == NULL)
    {
        printf("Memory allocation error!");
        exit(1);
    }
    strcpy(new_process->ID, ID);
    new_process->original_ei = ei;
    new_process->remaining_ei = ei;
    new_process->tarr = tarr;
    new_process->priority = 0;
    new_process->waiting_time = 0;
    return new_process;
}

double calculate_priority(double emax, double original_ei, double remaining_ei, int is_first){
    if(!is_first){
        double exponent = pow( ((2.0 * original_ei) / (3.0 * emax)), 3.0 );
        double result = remaining_ei * (1.0 / exp(-exponent));
        return result;
    }
    else{
        return (double)original_ei;
    }
}
int min(int a, int b){
    return (a < b) ? a : b;
} 

//linked list functions
int append(LinkedList**head, process_node *data) {
    LinkedList *new_node = (LinkedList*)malloc(sizeof(LinkedList));
    if (new_node == NULL) {
        printf("Memory allocation error!");
        exit(1);
    }
    new_node->data = data;
    new_node->next = NULL;

    if (*head == NULL) {
        *head = new_node;
    } else {
        LinkedList *current = *head;
        while (current->next != NULL) {
            current = current->next;
        }
        current->next = new_node;
    }
    return 1;
}

LinkedList *copy_list(LinkedList *head) {
    if (head == NULL) {
        return NULL;
    }
    LinkedList *new_head = NULL;
    LinkedList *current = head;
    while (current != NULL) {
        process_node *new_data = (process_node *)malloc(sizeof(process_node));
        if (new_data == NULL) {
            printf("Memory allocation error!");
            exit(1);
        }
        *new_data = *(current->data); // copy data
        append(&new_head, new_data);
        current = current->next;
    }
    return new_head;
}

void print_heap_to_file(FILE *f, BTnode *node) { // Pre-order traversal to print heap
    if (node == NULL) return;
    
    fprintf(f, "{%s: %.2f} ", node->data.ID, node->data.priority);
    print_heap_to_file(f, node->child);
    print_heap_to_file(f, node->sibling);
}

//----------------Binomial Tree Functions---------------
BTnode* new_BTnode(char ID[], int ei, int tarr){
    BTnode* new_node = (BTnode*)malloc(sizeof(BTnode));
    if (new_node == NULL)
    {
        printf("Memory allocation error!");
        exit(1);
    }
    process_node *process = create_process(ID, ei, tarr);
    new_node->data = *process;
    new_node->parent = NULL;
    new_node->child = NULL;
    new_node->sibling = NULL;
    new_node->degree = 0;
    return new_node;
}

BinomialHeap *BH_Create(){
    BinomialHeap *new_heap = (BinomialHeap*)malloc(sizeof(BinomialHeap));
    if(new_heap == NULL)
    {
        printf("Memory allocation error!");
        exit(1);
    }
    new_heap->head = NULL;
    return new_heap;
}

BTnode *BH_Find_Min(BinomialHeap *Head){
    if (Head->head == NULL) return NULL;
    BTnode *min_node = Head->head;
    BTnode *x = Head->head->sibling;
    while (x != NULL){
        if (is_higher_priority(x, min_node)){ // x is higher priority
            min_node = x;
        }
        x = x->sibling;
    }
    return min_node;
}

void get_BT_k(BTnode *y, BTnode *z){ // y = k degree olan tree root, z = k degree olan tree root sonunda z = k+1 degree olan tree root 
    if(y->degree != z->degree) // y and z must have same degree
        return;
    y->parent = z;
    y->sibling = z->child;
    z->child = y;
    z->degree++;
}

BTnode *merge_root_lists(BTnode *h1, BTnode *h2) {
    if (h1 == NULL) return h2;
    if (h2 == NULL) return h1;

    BTnode *head = NULL;
    if (h1->degree <= h2->degree) {
        head = h1;
        h1 = h1->sibling;
    } else {
        head = h2;
        h2 = h2->sibling;
    }

    BTnode *curr = head;
    while (h1 != NULL && h2 != NULL) {
        if (h1->degree <= h2->degree) {
            curr->sibling = h1;
            h1 = h1->sibling;
        } else {
            curr->sibling = h2;
            h2 = h2->sibling;
        }
        curr = curr->sibling;
    }
    curr->sibling = (h1 != NULL) ? h1 : h2;
    return head;
}

BinomialHeap *BH_Merge(BinomialHeap *h1, BinomialHeap *h2){
    BinomialHeap *new_heap = BH_Create();
    new_heap->head = merge_root_lists(h1->head, h2->head);

    if (new_heap->head == NULL)
        return new_heap;
    BTnode *prev_x = NULL;
    BTnode *x = new_heap->head;
    BTnode *next_x = x->sibling;

    while (next_x != NULL)
    {
        if(next_x->degree != x->degree || (next_x->sibling != NULL && next_x->sibling->degree == x->degree))
        {
            prev_x = x;
            x = next_x;
        }
        else
        {
            if (is_higher_priority(x, next_x))// x is higher priority
            {
                x->sibling = next_x->sibling;
                get_BT_k(next_x, x); // add next_x as child of x
            }else{  // next_x is higher priority
                if(prev_x == NULL)
                    new_heap->head = next_x;
                else
                    prev_x->sibling = next_x;

                get_BT_k(x, next_x); // add x as child of next_x
                x = next_x;
            }
        }
        next_x = x->sibling; // go to next sibling
    }
    return new_heap;
}

BinomialHeap *BH_Insert(BinomialHeap *H1, BTnode *x){
    BinomialHeap *H2 = BH_Create();
    H2->head = x;
    return BH_Merge(H1, H2);
}

BTnode* reverse_children(BTnode *child_head) {
    BTnode *prev = NULL;
    BTnode *cur  = child_head;
    while (cur != NULL) {
        BTnode *next = cur->sibling;
        cur->sibling = prev;
        cur->parent  = NULL;   
        prev = cur;
        cur = next;
    }
    return prev; // new head of reversed list
}

BTnode *BH_Delete_Min(BinomialHeap *H){
    if (H == NULL || H->head == NULL) return NULL;

    BTnode *min_prev = NULL;
    BTnode *min_node = H->head;

    BTnode *prev = NULL;
    BTnode *cur  = H->head;
    
    while (cur != NULL) {
       if (is_higher_priority(cur, min_node)) { // is cur higher priority than min_node?
            min_node = cur;
            min_prev = prev;
        }
        prev = cur;
        cur = cur->sibling;
    }

    if (min_prev == NULL) {
        H->head = min_node->sibling;
    } else {
        min_prev->sibling = min_node->sibling;
    }
    BTnode *child_list = reverse_children(min_node->child);

    BinomialHeap *H2 = BH_Create();
    H2->head = child_list;

    BinomialHeap *newH = BH_Merge(H, H2);
    H->head = newH->head; // change original heap's head
    
    free(H2); 
    free(newH);          
               
    return min_node; // return the removed min node
}
int is_higher_priority(BTnode *a, BTnode *b) {
    if (a->data.priority < b->data.priority) return 1; 
    if (a->data.priority > b->data.priority) return 0; 
    // If priorities are equal, compare tarr
    return a->data.tarr < b->data.tarr;
}
