#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#ifdef _WIN32
#include <windows.h>
static double get_time_us(void) {
    static LARGE_INTEGER freq;
    static int initialized = 0;
    if (!initialized) {
        QueryPerformanceFrequency(&freq);
        initialized = 1;
    }
    LARGE_INTEGER counter;
    QueryPerformanceCounter(&counter);
    return (double)counter.QuadPart * 1e6 / (double)freq.QuadPart;
}
#else
#include <time.h>
static double get_time_us(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1e6 + (double)ts.tv_nsec / 1e3;
}
#endif

/* 실험 파라미터 */
#define TARGET_SUCCESS_KEYS 40
#define TARGET_FAIL_KEYS    10
#define REPEAT_EXP1         5000
#define REPEAT_EXP2         500
#define REPEAT_INDEX_BUILD  1000

typedef struct {
    int id;
    char name[64];
    char gender[16];
    int korean;
    int english;
    int math;
    int total;
} Student;

typedef struct {
    int start_idx;
    int end_idx;
    int count;
    long long probe_comp;   /* 핵심 탐색 비교 횟수 */
    long long expand_comp;  /* 중복 학생 확장 비교 횟수 */
    long long total_comp;   /* 총 비교 횟수 */
} SearchResult;

typedef struct {
    int max_total;
    int start_idx;
    int end_idx;
} IndexEntry;

typedef struct {
    int start_idx;
    int end_idx;
    int count;
    long long index_comp;   /* 색인표 순차 탐색 비교 횟수 */
    long long block_comp;   /* 구간 내부 순차 탐색 비교 횟수 */
    long long total_comp;   /* 총 비교 횟수 */
} IndexSearchResult;

/* 총점 오름차순 (동점 시 학번 오름차순) */
static int cmp_student_total(const void* a, const void* b) {
    const Student* sa = (const Student*)a;
    const Student* sb = (const Student*)b;
    if (sa->total != sb->total) {
        return (sa->total < sb->total) ? -1 : 1;
    }
    return (sa->id < sb->id) ? -1 : (sa->id > sb->id ? 1 : 0);
}

/* CSV 파일 로드 */
static Student* load_students(const char* filename, int* out_count) {
    FILE* fp = fopen(filename, "r");
    if (!fp) return NULL;

    int capacity = 4096;
    int count = 0;
    Student* arr = (Student*)malloc(sizeof(Student) * capacity);
    if (!arr) {
        fclose(fp);
        return NULL;
    }

    char line[512];
    while (fgets(line, sizeof(line), fp)) {
        Student s;
        if (sscanf(line, "%d,%63[^,],%15[^,],%d,%d,%d",
            &s.id, s.name, s.gender, &s.korean, &s.english, &s.math) == 6) {
            s.total = s.korean + s.english + s.math;
            if (count >= capacity) {
                capacity *= 2;
                Student* tmp = (Student*)realloc(arr, sizeof(Student) * capacity);
                if (!tmp) {
                    free(arr);
                    fclose(fp);
                    return NULL;
                }
                arr = tmp;
            }
            arr[count++] = s;
        }
    }

    fclose(fp);
    *out_count = count;
    return arr;
}

/* =========================================================
 * Experiment 1: 이진 탐색 vs 보간 탐색 (동일 비교 횟수 기준)
 * 기준: arr[idx].total 에 대한 모든 숫자 비교를 1회로 집계,
 *       중복 총점 전체 탐색은 좌/우 선형 확장으로 동일하게 처리
 * ========================================================= */
static SearchResult binary_search_all(const Student* arr, int n, int key) {
    SearchResult res = { -1, -1, 0, 0, 0, 0 };
    int low = 0, high = n - 1;
    int found = -1;

    while (low <= high) {
        int mid = low + (high - low) / 2;
        res.probe_comp++;
        if (arr[mid].total == key) {
            found = mid;
            break;
        }
        res.probe_comp++;
        if (arr[mid].total < key) {
            low = mid + 1;
        }
        else {
            high = mid - 1;
        }
    }

    if (found != -1) {
        int left = found;
        while (left > 0) {
            res.expand_comp++;
            if (arr[left - 1].total == key) left--;
            else break;
        }
        int right = found;
        while (right < n - 1) {
            res.expand_comp++;
            if (arr[right + 1].total == key) right++;
            else break;
        }
        res.start_idx = left;
        res.end_idx = right;
        res.count = right - left + 1;
    }

    res.total_comp = res.probe_comp + res.expand_comp;
    return res;
}

