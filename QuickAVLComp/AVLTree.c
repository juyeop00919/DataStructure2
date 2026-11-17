#include <stdio.h>
#include <stdlib.h>
#include "AVLTree.h"

int getMax(int a, int b) {
    return (a > b) ? a : b;
}

int getAVLHeightValue(TreeNode* node) {
    if (node == NULL) return 0;
    return node->height;
}

int getBalance(TreeNode* node) {
    if (node == NULL) return 0;
    return getAVLHeightValue(node->left) - getAVLHeightValue(node->right);
}

// 우회전 (포인터 연결 변경은 데이터 이동 횟수에서 제외)
TreeNode* rightRotate(TreeNode* y) {
    TreeNode* x = y->left;
    TreeNode* T2 = x->right;

    x->right = y;
    y->left = T2;

    y->height = getMax(getAVLHeightValue(y->left), getAVLHeightValue(y->right)) + 1;
    x->height = getMax(getAVLHeightValue(x->left), getAVLHeightValue(x->right)) + 1;

    return x;
}

// 좌회전 (포인터 연결 변경은 데이터 이동 횟수에서 제외)
TreeNode* leftRotate(TreeNode* x) {
    TreeNode* y = x->right;
    TreeNode* T2 = y->left;

    y->left = x;
    x->right = T2;

    x->height = getMax(getAVLHeightValue(x->left), getAVLHeightValue(x->right)) + 1;
    y->height = getMax(getAVLHeightValue(y->left), getAVLHeightValue(y->right)) + 1;

    return y;
}

// AVL 트리 노드 삽입
TreeNode* insertAVL(TreeNode* node, int key, AVLStats* stats, int depth) {
    if (depth > stats->max_depth) stats->max_depth = depth;

    if (node == NULL) {
        TreeNode* newNode = (TreeNode*)malloc(sizeof(TreeNode));
        newNode->data = key;
        newNode->count = 1;
        newNode->height = 1;
        newNode->left = NULL;
        newNode->right = NULL;

        stats->mov_count++; // 노드에 데이터 값 대입 1회
        stats->current_nodes++;
        if (stats->current_nodes > stats->max_nodes) {
            stats->max_nodes = stats->current_nodes;
        }
        stats->total_elements++;
        return newNode;
    }

    stats->cmp_count++;
    if (key < node->data) {
        node->left = insertAVL(node->left, key, stats, depth + 1);
    }
    else if (key > node->data) {
        node->right = insertAVL(node->right, key, stats, depth + 1);
    }
    else {
        // 중복 값인 경우 노드의 count만 증가 (한 개의 원소 추가)
        node->count++;
        stats->total_elements++;
        return node;
    }

    node->height = 1 + getMax(getAVLHeightValue(node->left), getAVLHeightValue(node->right));
    int balance = getBalance(node);

    // LL
    if (balance > 1 && getBalance(node->left) >= 0)
        return rightRotate(node);

    // LR
    if (balance > 1 && getBalance(node->left) < 0) {
        node->left = leftRotate(node->left);
        return rightRotate(node);
    }

    // RR
    if (balance < -1 && getBalance(node->right) <= 0)
        return leftRotate(node);

    // RL
    if (balance < -1 && getBalance(node->right) > 0) {
        node->right = rightRotate(node->right);
        return leftRotate(node);
    }

    return node;
}

// 오른쪽 서브트리에서 최소값 노드(후계자) 찾기
TreeNode* minValueNode(TreeNode* node) {
    TreeNode* current = node;
    while (current->left != NULL)
        current = current->left;
    return current;
}

// AVL 트리 노드 삭제 (중복 값일 경우 1개만 제거)
TreeNode* deleteAVL(TreeNode* node, int key, AVLStats* stats, int depth, int force_remove) {
    if (depth > stats->max_depth) stats->max_depth = depth;
    if (node == NULL) return NULL;

    stats->cmp_count++;
    if (key < node->data) {
        node->left = deleteAVL(node->left, key, stats, depth + 1, force_remove);
    }
    else if (key > node->data) {
        node->right = deleteAVL(node->right, key, stats, depth + 1, force_remove);
    }
    else {
        // 삭제할 값을 찾은 경우: 중복 원소가 2개 이상이면 count만 감소
        if (!force_remove && node->count > 1) {
            node->count--;
            stats->total_elements--;
            return node;
        }

        if (!force_remove) {
            stats->total_elements--;
        }

        // 자식이 0개 또는 1개인 경우
        if ((node->left == NULL) || (node->right == NULL)) {
            TreeNode* temp = node->left ? node->left : node->right;
            free(node);
            stats->current_nodes--;
            return temp;
        }
        else {
            // 자식이 2개인 경우: 오른쪽 서브트리의 최소값(Inorder Successor) 복사
            TreeNode* temp = minValueNode(node->right);
            node->data = temp->data;
            node->count = temp->count;
            stats->mov_count++; // 후계자 노드의 데이터 값 복사 1회

            // 복사해 온 후계자 노드를 물리적으로 제거 (force_remove = 1)
            node->right = deleteAVL(node->right, temp->data, stats, depth + 1, 1);
        }
    }

    node->height = 1 + getMax(getAVLHeightValue(node->left), getAVLHeightValue(node->right));
    int balance = getBalance(node);

    // 회전으로 균형 복구
    if (balance > 1 && getBalance(node->left) >= 0)
        return rightRotate(node);

    if (balance > 1 && getBalance(node->left) < 0) {
        node->left = leftRotate(node->left);
        return rightRotate(node);
    }

    if (balance < -1 && getBalance(node->right) <= 0)
        return leftRotate(node);

    if (balance < -1 && getBalance(node->right) > 0) {
        node->right = rightRotate(node->right);
        return leftRotate(node);
    }

    return node;
}

// 중위 순회(Inorder Traversal)를 통해 오름차순 결과 확인
void inorderAVL(TreeNode* root, int* out_arr, int* idx) {
    if (root != NULL) {
        inorderAVL(root->left, out_arr, idx);
        for (int i = 0; i < root->count; i++) {
            out_arr[(*idx)++] = root->data;
        }
        inorderAVL(root->right, out_arr, idx);
    }
}

void freeTree(TreeNode* root) {
    if (root != NULL) {
        freeTree(root->left);
        freeTree(root->right);
        free(root);
    }
}