#define _CRT_SECURE_NO_WARNINGS
#include "student_search.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int compare_names(const char* a, const char* b, long long* comparisons) {
    if (comparisons != NULL) {
        (*comparisons)++;
    }
    return strcmp(a, b);
}

static void swap_student(Student* a, Student* b) {
    Student tmp = *a;
    *a = *b;
    *b = tmp;
}

static void strip_newline(char* s) {
    size_t len = strlen(s);
    while (len > 0 && (s[len - 1] == '\n' || s[len - 1] == '\r')) {
        s[len - 1] = '\0';
        len--;
    }
}

int load_students_csv(const char* filename, Student** out_students) {
    FILE* fp = fopen(filename, "r");
    if (fp == NULL) {
        return -1;
    }

    int capacity = 1024;
    int count = 0;
    Student* students = (Student*)malloc((size_t)capacity * sizeof(Student));
    if (students == NULL) {
        fclose(fp);
        return -1;
    }

    char line[MAX_LINE_LEN];
    if (fgets(line, sizeof(line), fp) == NULL) {
        free(students);
        fclose(fp);
        return 0;
    }

    while (fgets(line, sizeof(line), fp) != NULL) {
        char* ptr = line;
        if ((unsigned char)ptr[0] == 0xEF &&
            (unsigned char)ptr[1] == 0xBB &&
            (unsigned char)ptr[2] == 0xBF) {
            ptr += 3;
        }
        strip_newline(ptr);
        if (ptr[0] == '\0') {
            continue;
        }

        Student s;
        if (sscanf(ptr, "%d,%63[^,],%c,%d,%d,%d",
            &s.id, s.name, &s.gender,
            &s.korean, &s.english, &s.math) == 6) {
            s.total = s.korean + s.english + s.math;

            if (count >= capacity) {
                capacity *= 2;
                Student* resized = (Student*)realloc(students, (size_t)capacity * sizeof(Student));
                if (resized == NULL) {
                    free(students);
                    fclose(fp);
                    return -1;
                }
                students = resized;
            }
            students[count++] = s;
        }
    }

    fclose(fp);
    *out_students = students;
    return count;
}

static void quick_sort_recursive(Student* arr, int low, int high, long long* comparisons) {
    while (low < high) {
        if (high - low == 1) {
            if (compare_names(arr[high].name, arr[low].name, comparisons) < 0) {
                swap_student(&arr[low], &arr[high]);
            }
            return;
        }

        int mid = low + (high - low) / 2;
        if (compare_names(arr[mid].name, arr[low].name, comparisons) < 0) {
            swap_student(&arr[low], &arr[mid]);
        }
        if (compare_names(arr[high].name, arr[low].name, comparisons) < 0) {
            swap_student(&arr[low], &arr[high]);
        }
        if (compare_names(arr[high].name, arr[mid].name, comparisons) < 0) {
            swap_student(&arr[mid], &arr[high]);
        }

        char pivot[MAX_NAME_LEN];
        strcpy(pivot, arr[mid].name);

        int i = low - 1;
        int j = high + 1;

        for (;;) {
            do {
                i++;
            } while (compare_names(arr[i].name, pivot, comparisons) < 0);

            do {
                j--;
            } while (compare_names(arr[j].name, pivot, comparisons) > 0);

            if (i >= j) {
                break;
            }
            swap_student(&arr[i], &arr[j]);
        }

        if (j - low < high - j) {
            quick_sort_recursive(arr, low, j, comparisons);
            low = j + 1;
        }
        else {
            quick_sort_recursive(arr, j + 1, high, comparisons);
            high = j;
        }
    }
}

void quick_sort_students(Student* arr, int n, long long* comparisons) {
    if (n <= 1) {
        return;
    }
    quick_sort_recursive(arr, 0, n - 1, comparisons);
}

int sequential_search_students(const Student* arr, int n, const char* target, int* result_indices, int max_results, long long* comparisons) {
    int count = 0;
    for (int i = 0; i < n; i++) {
        if (compare_names(arr[i].name, target, comparisons) == 0) {
            if (result_indices != NULL && count < max_results) {
                result_indices[count] = i;
            }
            count++;
        }
    }
    return count;
}

int binary_search_students(const Student* arr, int n, const char* target, int* result_indices, int max_results, long long* comparisons) {
    int low = 0;
    int high = n - 1;
    int found = -1;

    while (low <= high) {
        int mid = low + (high - low) / 2;
        int cmp = compare_names(arr[mid].name, target, comparisons);
        if (cmp == 0) {
            found = mid;
            break;
        }
        else if (cmp < 0) {
            low = mid + 1;
        }
        else {
            high = mid - 1;
        }
    }

    if (found == -1) {
        return 0;
    }

    int left = found;
    while (left - 1 >= 0 && compare_names(arr[left - 1].name, target, comparisons) == 0) {
        left--;
    }

    int right = found;
    while (right + 1 < n && compare_names(arr[right + 1].name, target, comparisons) == 0) {
        right++;
    }

    int count = 0;
    for (int i = left; i <= right; i++) {
        if (result_indices != NULL && count < max_results) {
            result_indices[count] = i;
        }
        count++;
    }
    return count;
}