static SearchResult interpolation_search_all(const Student* arr, int n, int key) {
    SearchResult res = { -1, -1, 0, 0, 0, 0 };
    int low = 0, high = n - 1;
    int found = -1;

    while (low <= high) {
        res.probe_comp++;
        if (key < arr[low].total) break;

        res.probe_comp++;
        if (key > arr[high].total) break;

        res.probe_comp++;
        if (arr[high].total == arr[low].total) {
            /* 위 범위 체크에 의해 arr[low].total == key 가 보장됨 */
            found = low;
            break;
        }

        long long num = (long long)(key - arr[low].total) * (high - low);
        int pos = low + (int)(num / (arr[high].total - arr[low].total));
        if (pos < low) pos = low;
        if (pos > high) pos = high;

        res.probe_comp++;
        if (arr[pos].total == key) {
            found = pos;
            break;
        }
        res.probe_comp++;
        if (arr[pos].total < key) {
            low = pos + 1;
        }
        else {
            high = pos - 1;
        }
    }

    if (found != -1) {
        int left = found;
        while (left > 0) {
            res.expand_comp++;
            if (arr[left - 1].total == key) left--;
            else break;
        }
        int right = found;
        while (right < n - 1) {
            res.expand_comp++;
            if (arr[right + 1].total == key) right++;
            else break;
        }
        res.start_idx = left;
        res.end_idx = right;
        res.count = right - left + 1;
    }

    res.total_comp = res.probe_comp + res.expand_comp;
    return res;
}

/* =========================================================
 * Experiment 2: 색인 검색 (Indexed Sequential Search)
 * ========================================================= */
static IndexEntry* build_index_table(const Student* arr, int n, int m, int* actual_m) {
    if (m > n) m = n;
    if (m < 1) m = 1;
    *actual_m = m;

    IndexEntry* table = (IndexEntry*)malloc(sizeof(IndexEntry) * m);
    if (!table) return NULL;

    int base_size = n / m;
    int remainder = n % m;
    int current = 0;

    for (int i = 0; i < m; i++) {
        int block_size = base_size + (i < remainder ? 1 : 0);
        table[i].start_idx = current;
        table[i].end_idx = current + block_size - 1;
        table[i].max_total = arr[table[i].end_idx].total;
        current += block_size;
    }
    return table;
}

/* 색인표 조회 시간 분리 측정을 위한 색인표 단독 탐색 */
static int search_index_only(const IndexEntry* table, int m, int key) {
    for (int i = 0; i < m; i++) {
        if (key <= table[i].max_total) {
            return i;
        }
    }
    return -1;
}

static IndexSearchResult indexed_search_all(const Student* arr, int n,
    const IndexEntry* table, int m, int key) {
    IndexSearchResult res = { -1, -1, 0, 0, 0, 0 };

    /* 1. 색인표 순차 탐색 */
    int block_idx = -1;
    for (int i = 0; i < m; i++) {
        res.index_comp++;
        if (key <= table[i].max_total) {
            block_idx = i;
            break;
        }
    }

    if (block_idx == -1) {
        res.total_comp = res.index_comp;
        return res;
    }

    /* 2. 구간 내부 순차 탐색 (key 이상이 나올 때까지 전진 후, 중복 총점 모두 수집) */
    int j = table[block_idx].start_idx;
    int end = table[block_idx].end_idx;

    while (j <= end) {
        res.block_comp++;
        if (arr[j].total < key) {
            j++;
        }
        else {
            break;
        }
    }

    int first = -1, last = -1;
    while (j < n) {
        res.block_comp++;
        if (arr[j].total == key) {
            if (first == -1) first = j;
            last = j;
            j++;
        }
        else {
            break;
        }
    }

    if (first != -1) {
        res.start_idx = first;
        res.end_idx = last;
        res.count = last - first + 1;
    }

    res.total_comp = res.index_comp + res.block_comp;
    return res;
}

