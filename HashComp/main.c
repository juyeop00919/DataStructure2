#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define CSV_FILENAME "dataset_id_ascending(100 sampled).csv"
#define MAX_STUDENTS 100
#define SEARCH_ITERATIONS 10000000

typedef struct {
    int id;
    char name[64];
    char gender;
    int korean;
    int english;
    int math;
    int total;
} Student;

typedef struct {
    int occupied;
    Student data;
} Slot;

typedef struct {
    int m;              // 버킷(Bucket) 수
    int s;              // 버킷당 슬롯(Slot) 수
    int capacity;       // 전체 저장 용량 (m * s)
    Slot* slots;        // 선형 배열 형태의 해시 테이블
    int* bucket_counts; // 해시 함수에 의해 각 버킷에 매핑된 키 개수 (키 값 밀도)
    int (*hash_func)(int key, int m);
} HashTable;

/* ==================== 해시 함수 ==================== */

// 1. 제산법 (Division Method)
int hash_division(int key, int m) {
    int r = key % m;
    return (r < 0) ? r + m : r;
}

// 2. 중간 제곱법 (Mid-Square Method)
// 6자리 학번(100141~130973)의 제곱은 11자리 수 -> 정중앙 3자리 추출 후 mod m
int hash_mid_square(int key, int m) {
    unsigned long long sq = (unsigned long long)key * (unsigned long long)key;
    unsigned long long mid = (sq / 10000ULL) % 1000ULL;
    return (int)(mid % (unsigned long long)m);
}

// 3. 폴딩법 (Folding Method - 이동 폴딩)
// 6자리 학번을 3자리씩 두 부분으로 나누어 합산 후 mod m
int hash_folding(int key, int m) {
    int upper = key / 1000;
    int lower = key % 1000;
    return (upper + lower) % m;
}

/* ==================== 해시 테이블 연산 ==================== */

HashTable* create_hash_table(int m, int s, int (*hash_func)(int, int)) {
    HashTable* ht = (HashTable*)malloc(sizeof(HashTable));
    if (!ht) return NULL;

    ht->m = m;
    ht->s = s;
    ht->capacity = m * s;
    ht->slots = (Slot*)calloc((size_t)ht->capacity, sizeof(Slot));
    ht->bucket_counts = (int*)calloc((size_t)m, sizeof(int));
    ht->hash_func = hash_func;

    if (!ht->slots || !ht->bucket_counts) {
        free(ht->slots);
        free(ht->bucket_counts);
        free(ht);
        return NULL;
    }
    return ht;
}

void free_hash_table(HashTable* ht) {
    if (!ht) return;
    free(ht->slots);
    free(ht->bucket_counts);
    free(ht);
}

// 선형 조사법(Linear Probing) 기반 삽입
int insert_hash_table(HashTable* ht, Student st, int* collisions, int* probe_len) {
    int bucket = ht->hash_func(st.id, ht->m);
    ht->bucket_counts[bucket]++;

    int start_idx = bucket * ht->s;
    for (int step = 0; step < ht->capacity; step++) {
        int idx = (start_idx + step) % ht->capacity;
        if (!ht->slots[idx].occupied) {
            ht->slots[idx].occupied = 1;
            ht->slots[idx].data = st;
            *probe_len = step + 1;
            return 1;
        }
        else {
            (*collisions)++;
        }
    }
    *probe_len = ht->capacity;
    return 0; // 테이블 가득 참
}

// 선형 조사법(Linear Probing) 기반 검색
const Student* search_hash_table(const HashTable* ht, int id) {
    int bucket = ht->hash_func(id, ht->m);
    int start_idx = bucket * ht->s;

    for (int step = 0; step < ht->capacity; step++) {
        int idx = (start_idx + step) % ht->capacity;
        if (!ht->slots[idx].occupied) {
            return NULL;
        }
        if (ht->slots[idx].data.id == id) {
            return &ht->slots[idx].data;
        }
    }
    return NULL;
}

void insert_all_students(HashTable* ht, const Student* students, int n,
    int* total_collisions, int* max_probe_len) {
    *total_collisions = 0;
    *max_probe_len = 0;

    for (int i = 0; i < n; i++) {
        int probe = 0;
        if (!insert_hash_table(ht, students[i], total_collisions, &probe)) {
            fprintf(stderr, "Error: Hash table overflow at student ID %d\n", students[i].id);
            break;
        }
        if (probe > *max_probe_len) {
            *max_probe_len = probe;
        }
    }
}