static int compare_ints(const void* a, const void* b) {
    int x = *(const int*)a;
    int y = *(const int*)b;
    if (x < y) return -1;
    if (x > y) return 1;
    return 0;
}

int verify_same_results(const Student* seq_arr, const int* seq_idx, int seq_cnt, const Student* bin_arr, const int* bin_idx, int bin_cnt, int max_results) {
    if (seq_cnt != bin_cnt) {
        return 0;
    }
    if (seq_cnt == 0) {
        return 1;
    }

    int check_cnt = (seq_cnt < max_results) ? seq_cnt : max_results;
    int* seq_ids = (int*)malloc((size_t)check_cnt * sizeof(int));
    int* bin_ids = (int*)malloc((size_t)check_cnt * sizeof(int));
    if (seq_ids == NULL || bin_ids == NULL) {
        free(seq_ids);
        free(bin_ids);
        return 0;
    }

    for (int i = 0; i < check_cnt; i++) {
        seq_ids[i] = seq_arr[seq_idx[i]].id;
        bin_ids[i] = bin_arr[bin_idx[i]].id;
    }

    qsort(seq_ids, (size_t)check_cnt, sizeof(int), compare_ints);
    qsort(bin_ids, (size_t)check_cnt, sizeof(int), compare_ints);

    int same = 1;
    for (int i = 0; i < check_cnt; i++) {
        if (seq_ids[i] != bin_ids[i]) {
            same = 0;
            break;
        }
    }

    free(seq_ids);
    free(bin_ids);
    return same;
}

void print_search_results(const Student* arr, const int* indices, int count, int max_results, const char* target) {
    printf("Search Result (Target: %s, Found: %d)\n", target, count);
    if (count == 0) {
        printf("No matching student found.\n\n");
        return;
    }

    int display_cnt = (count < max_results) ? count : max_results;
    int* sorted_idx = (int*)malloc((size_t)display_cnt * sizeof(int));
    if (sorted_idx == NULL) {
        return;
    }
    for (int i = 0; i < display_cnt; i++) {
        sorted_idx[i] = indices[i];
    }
    for (int i = 0; i < display_cnt - 1; i++) {
        for (int j = i + 1; j < display_cnt; j++) {
            if (arr[sorted_idx[i]].id > arr[sorted_idx[j]].id) {
                int tmp = sorted_idx[i];
                sorted_idx[i] = sorted_idx[j];
                sorted_idx[j] = tmp;
            }
        }
    }

    for (int i = 0; i < display_cnt; i++) {
        const Student* s = &arr[sorted_idx[i]];
        printf("ID      : %d\n", s->id);
        printf("Name    : %s\n", s->name);
        printf("Korean  : %d\n", s->korean);
        printf("English : %d\n", s->english);
        printf("Math    : %d\n", s->math);
        printf("Total   : %d\n", s->total);
        if (i < display_cnt - 1) {
            printf("------------------------------\n");
        }
    }
    printf("\n");
    free(sorted_idx);
}

static unsigned int next_lcg(unsigned int* state) {
    *state = (*state) * 1664525u + 1013904223u;
    return *state;
}

char** generate_query_list(const Student* arr, int n, int max_k, unsigned int seed) {
    char** queries = (char**)malloc((size_t)max_k * sizeof(char*));
    if (queries == NULL) {
        return NULL;
    }

    unsigned int state = seed;
    for (int i = 0; i < max_k; i++) {
        queries[i] = (char*)malloc(MAX_NAME_LEN * sizeof(char));
        if (queries[i] == NULL) {
            for (int j = 0; j < i; j++) {
                free(queries[j]);
            }
            free(queries);
            return NULL;
        }

        if (i % 5 == 4) {
            snprintf(queries[i], MAX_NAME_LEN, "NonExistent_%04d", i + 1);
        }
        else {
            int idx = (int)(next_lcg(&state) % (unsigned int)n);
            strncpy(queries[i], arr[idx].name, MAX_NAME_LEN - 1);
            queries[i][MAX_NAME_LEN - 1] = '\0';
        }
    }
    return queries;
}

void free_query_list(char** queries, int max_k) {
    if (queries == NULL) {
        return;
    }
    for (int i = 0; i < max_k; i++) {
        free(queries[i]);
    }
    free(queries);
}