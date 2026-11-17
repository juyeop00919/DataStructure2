#pragma once
#pragma once
#include <stdbool.h>

typedef struct TreeNode {
    int data;
    int count;  // 중복 데이터 개수 저장
    int height;
    struct TreeNode* left;
    struct TreeNode* right;
} TreeNode;

// AVL 트리 상태 및 메모리 추적용 구조체
typedef struct AVLStats {
    long long cmp_count;
    long long mov_count;
    int current_nodes;
    int max_nodes;
    int total_elements;
    int max_depth;
} AVLStats;

// AVL 트리 핵심 연산
TreeNode* insertAVL(TreeNode* node, int key, AVLStats* stats, int depth);
TreeNode* deleteAVL(TreeNode* node, int key, AVLStats* stats, int depth, int force_remove);

// 중위 순회 (오름차순 정렬 확인 및 데이터 추출)
void inorderAVL(TreeNode* root, int* out_arr, int* idx);

// 공통 유틸리티
int getAVLHeightValue(TreeNode* node);
int getBalance(TreeNode* node);
void freeTree(TreeNode* root);