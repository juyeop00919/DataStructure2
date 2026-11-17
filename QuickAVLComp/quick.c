#include "quick.h"

// 데이터 생성 (0 ~ 99999 사이의 무작위 정수)
void generate_data(int* arr, int n) {
    for (int i = 0; i < n; i++) {
        arr[i] = rand() % 100000;
    }
}

// 배열 복사 (동일한 데이터로 테스트하기 위함)
void copy_array(int* src, int* dest, int n) {
    for (int i = 0; i < n; i++) {
        dest[i] = src[i];
    }
}

// 원소 교환 (데이터 값 복사 및 대입 3회 발생)
void swap(int* a, int* b, long long* mov_count) {
    int temp = *a;
    *a = *b;
    *b = temp;
    (*mov_count) += 3;
}

// 정렬 검증 (오름차순 확인)
int verify_sort(int* arr, int n) {
    for (int i = 0; i < n - 1; i++) {
        if (arr[i] > arr[i + 1]) return 0; // 정렬 실패
    }
    return 1;
}

// 세 원소의 중앙값 찾기 (비교 횟수 포함)
int median_of_three(int* arr, int left, int right, long long* cmp_count) {
    int mid = left + (right - left) / 2;
    int a = left, b = mid, c = right;

    (*cmp_count)++;
    if (arr[a] > arr[b]) {
        (*cmp_count)++;
        if (arr[b] > arr[c]) return b;
        (*cmp_count)++;
        if (arr[a] > arr[c]) return c;
        return a;
    }
    else {
        (*cmp_count)++;
        if (arr[a] > arr[c]) return a;
        (*cmp_count)++;
        if (arr[b] > arr[c]) return c;
        return b;
    }
}

// 공통 분할(Partition) 함수
int partition(int* arr, int left, int right, long long* cmp_count, long long* mov_count) {
    int pivot = arr[left];
    (*mov_count)++; // 피벗 변수에 값 복사 1회

    int i = left;
    int j = right + 1;

    while (1) {
        do {
            i++;
            if (i <= right) {
                (*cmp_count)++; // arr[i]와 pivot 비교
            }
        } while (i <= right && arr[i] < pivot);

        do {
            j--;
            (*cmp_count)++; // arr[j]와 pivot 비교
        } while (arr[j] > pivot);

        if (i >= j) break;
        swap(&arr[i], &arr[j], mov_count);
    }
    swap(&arr[left], &arr[j], mov_count);
    return j;
}

// 세 원소 중앙값 피벗 퀵 정렬
void quick_sort_median3(int* arr, int left, int right, long long* cmp_count, long long* mov_count, int depth, int* max_depth) {
    if (left < right) {
        if (depth > *max_depth) *max_depth = depth;

        if (right - left >= 2) {
            int med_idx = median_of_three(arr, left, right, cmp_count);
            swap(&arr[left], &arr[med_idx], mov_count);
        }
        int p = partition(arr, left, right, cmp_count, mov_count);
        quick_sort_median3(arr, left, p - 1, cmp_count, mov_count, depth + 1, max_depth);
        quick_sort_median3(arr, p + 1, right, cmp_count, mov_count, depth + 1, max_depth);
    }
}

// 정렬된 배열에서 삽입 위치 선형 탐색 후 데이터 삽입
void array_insert(int* arr, int* size, int key, long long* cmp_count, long long* mov_count) {
    int pos = 0;
    while (pos < *size) {
        (*cmp_count)++;
        if (arr[pos] >= key) break;
        pos++;
    }

    // 기존 데이터를 뒤로 이동
    for (int i = *size; i > pos; i--) {
        arr[i] = arr[i - 1];
        (*mov_count)++;
    }

    arr[pos] = key;
    (*mov_count)++;
    (*size)++;
}

// 정렬된 배열에서 삭제할 값을 선형 탐색한 후 제거 및 데이터 이동
void array_delete(int* arr, int* size, int key, long long* cmp_count, long long* mov_count) {
    int pos = -1;
    for (int i = 0; i < *size; i++) {
        (*cmp_count)++;
        if (arr[i] == key) {
            pos = i;
            break;
        }
        // 오름차순 정렬 상태이므로 key보다 큰 값이 나오면 탐색 종료
        if (arr[i] > key) {
            break;
        }
    }

    // 삭제할 값이 존재하지 않으면 삭제하지 않고 종료
    if (pos == -1) return;

    // 뒤의 데이터를 앞으로 이동
    for (int i = pos; i < *size - 1; i++) {
        arr[i] = arr[i + 1];
        (*mov_count)++;
    }
    (*size)--;
}