/* 테스트용 검색 키 생성 (성공 키 + 실패 키) */
static int generate_search_keys(const Student* arr, int n,
    int* keys, int* is_success,
    int* out_succ_cnt, int* out_fail_cnt) {
    int min_t = arr[0].total;
    int max_t = arr[n - 1].total;

    /* 고유 총점 수집 */
    int* unique = (int*)malloc(sizeof(int) * (max_t - min_t + 2));
    int u_cnt = 0;
    for (int i = 0; i < n; i++) {
        if (i == 0 || arr[i].total != arr[i - 1].total) {
            unique[u_cnt++] = arr[i].total;
        }
    }

    int total_keys = 0;
    int succ_cnt = 0;
    int fail_cnt = 0;

    /* 1) 성공 키: 최소~최대 고유 총점 구간에서 균등 간격으로 추출 */
    int target_succ = (u_cnt < TARGET_SUCCESS_KEYS) ? u_cnt : TARGET_SUCCESS_KEYS;
    for (int i = 0; i < target_succ; i++) {
        int idx = (target_succ == 1) ? 0 : (int)((long long)i * (u_cnt - 1) / (target_succ - 1));
        keys[total_keys] = unique[idx];
        is_success[total_keys] = 1;
        total_keys++;
        succ_cnt++;
    }

    /* 2) 실패 키: 내부에 비어 있는 총점을 우선 포함하고, 부족분은 범위 밖 값으로 채움 */
    for (int v = min_t + 1; v < max_t && fail_cnt < TARGET_FAIL_KEYS; v++) {
        SearchResult chk = binary_search_all(arr, n, v);
        if (chk.count == 0) {
            keys[total_keys] = v;
            is_success[total_keys] = 0;
            total_keys++;
            fail_cnt++;
        }
    }

    int offset = 1;
    while (fail_cnt < TARGET_FAIL_KEYS) {
        if (fail_cnt < TARGET_FAIL_KEYS) {
            keys[total_keys] = min_t - offset;
            is_success[total_keys] = 0;
            total_keys++;
            fail_cnt++;
        }
        if (fail_cnt < TARGET_FAIL_KEYS) {
            keys[total_keys] = max_t + offset;
            is_success[total_keys] = 0;
            total_keys++;
            fail_cnt++;
        }
        offset += 2;
    }

    free(unique);
    *out_succ_cnt = succ_cnt;
    *out_fail_cnt = fail_cnt;
    return total_keys;
}

/* 사용자 입력 기반 대화형 총점 검색 */
static void interactive_search(const Student* students, int n, int best_m) {
    int actual_m = 0;
    IndexEntry* table = build_index_table(students, n, best_m, &actual_m);
    if (!table) return;

    printf("\n================ [Interactive Search] ================\n");
    printf("총점 범위: %d ~ %d (색인 검색은 최적 m=%d 적용)\n",
        students[0].total, students[n - 1].total, actual_m);

    while (1) {
        int key;
        printf("\n검색할 총점을 입력하세요 (종료: -1): ");
        if (scanf("%d", &key) != 1) {
            while (getchar() != '\n');
            printf("숫자를 입력해 주세요.\n");
            continue;
        }
        if (key == -1) break;

        SearchResult rb = binary_search_all(students, n, key);
        SearchResult ri = interpolation_search_all(students, n, key);
        IndexSearchResult rx = indexed_search_all(students, n, table, actual_m, key);

        printf("\n[검색 결과: 총점 %d점 -> 총 %d명]\n", key, rb.count);
        printf("- Binary Search        : 비교 %lld회 (탐색 %lld + 확장 %lld)\n",
            rb.total_comp, rb.probe_comp, rb.expand_comp);
        printf("- Interpolation Search : 비교 %lld회 (탐색 %lld + 확장 %lld)\n",
            ri.total_comp, ri.probe_comp, ri.expand_comp);
        printf("- Indexed Search(m=%d): 비교 %lld회 (색인 %lld + 구간 %lld)\n",
            actual_m, rx.total_comp, rx.index_comp, rx.block_comp);

        if (rb.count == 0) {
            printf("해당 총점을 가진 학생이 없습니다.\n");
            continue;
        }

        int show_count = rb.count;
        if (rb.count > 20) {
            char ans;
            printf("동점 학생이 %d명입니다. 전체 목록을 출력할까요? (y: 전체 / n: 상위 10명만): ", rb.count);
            scanf(" %c", &ans);
            while (getchar() != '\n');
            if (ans != 'y' && ans != 'Y') {
                show_count = 10;
            }
        }

        printf("%-10s %-18s %-6s %-5s %-5s %-5s %-5s\n",
            "학번", "이름", "성별", "국어", "영어", "수학", "총점");
        printf("-------------------------------------------------------------\n");
        for (int i = 0; i < show_count; i++) {
            const Student* s = &students[rb.start_idx + i];
            printf("%-10d %-18s %-6s %-5d %-5d %-5d %-5d\n",
                s->id, s->name, s->gender, s->korean, s->english, s->math, s->total);
        }
        if (show_count < rb.count) {
            printf("... 외 %d명 생략\n", rb.count - show_count);
        }
    }

    free(table);
}

