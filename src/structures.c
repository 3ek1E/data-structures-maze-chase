#include "maze.h"

#include <stdlib.h>

void queue_init(Queue *queue)
{
    queue->front = queue->rear = queue->count = 0;
}

bool queue_empty(const Queue *queue)
{
    return queue->count == 0;
}

bool queue_full(const Queue *queue)
{
    return queue->count == QUEUE_MAX;
}

bool queue_push(Queue *queue, Point point)
{
    if (queue_full(queue))
        return false;

    queue->data[queue->rear] = point;
    queue->rear = (queue->rear + 1) % QUEUE_MAX;
    ++queue->count;
    return true;
}

bool queue_pop(Queue *queue, Point *point)
{
    if (queue_empty(queue))
        return false;

    *point = queue->data[queue->front];
    queue->front = (queue->front + 1) % QUEUE_MAX;
    --queue->count;
    return true;
}

void LinkedList_init(LinkedList *list)
{
    list->head = NULL;
    list->count = 0;
}

bool LinkedList_insert(LinkedList *list, Point pos)
{
    ListNode *node = malloc(sizeof *node);
    if (!node)
        return false;

    node->pos = pos;
    node->next = list->head;
    list->head = node;
    ++list->count;
    return true;
}

bool LinkedList_remove(LinkedList *list, Point pos)
{
    ListNode **link = &list->head;
    while (*link && !same_point((*link)->pos, pos))
        link = &(*link)->next;

    if (!*link)
        return false;

    ListNode *removed = *link;
    *link = removed->next;
    free(removed);
    --list->count;
    return true;
}

void LinkedList_free(LinkedList *list)
{
    while (list->head) {
        ListNode *node = list->head;
        list->head = node->next;
        free(node);
    }
    LinkedList_init(list);
}

bool graph_walkable(const Graph *graph, Point point)
{
    return point.r >= 0 && point.r < MAP_ROWS &&
           point.c >= 0 && point.c < MAP_COLS &&
           graph->grid[point.r][point.c] != '#';
}

static int backtrack_path(Point start, Point target,
                          Point previous[MAP_ROWS][MAP_COLS], Point *path)
{
    int length = 1;
    Point current = target;
    while (!same_point(current, start)) {
        if (path)
            path[length - 1] = current;
        ++length;
        current = previous[current.r][current.c];
    }

    if (path) {
        path[length - 1] = start;
        for (int left = 0, right = length - 1; left < right; ++left, --right) {
            Point swap = path[left];
            path[left] = path[right];
            path[right] = swap;
        }
    }
    return length;
}

int graph_bfs(const Graph *graph, Point start, Point target, Point *path)
{
    if (!graph_walkable(graph, start) || !graph_walkable(graph, target))
        return 0;

    static const Point offsets[] = {{-1, 0}, {0, -1}, {1, 0}, {0, 1}};
    bool seen[MAP_ROWS][MAP_COLS] = {{false}};
    Point previous[MAP_ROWS][MAP_COLS];
    Queue queue;
    Point current;

    queue_init(&queue);
    seen[start.r][start.c] = true;
    queue_push(&queue, start);
    while (queue_pop(&queue, &current)) {
        if (same_point(current, target))
            return backtrack_path(start, target, previous, path);

        for (size_t i = 0; i < sizeof offsets / sizeof offsets[0]; ++i) {
            Point next = {current.r + offsets[i].r, current.c + offsets[i].c};
            if (!graph_walkable(graph, next) || seen[next.r][next.c])
                continue;

            /* Each cell is enqueued once, so the fixed queue cannot overflow. */
            seen[next.r][next.c] = true;
            previous[next.r][next.c] = current;
            queue_push(&queue, next);
        }
    }
    return 0;
}

void leaderboard_init(Leaderboard *board)
{
    board->count = 0;
}

void leaderboard_sort(Leaderboard *board)
{
    for (size_t end = board->count; end > 1; --end) {
        bool swapped = false;
        for (size_t i = 1; i < end; ++i) {
            if (board->entries[i - 1].score < board->entries[i].score) {
                LeaderboardEntry swap = board->entries[i - 1];
                board->entries[i - 1] = board->entries[i];
                board->entries[i] = swap;
                swapped = true;
            }
        }
        if (!swapped)
            break;
    }
}

void leaderboard_insert(Leaderboard *board, LeaderboardEntry entry)
{
    if (board->count < LEADERBOARD_CAPACITY) {
        board->entries[board->count++] = entry;
    } else {
        size_t last = board->count - 1;
        if (entry.score <= board->entries[last].score)
            return;
        board->entries[last] = entry;
    }
    leaderboard_sort(board);
}

BinaryTreeNode *BinaryTree_create(const char *name)
{
    BinaryTreeNode *node = malloc(sizeof *node);
    if (node) {
        snprintf(node->name, sizeof node->name, "%s", name);
        node->left = node->right = NULL;
    }
    return node;
}

BinaryTreeNode *BinaryTree_sample(void)
{
    static const char *const names[] = {
        "RootSkill", "Attack", "Defense", "Accelerate",
        "More One Life", "Cross Wall", "Unbeatable"
    };
    BinaryTreeNode *nodes[sizeof names / sizeof names[0]];

    for (size_t i = 0; i < sizeof names / sizeof names[0]; ++i) {
        nodes[i] = BinaryTree_create(names[i]);
        if (!nodes[i]) {
            if (i > 0)
                BinaryTree_free(nodes[0]);
            return NULL;
        }
        if (i > 0) {
            BinaryTreeNode *parent = nodes[(i - 1) / 2];
            if (i % 2 != 0)
                parent->left = nodes[i];
            else
                parent->right = nodes[i];
        }
    }
    return nodes[0];
}

static void print_branch(const BinaryTreeNode *node, FILE *out,
                         int depth, const char *branch)
{
    if (!node)
        return;

    fprintf(out, "%*s%s%s\n", depth * 2, "", branch, node->name);
    print_branch(node->left, out, depth + 1, "L-- ");
    print_branch(node->right, out, depth + 1, "R-- ");
}

void BinaryTree_preorder(const BinaryTreeNode *root, FILE *out)
{
    print_branch(root, out, 0, "");
}

TreeStats BinaryTree_stats(const BinaryTreeNode *root)
{
    if (!root)
        return (TreeStats){0, 0, 0};

    TreeStats left = BinaryTree_stats(root->left);
    TreeStats right = BinaryTree_stats(root->right);
    int max_depth = left.depth > right.depth ? left.depth : right.depth;
    int is_leaf = !root->left && !root->right;
    return (TreeStats){1 + left.nodes + right.nodes,
                       1 + max_depth,
                       is_leaf + left.leaves + right.leaves};
}

void BinaryTree_free(BinaryTreeNode *root)
{
    if (!root)
        return;

    BinaryTree_free(root->left);
    BinaryTree_free(root->right);
    free(root);
}