/* ==================== 이진 탐색 및 유틸리티 ==================== */

int compare_student_id(const void* a, const void* b) {
    const Student* sa = (const Student*)a;
    const Student* sb = (const Student*)b;
    return (sa->id > sb->id) - (sa->id < sb->id);
}

const Student* binary_search_student(const Student* arr, int n, int id) {
    int left = 0;
    int right = n - 1;

    while (left <= right) {
        int mid = left + (right - left) / 2;
        if (arr[mid].id == id) {
            return &arr[mid];
        }
        else if (arr[mid].id < id) {
            left = mid + 1;
        }
        else {
            right = mid - 1;
        }
    }
    return NULL;
}

int load_csv(const char* filename, Student* students, int max_count) {
    FILE* fp = fopen(filename, "r");
    if (!fp) {
        perror("CSV 파일 열기 실패");
        return -1;
    }

    char line[256];
    // 헤더 라인 건너뛰기
    if (!fgets(line, sizeof(line), fp)) {
        fclose(fp);
        return 0;
    }

    int count = 0;
    while (count < max_count && fgets(line, sizeof(line), fp)) {
        Student st;
        if (sscanf(line, "%d,%63[^,],%c,%d,%d,%d",
            &st.id, st.name, &st.gender,
            &st.korean, &st.english, &st.math) == 6) {
            st.total = st.korean + st.english + st.math;
            students[count++] = st;
        }
    }

    fclose(fp);
    return count;
}

void print_student(const Student* st) {
    if (!st) {
        printf("학생을 찾을 수 없습니다.\n");
        return;
    }
    printf("학번: %d | 이름: %s | 국어: %d | 영어: %d | 수학: %d | 총점: %d\n",
        st->id, st->name, st->korean, st->english, st->math, st->total);
}

void print_bucket_distribution(const char* method_name, const HashTable* ht) {
    int max_keys = 0;
    int non_empty = 0;
    for (int i = 0; i < ht->m; i++) {
        if (ht->bucket_counts[i] > 0) non_empty++;
        if (ht->bucket_counts[i] > max_keys) max_keys = ht->bucket_counts[i];
    }

    int* freq = (int*)calloc((size_t)(max_keys + 1), sizeof(int));
    for (int i = 0; i < ht->m; i++) {
        freq[ht->bucket_counts[i]]++;
    }

    printf("\n[%s] Bucket Key Distribution (m = %d, Non-empty buckets = %d / %d, Max keys/bucket = %d)\n",
        method_name, ht->m, non_empty, ht->m, max_keys);
    printf("Keys per Bucket : ");
    for (int k = 0; k <= max_keys; k++) {
        printf("%d개(%d버킷) ", k, freq[k]);
    }
    printf("\nPer-Bucket Count:\n");
    for (int i = 0; i < ht->m; i++) {
        printf("[%3d]:%d ", i, ht->bucket_counts[i]);
        if ((i + 1) % 10 == 0 || i == ht->m - 1) {
            printf("\n");
        }
    }

    free(freq);
}

/* ==================== 메인 함수 (실험 1, 2, 3) ==================== */