int main(int argc, char* argv[]) {
    const char* candidates[3] = {
        (argc > 1) ? argv[1] : NULL,
        "dataset_id_ascending (1).csv",
        "dataset_id_ascending.csv"
    };

    Student* students = NULL;
    int n = 0;
    const char* used_file = NULL;

    for (int i = 0; i < 3; i++) {
        if (!candidates[i]) continue;
        students = load_students(candidates[i], &n);
        if (students && n > 0) {
            used_file = candidates[i];
            break;
        }
    }

    if (!students || n == 0) {
        fprintf(stderr, "CSV 파일을 열 수 없습니다. 파일 경로를 확인하세요.\n");
        return 1;
    }

    /* 1. 총점 기준 오름차순 정렬 */
    qsort(students, n, sizeof(Student), cmp_student_total);

    /* 분포 통계 계산 (보고서 분석용) */
    double sum = 0.0, sq_sum = 0.0;
    int unique_cnt = 0;
    int max_dup = 0, max_dup_score = 0;
    int cur_dup = 0;
    for (int i = 0; i < n; i++) {
        sum += students[i].total;
        sq_sum += (double)students[i].total * students[i].total;
        if (i == 0 || students[i].total != students[i - 1].total) {
            unique_cnt++;
            cur_dup = 1;
        }
        else {
            cur_dup++;
        }
        if (cur_dup > max_dup) {
            max_dup = cur_dup;
            max_dup_score = students[i].total;
        }
    }
    double mean = sum / n;
    double stddev = sqrt((sq_sum / n) - (mean * mean));

    /* 검색 키 준비 */
    int keys[TARGET_SUCCESS_KEYS + TARGET_FAIL_KEYS];
    int is_success[TARGET_SUCCESS_KEYS + TARGET_FAIL_KEYS];
    int succ_cnt = 0, fail_cnt = 0;
    int num_keys = generate_search_keys(students, n, keys, is_success, &succ_cnt, &fail_cnt);

    /* 정확성 사전 검증 (이진 vs 보간) */
    for (int k = 0; k < num_keys; k++) {
        SearchResult rb = binary_search_all(students, n, keys[k]);
        SearchResult ri = interpolation_search_all(students, n, keys[k]);
        if (rb.count != ri.count || rb.start_idx != ri.start_idx || rb.end_idx != ri.end_idx) {
            fprintf(stderr, "Verification failed at key=%d (bin=%d, interp=%d)\n",
                keys[k], rb.count, ri.count);
            free(students);
            return 1;
        }
    }

    /* =====================================================
     * [Experiment 1] Binary Search vs Interpolation Search
     * ===================================================== */
    volatile long long sink = 0;

    long long bin_total_comp = 0, bin_probe_comp = 0, bin_expand_comp = 0;
    long long bin_succ_comp = 0, bin_fail_comp = 0;
    long long bin_succ_probe = 0, bin_fail_probe = 0;

    long long int_total_comp = 0, int_probe_comp = 0, int_expand_comp = 0;
    long long int_succ_comp = 0, int_fail_comp = 0;
    long long int_succ_probe = 0, int_fail_probe = 0;

    for (int k = 0; k < num_keys; k++) {
        SearchResult rb = binary_search_all(students, n, keys[k]);
        SearchResult ri = interpolation_search_all(students, n, keys[k]);

        bin_total_comp += rb.total_comp;
        bin_probe_comp += rb.probe_comp;
        bin_expand_comp += rb.expand_comp;

        int_total_comp += ri.total_comp;
        int_probe_comp += ri.probe_comp;
        int_expand_comp += ri.expand_comp;

        if (is_success[k]) {
            bin_succ_comp += rb.total_comp;
            bin_succ_probe += rb.probe_comp;
            int_succ_comp += ri.total_comp;
            int_succ_probe += ri.probe_comp;
        }
        else {
            bin_fail_comp += rb.total_comp;
            bin_fail_probe += rb.probe_comp;
            int_fail_comp += ri.total_comp;
            int_fail_probe += ri.probe_comp;
        }
    }

    /* 실행시간 측정 - Binary Search (전체 / 성공 / 실패) */
    double t0 = get_time_us();
    for (int r = 0; r < REPEAT_EXP1; r++) {
        for (int k = 0; k < num_keys; k++) {
            SearchResult res = binary_search_all(students, n, keys[k]);
            sink += res.count;
        }
    }
    double bin_avg_time = (get_time_us() - t0) / ((double)REPEAT_EXP1 * num_keys);

    t0 = get_time_us();
    for (int r = 0; r < REPEAT_EXP1; r++) {
        for (int k = 0; k < num_keys; k++) {
            if (is_success[k]) {
                SearchResult res = binary_search_all(students, n, keys[k]);
                sink += res.count;
            }
        }
    }
    double bin_succ_time = (get_time_us() - t0) / ((double)REPEAT_EXP1 * succ_cnt);

    t0 = get_time_us();
    for (int r = 0; r < REPEAT_EXP1; r++) {
        for (int k = 0; k < num_keys; k++) {
            if (!is_success[k]) {
                SearchResult res = binary_search_all(students, n, keys[k]);
                sink += res.count;
            }
        }
    }
    double bin_fail_time = (get_time_us() - t0) / ((double)REPEAT_EXP1 * fail_cnt);

    /* 실행시간 측정 - Interpolation Search (전체 / 성공 / 실패) */
    t0 = get_time_us();
    for (int r = 0; r < REPEAT_EXP1; r++) {
        for (int k = 0; k < num_keys; k++) {
            SearchResult res = interpolation_search_all(students, n, keys[k]);
            sink += res.count;
        }
    }
    double int_avg_time = (get_time_us() - t0) / ((double)REPEAT_EXP1 * num_keys);

    t0 = get_time_us();
    for (int r = 0; r < REPEAT_EXP1; r++) {
        for (int k = 0; k < num_keys; k++) {
            if (is_success[k]) {
                SearchResult res = interpolation_search_all(students, n, keys[k]);
                sink += res.count;
            }
        }
    }
    double int_succ_time = (get_time_us() - t0) / ((double)REPEAT_EXP1 * succ_cnt);

    t0 = get_time_us();
    for (int r = 0; r < REPEAT_EXP1; r++) {
        for (int k = 0; k < num_keys; k++) {
            if (!is_success[k]) {
                SearchResult res = interpolation_search_all(students, n, keys[k]);
                sink += res.count;
            }
        }
    }
    double int_fail_time = (get_time_us() - t0) / ((double)REPEAT_EXP1 * fail_cnt);

    /* 필수 출력 형식 1 */
    printf("[Experiment 1]\n");
    printf("%-22s %-18s %-15s\n", "Method", "Avg.Comparisons", "Avg.Time (us)");
    printf("--------------------------------------------------------\n");
    printf("%-22s %-18.2f %-15.4f\n", "Binary Search",
        (double)bin_total_comp / num_keys, bin_avg_time);
    printf("%-22s %-18.2f %-15.4f\n", "Interpolation Search",
        (double)int_total_comp / num_keys, int_avg_time);
    printf("\n");

    /* =====================================================
     * [Experiment 2] Indexed Search across varying m
     * ===================================================== */
    int m_values[] = { 5, 10, 20, 50, 100, 150, 180, 200, 250, 300, 500, 1000, 2000 };
    int num_m = (int)(sizeof(m_values) / sizeof(m_values[0]));

    double exp2_avg_comp[16], exp2_idx_comp[16], exp2_blk_comp[16];
    double exp2_avg_time[16], exp2_idx_time[16], exp2_blk_time[16];
    double exp2_build_time[16];

    int best_m_by_comp = m_values[0];
    double min_avg_comp = 1e18;
    int best_m_by_time = m_values[0];
    double min_avg_time = 1e18;

    for (int mi = 0; mi < num_m; mi++) {
        int m = m_values[mi];
        int actual_m = 0;

        /* 색인표 생성 비용 별도 측정 */
        double bt0 = get_time_us();
        for (int r = 0; r < REPEAT_INDEX_BUILD; r++) {
            IndexEntry* tmp = build_index_table(students, n, m, &actual_m);
            sink += tmp[actual_m - 1].max_total;
            free(tmp);
        }
        exp2_build_time[mi] = (get_time_us() - bt0) / REPEAT_INDEX_BUILD;

        IndexEntry* table = build_index_table(students, n, m, &actual_m);

        /* 정확성 검증 및 비교 횟수 집계 */
        long long sum_total = 0, sum_idx = 0, sum_blk = 0;
        for (int k = 0; k < num_keys; k++) {
            IndexSearchResult ir = indexed_search_all(students, n, table, actual_m, keys[k]);
            SearchResult br = binary_search_all(students, n, keys[k]);
            if (ir.count != br.count || ir.start_idx != br.start_idx || ir.end_idx != br.end_idx) {
                fprintf(stderr, "Indexed Search verification failed (m=%d, key=%d)\n", m, keys[k]);
                free(table);
                free(students);
                return 1;
            }
            sum_total += ir.total_comp;
            sum_idx += ir.index_comp;
            sum_blk += ir.block_comp;
        }

        exp2_avg_comp[mi] = (double)sum_total / num_keys;
        exp2_idx_comp[mi] = (double)sum_idx / num_keys;
        exp2_blk_comp[mi] = (double)sum_blk / num_keys;

        /* 색인표 탐색 시간 측정 */
        double it0 = get_time_us();
        for (int r = 0; r < REPEAT_EXP2; r++) {
            for (int k = 0; k < num_keys; k++) {
                sink += search_index_only(table, actual_m, keys[k]);
            }
        }
        exp2_idx_time[mi] = (get_time_us() - it0) / ((double)REPEAT_EXP2 * num_keys);

        /* 전체 색인 검색 시간 측정 */
        double st0 = get_time_us();
        for (int r = 0; r < REPEAT_EXP2; r++) {
            for (int k = 0; k < num_keys; k++) {
                IndexSearchResult ir = indexed_search_all(students, n, table, actual_m, keys[k]);
                sink += ir.count;
            }
        }
        exp2_avg_time[mi] = (get_time_us() - st0) / ((double)REPEAT_EXP2 * num_keys);
        exp2_blk_time[mi] = exp2_avg_time[mi] - exp2_idx_time[mi];
        if (exp2_blk_time[mi] < 0.0) exp2_blk_time[mi] = 0.0;

        if (exp2_avg_comp[mi] < min_avg_comp) {
            min_avg_comp = exp2_avg_comp[mi];
            best_m_by_comp = actual_m;
        }
        if (exp2_avg_time[mi] < min_avg_time) {
            min_avg_time = exp2_avg_time[mi];
            best_m_by_time = actual_m;
        }

        free(table);
    }

    /* 필수 출력 형식 2 */
    printf("[Experiment 2]\n");
    printf("%-18s %-18s %-15s\n", "Index Size (m)", "Avg.Comparisons", "Avg.Time (us)");
    printf("--------------------------------------------------------\n");
    for (int mi = 0; mi < num_m; mi++) {
        printf("%-18d %-18.2f %-15.4f\n",
            m_values[mi], exp2_avg_comp[mi], exp2_avg_time[mi]);
    }
    printf("\nBest Index Size : %d (by Comparisons) / %d (by Time)\n\n",
        best_m_by_comp, best_m_by_time);

    /* =====================================================
     * README 보고서 작성용 세부 데이터 출력
     * ===================================================== */
    printf("================ [Analysis Details for README] ================\n");
    printf("File: %s | N = %d | sqrt(N) = %.2f\n", used_file, n, sqrt((double)n));
    printf("Total Score Range: %d ~ %d | Unique Scores: %d | Mean: %.2f | StdDev: %.2f\n",
        students[0].total, students[n - 1].total, unique_cnt, mean, stddev);
    printf("Avg Duplicates/Score: %.2f | Max Duplicates: %d (at score %d)\n",
        (double)n / unique_cnt, max_dup, max_dup_score);
    printf("Keys: Total=%d (Success=%d, Fail=%d) | Repeats: Exp1=%d, Exp2=%d, Build=%d\n\n",
        num_keys, succ_cnt, fail_cnt, REPEAT_EXP1, REPEAT_EXP2, REPEAT_INDEX_BUILD);

    printf("[Exp 1 Breakdown]\n");
    printf("%-20s | %-10s %-10s | %-11s %-11s | %-10s %-10s\n",
        "Method", "ProbeComp", "DupExpComp", "Succ(Comp)", "Fail(Comp)", "Succ(us)", "Fail(us)");
    printf("-------------------------------------------------------------------------------------------\n");
    printf("%-20s | %-10.2f %-10.2f | %-11.2f %-11.2f | %-10.4f %-10.4f\n",
        "Binary Search",
        (double)bin_probe_comp / num_keys, (double)bin_expand_comp / num_keys,
        (double)bin_succ_comp / succ_cnt, (double)bin_fail_comp / fail_cnt,
        bin_succ_time, bin_fail_time);
    printf("%-20s | %-10.2f %-10.2f | %-11.2f %-11.2f | %-10.4f %-10.4f\n",
        "Interpolation Search",
        (double)int_probe_comp / num_keys, (double)int_expand_comp / num_keys,
        (double)int_succ_comp / succ_cnt, (double)int_fail_comp / fail_cnt,
        int_succ_time, int_fail_time);

    printf("\n[Exp 1 Probe-Only Breakdown (Success vs Fail)]\n");
    printf("Binary Search        -> Succ Probe: %.2f | Fail Probe: %.2f\n",
        (double)bin_succ_probe / succ_cnt, (double)bin_fail_probe / fail_cnt);
    printf("Interpolation Search -> Succ Probe: %.2f | Fail Probe: %.2f\n",
        (double)int_succ_probe / succ_cnt, (double)int_fail_probe / fail_cnt);

    printf("\n[Exp 2 Breakdown]\n");
    printf("%-6s | %-10s %-10s %-10s | %-10s %-10s %-10s | %-10s\n",
        "m", "IdxComp", "BlkComp", "TotComp", "Idx(us)", "Blk(us)", "Tot(us)", "Build(us)");
    printf("-------------------------------------------------------------------------------------------\n");
    for (int mi = 0; mi < num_m; mi++) {
        printf("%-6d | %-10.2f %-10.2f %-10.2f | %-10.4f %-10.4f %-10.4f | %-10.4f\n",
            m_values[mi],
            exp2_idx_comp[mi], exp2_blk_comp[mi], exp2_avg_comp[mi],
            exp2_idx_time[mi], exp2_blk_time[mi], exp2_avg_time[mi],
            exp2_build_time[mi]);
    }

    /* 대화형 검색 실행 (종료: -1) */
    interactive_search(students, n, best_m_by_comp);

    if (sink == -1) printf("sink=%lld\n", sink);
    free(students);
    return 0;
}