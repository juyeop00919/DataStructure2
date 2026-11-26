#define _CRT_SECURE_NO_WARNINGS
#include "student_search.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void trim_newline(char* s) {
    size_t len = strlen(s);
    while (len > 0 && (s[len - 1] == '\n' || s[len - 1] == '\r')) {
        s[len - 1] = '\0';
        len--;
    }
}

static void run_comparison_experiment(const Student* original, const Student* sorted, int n, long long quick_sort_comparisons) {
    const int k_list[] = { 1, 5, 10, 15, 20, 25, 30, 50, 100, 200, 500, 1000 };
    const int num_k = (int)(sizeof(k_list) / sizeof(k_list[0]));
    const int max_k = k_list[num_k - 1];

    char** queries = generate_query_list(original, n, max_k, 20261126u);
    if (queries == NULL) {
        fprintf(stderr, "Failed to generate query list.\n");
        return;
    }

    int seq_indices[MAX_MATCHES];
    int bin_indices[MAX_MATCHES];

    printf("\nComparison Results\n\n");
    printf("%-8s %-15s %-15s %-15s\n", "K", "Sequential", "Quick + Binary", "Binary Only");
    printf("--------------------------------------------------------\n");

    long long seq_total = 0;
    long long bin_search_total = 0;
    int all_matched = 1;
    int crossover_k = -1;
    long long crossover_seq = 0;
    long long crossover_bin = 0;
    int next_k_idx = 0;

    for (int q = 0; q < max_k; q++) {
        int s_cnt = sequential_search_students(original, n, queries[q], seq_indices, MAX_MATCHES, &seq_total);
        int b_cnt = binary_search_students(sorted, n, queries[q], bin_indices, MAX_MATCHES, &bin_search_total);

        if (!verify_same_results(original, seq_indices, s_cnt, sorted, bin_indices, b_cnt, MAX_MATCHES)) {
            all_matched = 0;
        }

        long long bin_total = quick_sort_comparisons + bin_search_total;
        int current_k = q + 1;

        if (crossover_k == -1 && bin_total < seq_total) {
            crossover_k = current_k;
            crossover_seq = seq_total;
            crossover_bin = bin_total;
        }

        if (next_k_idx < num_k && current_k == k_list[next_k_idx]) {
            printf("%-8d %-15lld %-15lld %-15lld\n", current_k, seq_total, bin_total, bin_search_total);
            next_k_idx++;
        }
    }

    printf("--------------------------------------------------------\n");
    printf("All %d Searches Verified : %s\n", max_k, all_matched ? "MATCHED" : "MISMATCHED");
    if (crossover_k != -1) {
        printf("Crossover Point          : K = %d (Sequential=%lld, Quick+Binary=%lld)\n\n",
            crossover_k, crossover_seq, crossover_bin);
    }
    else {
        printf("Crossover Point          : Not reached within K = %d\n\n", max_k);
    }

    free_query_list(queries, max_k);
}

int main(int argc, char* argv[]) {
    const char* filename = (argc >= 2) ? argv[1] : "dataset_id_ascending (1).csv";
    Student* original = NULL;
    int n = load_students_csv(filename, &original);

    if (n < 0 && argc < 2) {
        filename = "dataset_id_ascending.csv";
        n = load_students_csv(filename, &original);
    }

    if (n <= 0) {
        fprintf(stderr, "Failed to load CSV file: %s\n", filename);
        return 1;
    }

    Student* sorted = (Student*)malloc((size_t)n * sizeof(Student));
    if (sorted == NULL) {
        free(original);
        fprintf(stderr, "Memory allocation failed.\n");
        return 1;
    }
    memcpy(sorted, original, (size_t)n * sizeof(Student));

    long long quick_sort_comparisons = 0;
    quick_sort_students(sorted, n, &quick_sort_comparisons);

    printf("Loaded Students        : %d\n", n);
    printf("Quick Sort Comparisons : %lld\n\n", quick_sort_comparisons);

    int seq_indices[MAX_MATCHES];
    int bin_indices[MAX_MATCHES];
    char menu_buf[32];
    char input_name[MAX_NAME_LEN];

    for (;;) {
        printf("=== Menu ===\n");
        printf("1. Search Student by Name\n");
        printf("2. Run K Comparison Experiment\n");
        printf("0. Exit\n");
        printf("Select: ");

        if (fgets(menu_buf, sizeof(menu_buf), stdin) == NULL) {
            break;
        }
        trim_newline(menu_buf);

        if (strcmp(menu_buf, "0") == 0) {
            break;
        }
        else if (strcmp(menu_buf, "1") == 0) {
            printf("Enter student name: ");
            if (fgets(input_name, sizeof(input_name), stdin) == NULL) {
                break;
            }
            trim_newline(input_name);
            if (input_name[0] == '\0') {
                printf("Empty name.\n\n");
                continue;
            }

            long long s_cmp = 0;
            long long b_cmp = 0;
            int s_cnt = sequential_search_students(original, n, input_name, seq_indices, MAX_MATCHES, &s_cmp);
            int b_cnt = binary_search_students(sorted, n, input_name, bin_indices, MAX_MATCHES, &b_cmp);

            printf("\n");
            print_search_results(sorted, bin_indices, b_cnt, MAX_MATCHES, input_name);
            printf("Result Match : %s\n",
                verify_same_results(original, seq_indices, s_cnt, sorted, bin_indices, b_cnt, MAX_MATCHES) ? "MATCHED" : "MISMATCHED");
            printf("Sequential   : %lld comparisons\n", s_cmp);
            printf("Binary Only  : %lld comparisons\n\n", b_cmp);
        }
        else if (strcmp(menu_buf, "2") == 0) {
            run_comparison_experiment(original, sorted, n, quick_sort_comparisons);
        }
        else {
            printf("Invalid selection.\n\n");
        }
    }

    free(sorted);
    free(original);
    return 0;
}