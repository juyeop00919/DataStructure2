#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "quick.h"
#include "AVLTree.h"

// 삽입 및 삭제 연산 정보 구조체
typedef struct Operation {
    int type;  // 짝수: 삽입, 홀수: 삭제
    int value; // 삽입 또는 삭제할 난수 값
} Operation;

int main() {
    srand((unsigned int)time(NULL));

    int sizes[] = { 1000, 2000, 4000, 8000, 16000, 20000 };
    int num_sizes = sizeof(sizes) / sizeof(sizes[0]);

    for (int s = 0; s < num_sizes; s++) {
        int n = sizes[s];
        int op_count = n / 5; // n의 20%
        int max_capacity = n + op_count;

        // 1. 원본 데이터 및 연산 시퀀스 사전 생성 (난수 생성 시간은 측정에서 제외)
        int* original = (int*)malloc(n * sizeof(int));
        int* qs_arr = (int*)malloc(max_capacity * sizeof(int));
        int* avl_sorted = (int*)malloc(max_capacity * sizeof(int));
        Operation* ops = (Operation*)malloc(op_count * sizeof(Operation));

        generate_data(original, n);
        copy_array(original, qs_arr, n);

        for (int i = 0; i < op_count; i++) {
            ops[i].type = rand();            
            ops[i].value = rand() % 100000;  
        }

        // ==================== [1] 퀵 정렬 및 배열 삽입·삭제 ====================
        long long qs_cmp = 0;
        long long qs_mov = 0;
        int qs_size = n;
        int qs_max_size = n;
        int qs_max_depth = 0;

        clock_t qs_start = clock();

        // 퀵 정렬 (Median-of-Three 피벗)
        quick_sort_median3(qs_arr, 0, qs_size - 1, &qs_cmp, &qs_mov, 1, &qs_max_depth);

        // 정렬된 배열에서 삽입·삭제 반복
        for (int i = 0; i < op_count; i++) {
            if (ops[i].type % 2 == 0) {
                array_insert(qs_arr, &qs_size, ops[i].value, &qs_cmp, &qs_mov);
                if (qs_size > qs_max_size) qs_max_size = qs_size;
            }
            else {
                array_delete(qs_arr, &qs_size, ops[i].value, &qs_cmp, &qs_mov);
            }
        }

        clock_t qs_end = clock();
        double qs_time = (double)(qs_end - qs_start) / CLOCKS_PER_SEC * 1000.0;

        // 메모리 사용량: 최대 배열 데이터 크기 + 재귀 호출 스택 보조 공간
        size_t qs_memory = (size_t)qs_max_size * sizeof(int) + (size_t)qs_max_depth * (sizeof(int) * 4);

        // ==================== [2] AVL 트리 정렬 및 삽입·삭제 ====================
        TreeNode* root = NULL;
        AVLStats avl_stats = { 0, 0, 0, 0, 0, 0 };
        int inorder_idx = 0;

        clock_t avl_start = clock();

        // 동일한 원본 데이터를 AVL 트리에 삽입하여 정렬
        for (int i = 0; i < n; i++) {
            root = insertAVL(root, original[i], &avl_stats, 1);
        }

        // 중위 순회로 오름차순 정렬 확인
        inorderAVL(root, avl_sorted, &inorder_idx);

        // AVL 트리에서 삽입·삭제 직접 수행
        for (int i = 0; i < op_count; i++) {
            if (ops[i].type % 2 == 0) {
                root = insertAVL(root, ops[i].value, &avl_stats, 1);
            }
            else {
                root = deleteAVL(root, ops[i].value, &avl_stats, 1, 0);
            }
        }

        clock_t avl_end = clock();
        double avl_time = (double)(avl_end - avl_start) / CLOCKS_PER_SEC * 1000.0;

        // 메모리 사용량: 최대 트리 노드 크기 + 재귀 호출 스택 보조 공간
        size_t avl_memory = (size_t)avl_stats.max_nodes * sizeof(TreeNode) + (size_t)avl_stats.max_depth * (sizeof(void*) * 2);

        // ==================== [3] 데이터 일치 검증 및 결과 출력 ====================
        inorder_idx = 0;
        inorderAVL(root, avl_sorted, &inorder_idx);
        int is_identical = (qs_size == avl_stats.total_elements);
        for (int i = 0; i < qs_size && is_identical; i++) {
            if (qs_arr[i] != avl_sorted[i]) is_identical = 0;
        }
        if (!verify_sort(qs_arr, qs_size) || !is_identical) {
            printf("[Warning] Data verification failed at n = %d\n", n);
        }

        printf("Data Size : %d\n", n);
        printf("Operations: %d\n\n", op_count);
        printf("                  %-15s %-15s\n", "Quick Sort", "AVL Tree");
        printf("------------------------------------------------\n");
        printf("Total Time        %-15.2f %-15.2f (ms)\n", qs_time, avl_time);
        printf("Comparisons       %-15lld %-15lld\n", qs_cmp, avl_stats.cmp_count);
        printf("Data Movements    %-15lld %-15lld\n", qs_mov, avl_stats.mov_count);
        printf("Memory Usage      %-15zu %-15zu (Bytes)\n\n", qs_memory, avl_memory);
        printf("Final Data Count  %-15d %-15d\n\n", qs_size, avl_stats.total_elements);

        freeTree(root);
        free(original);
        free(qs_arr);
        free(avl_sorted);
        free(ops);
    }

    return 0;
}