#include <stdio.h>
#include <stdlib.h>
#include <time.h>

// 데이터 생성 및 유틸리티 함수
void generate_data(int* arr, int n);
void copy_array(int* src, int* dest, int n);
void swap(int* a, int* b, long long* mov_count);
int verify_sort(int* arr, int n);

// 세 원소 중앙값 피벗 퀵 정렬 (비교 횟수, 이동 횟수, 최대 재귀 깊이 측정)
int median_of_three(int* arr, int left, int right, long long* cmp_count);
int partition(int* arr, int left, int right, long long* cmp_count, long long* mov_count);
void quick_sort_median3(int* arr, int left, int right, long long* cmp_count, long long* mov_count, int depth, int* max_depth);

// 정렬된 배열에서의 삽입 및 삭제 (선형 탐색 기반)
void array_insert(int* arr, int* size, int key, long long* cmp_count, long long* mov_count);
void array_delete(int* arr, int* size, int key, long long* cmp_count, long long* mov_count);