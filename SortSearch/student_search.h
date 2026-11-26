#ifndef STUDENT_SEARCH_H
#define STUDENT_SEARCH_H

#define MAX_NAME_LEN 64
#define MAX_LINE_LEN 256
#define MAX_MATCHES 1024

typedef struct {
    int id;
    char name[MAX_NAME_LEN];
    char gender;
    int korean;
    int english;
    int math;
    int total;
} Student;

int load_students_csv(const char* filename, Student** out_students);
void quick_sort_students(Student* arr, int n, long long* comparisons);
int sequential_search_students(const Student* arr, int n, const char* target, int* result_indices, int max_results, long long* comparisons);
int binary_search_students(const Student* arr, int n, const char* target, int* result_indices, int max_results, long long* comparisons);
int verify_same_results(const Student* seq_arr, const int* seq_idx, int seq_cnt, const Student* bin_arr, const int* bin_idx, int bin_cnt, int max_results);
void print_search_results(const Student* arr, const int* indices, int count, int max_results, const char* target);
char** generate_query_list(const Student* arr, int n, int max_k, unsigned int seed);
void free_query_list(char** queries, int max_k);

#endif