int main(int argc, char* argv[]) {
    const char* filename = (argc > 1) ? argv[1] : CSV_FILENAME;
    Student students[MAX_STUDENTS];

    int n = load_csv(filename, students, MAX_STUDENTS);
    if (n <= 0) {
        fprintf(stderr, "데이터를 불러오지 못했습니다. 파일 경로를 확인하세요: %s\n", filename);
        return 1;
    }

    /* ---------- [Experiment 1] Prime vs Non-Prime ---------- */
    int m_prime = 101, s_prime = 2;
    int m_nonprime = 100, s_nonprime = 2;
    int col_prime = 0, probe_prime = 0;
    int col_nonprime = 0, probe_nonprime = 0;

    HashTable* ht_prime = create_hash_table(m_prime, s_prime, hash_division);
    HashTable* ht_nonprime = create_hash_table(m_nonprime, s_nonprime, hash_division);

    insert_all_students(ht_prime, students, n, &col_prime, &probe_prime);
    insert_all_students(ht_nonprime, students, n, &col_nonprime, &probe_nonprime);

    printf("[Experiment 1] Prime vs Non-Prime\n\n");
    printf("%-6s %-6s %-12s %-10s\n", "m", "s", "Capacity", "Collisions");
    printf("-------------------------------------\n");
    printf("%-6d %-6d %-12d %-10d\n", m_prime, s_prime, ht_prime->capacity, col_prime);
    printf("%-6d %-6d %-12d %-10d\n", m_nonprime, s_nonprime, ht_nonprime->capacity, col_nonprime);

    /* ---------- [Experiment 2] Hash Functions ---------- */
    int exp2_m = 101, exp2_s = 2;
    int col_div = 0, max_p_div = 0;
    int col_mid = 0, max_p_mid = 0;
    int col_fold = 0, max_p_fold = 0;

    HashTable* ht_div = create_hash_table(exp2_m, exp2_s, hash_division);
    HashTable* ht_mid = create_hash_table(exp2_m, exp2_s, hash_mid_square);
    HashTable* ht_fold = create_hash_table(exp2_m, exp2_s, hash_folding);

    insert_all_students(ht_div, students, n, &col_div, &max_p_div);
    insert_all_students(ht_mid, students, n, &col_mid, &max_p_mid);
    insert_all_students(ht_fold, students, n, &col_fold, &max_p_fold);

    printf("\n[Experiment 2] Hash Functions (m = %d, s = %d)\n\n", exp2_m, exp2_s);
    printf("%-14s %-14s %-16s\n", "Method", "Collisions", "Max Probe Length");
    printf("----------------------------------------------\n");
    printf("%-14s %-14d %-16d\n", "Division", col_div, max_p_div);
    printf("%-14s %-14d %-16d\n", "Mid-Square", col_mid, max_p_mid);
    printf("%-14s %-14d %-16d\n", "Folding", col_fold, max_p_fold);

    print_bucket_distribution("Division", ht_div);
    print_bucket_distribution("Mid-Square", ht_mid);
    print_bucket_distribution("Folding", ht_fold);

    /* ---------- [Experiment 3] Search Performance ---------- */
    Student sorted_students[MAX_STUDENTS];
    memcpy(sorted_students, students, sizeof(Student) * (size_t)n);
    qsort(sorted_students, (size_t)n, sizeof(Student), compare_student_id);

    srand((unsigned int)time(NULL));
    int target_idx = rand() % n;
    int target_id = students[target_idx].id;

    printf("\n[Experiment 3] Search Performance\n\n");
    printf("Target Student ID : %d\n", target_id);
    printf("[Hash Search Result]   ");
    print_student(search_hash_table(ht_div, target_id));
    printf("[Binary Search Result] ");
    print_student(binary_search_student(sorted_students, n, target_id));

    volatile int sink = 0; // 컴파일러 최적화로 인한 루프 생략 방지

    clock_t start_hash = clock();
    for (int i = 0; i < SEARCH_ITERATIONS; i++) {
        const Student* res = search_hash_table(ht_div, target_id);
        if (res) sink += res->total;
    }
    clock_t end_hash = clock();

    clock_t start_bin = clock();
    for (int i = 0; i < SEARCH_ITERATIONS; i++) {
        const Student* res = binary_search_student(sorted_students, n, target_id);
        if (res) sink += res->total;
    }
    clock_t end_bin = clock();

    double hash_total_sec = (double)(end_hash - start_hash) / CLOCKS_PER_SEC;
    double bin_total_sec = (double)(end_bin - start_bin) / CLOCKS_PER_SEC;
    double hash_avg_ns = (hash_total_sec * 1e9) / SEARCH_ITERATIONS;
    double bin_avg_ns = (bin_total_sec * 1e9) / SEARCH_ITERATIONS;

    printf("\nSearches : %d\n\n", SEARCH_ITERATIONS);
    printf("%-16s %-16s %-16s\n", "Method", "Total Time", "Average Time");
    printf("--------------------------------------------------\n");
    printf("%-16s %-13.6f s  %-12.2f ns\n", "Hash Search", hash_total_sec, hash_avg_ns);
    printf("%-16s %-13.6f s  %-12.2f ns\n", "Binary Search", bin_total_sec, bin_avg_ns);

    // 메모리 해제
    free_hash_table(ht_prime);
    free_hash_table(ht_nonprime);
    free_hash_table(ht_div);
    free_hash_table(ht_mid);
    free_hash_table(ht_fold);

    return (sink == -1) ? 1 : 0;
}